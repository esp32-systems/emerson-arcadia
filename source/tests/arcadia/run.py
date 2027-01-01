#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Tests the console, with cartridges of its own.
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py
#
#       It needs nobody else's code. It makes cartridges that are 2650 programs, runs build/arcadia with each, and looks at the memory, the picture and the
#       sound that it leaves. The pictures are worked out here another way. Exits 1 if anything is wrong.
#
import os,random,re,struct,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
PROGRAM = os.path.join(ROOT,"build/arcadia")
COLOURS = [ bytes.fromhex(c) for c in ("FFFFFF","FFFF00","00FFFF","00FF00","FF00FF","FF0000","0000FF","000000") ]
CONSOLES = { "arcadia":(7159090,8,455,262,216),"mpt03":(17734476,20,1135,312,269) }
UVI,KEPT = 0x1800,0x18D0                                                        # In the memory. Programs leave what they find at KEPT
WIDTH,HEIGHT,ABOVE,LEFT = 192,240,12,32
DRAWING = open(os.path.join(ROOT,"source/components/arcadia/src/arc_characters.c")).read() # The chip's own characters, and the others worked out
DRAWING = re.findall(r'^    "([#. ]+)"',DRAWING,re.M)

def Fixed(c):
    full,line = 0xFF,lambda f: bytes(f(y) for y in range(8))
    if c >= 0x10: return bytes([ 0 ] + [ int(DRAWING[(c - 16) // 8 * 7 + y].split()[c % 8].replace(".","0").replace("#","1"),2) << 1 for y in range(7) ])
    if c >= 0x0C: return line(lambda y: sum(0x80 >> x for x in range(8) if [ x + y >= 7,x <= y,x + y <= 7,x >= y ][c - 12]))
    if c < 4: return line(lambda y: [ 0,0x80 >> (7 - y),0x80 >> y,full ][c])
    top,right,bottom,left = [ c in s for s in ((4,8,9),(5,8,11),(6,10,11),(7,9,10)) ]
    return line(lambda y: full if (top and y < 2) or (bottom and y > 5) else 3 * right | 0xC0 * left)

FIXED = [ Fixed(c) for c in range(0x38) ]
wrong = checks = 0

def Check(what,ok,seen = ""):
    global wrong,checks
    checks += 1
    if not ok: wrong += 1;print("Wrong : {0} {1}".format(what,seen))

#
#       Pieces of 2650 program
#
def Put(a,d): return [ 0x04,d,0xCC,a >> 8,a & 255 ]                             # lodi,r0 ; stra,r0
def Get(a): return [ 0x0C,a >> 8,a & 255 ]                                      # loda,r0
def Keep(n): return [ 0xCC,KEPT >> 8,(KEPT & 255) + n ]                         # stra,r0
def Jump(a): return [ 0x1F,a >> 8,a & 255 ]                                     # bcta,un
BLANK,PICTURE = [ 0xB4,0x80,0x98,0x7C ],[ 0xB4,0x80,0x18,0x7C ]                 # Wait for sense to be 1 : tpsu,80 ; bcfr,eq. And for it to be 0

def Forever(code): return code + Jump(len(code))                                # A jump to itself is on the end
def Again(code,start = 0): return code + Jump(start)

class Result:
    @property
    def picture(self):                                                          # Rows of pixels
        rows = [ self.data[(y * 3 + 1) * 3840:(y * 3 + 2) * 3840] for y in range(HEIGHT) ]
        return [ [ row[i:i + 3] for i in range(486,486 + WIDTH * 15,15) ] for row in rows ]

def Run(code,frames = 20,*options,console = "arcadia"):                         # code is a list, or a whole cartridge
    with tempfile.TemporaryDirectory() as work:
        dump,shot,sound,cart = [ os.path.join(work,n) for n in ("dump","shot","sound","c.bin") ]
        if isinstance(code,list): assert len(code) <= 0x1000,len(code);code = bytes(code).ljust(0x1000,b"\0")
        open(cart,"wb").write(code)
        p = subprocess.run([ PROGRAM,"-storage",work,"-headless","-console",console,"-speed","0","-frames",str(frames),"-dump",dump,"-screenshot",shot,
                             "-samples",sound,"-start","/c.bin",*options ],stdin = subprocess.DEVNULL,stdout = subprocess.PIPE,stderr = subprocess.STDOUT,
                           timeout = 60,env = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy"))
        r = Result()
        r.log,r.code = p.stdout.decode(),p.returncode
        if p.returncode != 0: return r
        data = open(shot,"rb").read();r.data = data[data.index(b"255\n") + 4:]
        r.memory = open(dump,"rb").read();r.kept = r.memory[KEPT:KEPT + 32]
        r.sound = struct.unpack("<{0}h".format(os.path.getsize(sound) // 2),open(sound,"rb").read())[::2]
    return r

# *******************************************************************************************

def Expect(reg,lines):                                                          # The picture, done by things and not by lines. Also what touched what
    at = lambda a: reg.get(a,0)
    usual,other = at(0x1F9),at(0x1F8)
    p = [ [ usual & 7 ] * WIDTH for _ in range(lines) ]
    solid,layers = set(),[ set() for _ in range(4) ]
    high = 1 if usual & 0x80 else 2
    for n in range(26 if other & 0x40 else 13):
        graphics = other >> 7
        for column in range(16):
            c = at((n * 16 if n < 13 else 0x200 + (n - 13) * 16) + column)
            if c in (0xC0,0x40): graphics = c >> 7
            if at(0xFD) & 0x80: ink,paper = (usual if c & 0x40 else other) >> 3 & 7,(usual if c & 0x80 else other) & 7
            else: ink,paper = usual >> 3 & 1 | c >> 6 << 1,usual & 7
            shape = c & 0x3F
            for y in range(8 * high):
                row = y // high
                line = 255 - at(0xFC) + n * 8 * high + y
                if line >= lines: continue
                for i in range(8):
                    if graphics: on = shape >> ((2 - i // 3) + (0 if row < 4 else 3)) & 1
                    else: on = (at(0x180 + (shape - 0x38) * 8 + row) if shape >= 0x38 else FIXED[shape][row]) >> (7 - i) & 1
                    x = LEFT + (at(0xFE) >> 5) + column * 8 + i
                    p[line][x] = ink if on else paper
                    if on: solid.add((x,line))
    for n in range(4):
        look = at(0x1FB if n < 2 else 0x1FA)
        colour,tall = (look & 7,not look & 0x40) if n & 1 else (look >> 3 & 7,not look & 0x80)
        for y in range(16 if tall else 8):
            for i in range(8):
                x,line = LEFT + at(0xF1 + n * 2) - 43 + i,256 - at(0xF0 + n * 2) + y
                if at(0x180 + n * 8 + y // (2 if tall else 1)) >> (7 - i) & 1 and 0 <= x < WIDTH and line < lines: p[line][x] = colour;layers[n].add((x,line))
    touch = 0xFF
    for n in range(4):
        if layers[n] & solid: touch &= ~(1 << n)
    pairs = 0xFF
    for bit,(a,b) in enumerate(((0,1),(0,2),(0,3),(1,2),(1,3),(2,3))):
        if layers[a] & layers[b]: pairs &= ~(1 << bit)
    return [ p[(y - ABOVE) % lines] for y in range(HEIGHT) ],touch,pairs

def Same(what,reg,console = "arcadia"):
    r = Run(Forever([ b for a,d in reg.items() for b in Put(UVI + a,d) ]),12,console = console)
    want,touch,pairs = Expect(reg,CONSOLES[console][3]);want,seen = [ [ COLOURS[c] for c in row ] for row in want ],r.picture
    bad = [ (x,y - ABOVE) for y in range(HEIGHT) if want[y] != seen[y] for x in range(WIDTH) if want[y][x] != seen[y][x] ]
    Check("the picture : " + what,bad == [],"{0} pixels, the first at {1}".format(len(bad),bad[:1]))
    Check("what has touched : " + what,tuple(r.memory[0x19FC:0x19FE]) == (touch,pairs),(r.memory[0x19FC:0x19FE].hex(),hex(touch),hex(pairs)))

def Pictures():
    r = random.Random(2637)
    tests = []
    def Add(what,console = "arcadia",characters = range(256),**some):           # Anything, but for some registers
        reg = { a:r.choice(characters) for a in [ *range(0xD0),*range(0x200,0x2D0) ] };reg.update({ a:r.randrange(256) for a in range(0x180,0x1C0) })
        reg.update({ 0xF0 + n * 2:r.randrange(30,240) for n in range(4) });reg.update({ 0xF1 + n * 2:r.randrange(43,163) for n in range(4) })
        reg.update({ 0xFC:0xE8,0xFD:0,0xFE:0,0x1F8:0,0x1F9:0x0F,0x1FA:0x9A,0x1FB:0xE5 });reg.update({ int(k[1:],16):v for k,v in some.items() })
        tests.append((what,reg,console))
    for n in range(8): Add("usual colours, {0}".format(n),_1F9 = n * 9 + (n & 1) * 0x80)
    for n in range(8): Add("any two, {0}".format(n),_FD = 0x80,_1F8 = r.randrange(64),_1F9 = r.randrange(64))
    for n in range(4): Add("rows, {0}".format(n),_1F8 = n << 6,_1F9 = 0x87)
    for n in range(4): Add("tall rows, {0}".format(n),_1F8 = n << 6,_1F9 = 0x07)
    for n in range(8): Add("moved across, {0}".format(n),_FE = n << 5,_1F9 = 0x8F)
    for n in (0,1,20,100,254,255): Add("starting at {0}".format(255 - n),_FC = n,_1F8 = 0x40,_1F9 = 0x8E)
    for n in range(4): Add("in and out of graphics, {0}".format(n),characters = [ 0xC0,0x40,0x15,0x2A,0x80,0,0x7F ],_1F8 = (n & 1) << 7,_1F9 = (n >> 1) << 7 | 0x0F)
    for n in range(8): Add("objects, {0}".format(n),characters = [ 0,0,0,0,0x39 ],_1FA = r.randrange(256),_1FB = r.randrange(256))
    for n in range(6): Add("objects together, {0}".format(n),characters = [ 0 ],**{ "_F{0}".format(i):90 + r.randrange(14) for i in range(8) })
    Add("objects at the edges",_F0 = 255,_F1 = 0,_F2 = 20,_F3 = 8,_F4 = 120,_F5 = 255,_F6 = 0,_F7 = 200)
    for n in range(3): Add("in Europe, {0}".format(n),console = "mpt03",_F0 = n,_1F8 = 0x40,_1F9 = (n & 1) << 7 | 0x0B)
    with ThreadPoolExecutor(8) as pool: list(pool.map(lambda t: Same(*t),tests))

def Memory():
    spaces = [ 0x10D0,0x14D1,0x1CD2 ]                                           # All of them are the same
    m = Run(Forever([ b for i,a in enumerate(spaces) for b in Put(a,0x41 + i) ] + Put(0x1BC5,0x55) + Put(0x0005,0x66))).memory
    for i,a in enumerate(spaces): Check("{0:04X} is the chip".format(a),all(m[b + i] == 0x41 + i for b in (0x10D0,0x14D0,0x18D0,0x1CD0,0x30D0,0x50D0,0x7CD0)))
    Check("1B00 is 1900",m[0x19C5] == 0x55);Check("the cartridge is a ROM",m[5] != 0x66 and m[:0x1000] == m[0x4000:0x5000])
    code = BLANK + Get(0x18FF) + Keep(0) + PICTURE
    Check("no row, in the blank",Run(Again(Put(0x18FC,0xE8) + Put(0x19F9,0x80) + code,10)).kept[0] == 0xFD)
    for n in (0,5,12):                                                          # And the colour, changed when it gets to one
        code = Put(0x18FC,0xE8) + Put(0x19F9,0x80);loop = len(code);code += BLANK + Put(0x19F9,0x80) + PICTURE
        wait = len(code);code += Get(0x18FF) + [ 0xE4,0xF0 | n,0x9C,wait >> 8,wait & 255 ] + Put(0x19F9,0x85) + Jump(loop)
        p = Run(code).picture;first = [ p[y][5] for y in range(ABOVE,HEIGHT) ].index(COLOURS[5]);want = 255 - 0xE8 + n * 8 + 8
        Check("a colour changed in row {0} is for the next".format(n),first == want,(first,want))

def Cartridges():
    part = lambda n,size: bytes([ n ]) * size
    for what,cart,want in [
            ("2K",part(1,0x800),{ 0:1,0x7FF:1,0x800:1,0xFFF:1,0x2000:255 }),("2K, two halves",part(1,0x400) + part(2,0x400),{ 0x800:1,0xC00:2,0xFFF:2 }),
            ("4K",part(1,0x800) + part(2,0x800),{ 0:1,0xFFF:2,0x2000:255,0x4000:1 }),
            ("3858 bytes",part(1,3858),{ 0:1,3857:1,3858:255,0xFFF:255 }),
            ("6K",part(1,0x1000) + part(2,0x800),{ 0:1,0x2000:2,0x27FF:2,0x4000:1,0x6000:2 }),
            ("8K",part(1,0x1000) + part(2,0x1000),{ 0xFFF:1,0x2000:2,0x2FFF:2,0x4000:1,0x6FFF:2 }),
            ("12K",part(1,0x1000) + part(2,0x1000) + part(3,0x1000),{ 0:1,0x2000:2,0x3000:3,0x3FFF:3,0x7000:3 }),
            ("one like Golf",part(1,0xFFD) + bytes([ 0x1F,0x40,0 ]) + part(2,0x800),{ 0:1,0x4000:2,0x47FF:2 }),
            ("one like Golf, of 8K",part(1,0xFFD) + bytes([ 0x1F,0x40,0 ]) + part(2,0x800) + bytes(0x800),{ 0:1,0x4000:2,0x47FF:2 }) ]:
        m = Run(cart,3).memory;Check("a cartridge : " + what,all(m[a] == d for a,d in want.items()),[ hex(a) for a,d in want.items() if m[a] != d ])
    for what,data in [ ("too short",bytes(200)),("too long",bytes(0x3001)),("zip","PK\3\4".encode() + bytes(3000)) ]:
        r = Run(data,5);Check("a file : " + what,r.code == 1 and what in r.log,r.log[-200:])

def Controls():
    ports = [ 0x1900,0x1901,0x1902,0x1904,0x1905,0x1906,0x1908,0x19FE,0x19FF ]
    def Scan(across,*options): return Run(Again(Put(0x19F9,0x40 if across else 0) + [ b for i,a in enumerate(ports) for b in Get(a) + Keep(i) ]),20,*options).kept[:9]
    empty = bytes([ 0xF0 ] * 6)
    for across in (True,False): Check("nothing pushed",Scan(across) in [ empty + bytes([ c,0x70,0x70 ]) for c in (0,0xF0) ],Scan(across).hex())
    nothing = list(Scan(True));tests = []
    for player in (0,1):
        for i,k in enumerate("123456789C0E"): tests.append((str(player + 1) + k,True,player * 3 + i % 3,0xF0 | 8 >> i // 3))
        tests.append((str(player + 1) + "F",True,player * 3 + 1,0xF8))
        tests += [ (str(player + 1) + w,w in "LR",8 - player,d) for w,d in (("U",0),("D",255),("L",0),("R",255)) ]
    tests += [ ("C" + k,True,6,nothing[6] | 1 << i) for i,k in enumerate("SOD") ]
    with ThreadPoolExecutor(6) as pool: seen = list(pool.map(lambda t: Scan(t[1],"-hold",t[0] + "@50-900"),tests))
    for (name,_,at,value),m in zip(tests,seen): Check("switch " + name,list(m) == [ value if i == at else d for i,d in enumerate(nothing) ],m.hex())
    Check("the other way",Scan(False,"-hold","1L@50-900")[8] == 0x70)

def Times():
    for console,(clock,cycle,line,lines,blank) in CONSOLES.items():
        m = Run(Again(BLANK + PICTURE + [ 0xD9,0x00,0xCD,0x18,0xD0 ]),100,console = console).kept
        Check(console + " : a blank a field",m[0] in (100,101),m[0])
        code = [ 0xD9,0x7E,0xDA,0x02,0xDB,0x00,0xCE,0x18,0xD0,0xCF,0x18,0xD1 ]  # birr,r1 to itself ; birr,r2 over birr,r3 ; stra,r2 ; stra,r3
        m = Run(Again(code),100,console = console).kept;n = m[0] + 256 * m[1]
        want = 101 * line * lines / cycle / (9 * 256 + 9 + 12 + 12 + 9)
        Check(console + " : how fast it is",abs(n - want) < 1.5,(n,want))
        p = Run(Again(BLANK + Put(0x19F9,1) + PICTURE + Put(0x19F9,0)),console = console).picture
        seen = [ (y - ABOVE) % lines for y in range(HEIGHT) if p[y][0] == COLOURS[1] ];want = [ (y - ABOVE) % lines for y in range(HEIGHT) ]
        want = [ y for y in want if y >= blank ];extra = set(seen) ^ set(want)
        Check(console + " : where the blank is",len(extra) <= 3 and all(y in (0,1,blank,blank + 1) for y in extra),extra)

def Edges(sound): return [ i for i in range(24001,len(sound)) if sound[i - 1] <= 0 < sound[i] ]

def Sounds():
    def Sound(pitch,how,frames = 100,console = "arcadia"): return Run(Forever(Put(0x18FD,pitch) + Put(0x18FE,how)),frames,console = console).sound
    for console,(clock,_,line,lines,_) in CONSOLES.items():
        for pitch in (5,17,40,127):
            e = Edges(Sound(pitch,0x0F,console = console));f = 48000 * (len(e) - 1) / (e[-1] - e[0]);want = clock / line / 2 / (pitch + 1)
            Check("{0} : a tone, {1}".format(console,pitch),abs(f / want - 1) < 0.01,(f,want))
    size = [ (lambda s: max(s) - min(s))(Sound(40,0x08 | v)[36000:]) for v in range(8) ]
    Check("how loud",size[0] == 0 and all(abs(size[i] / size[7] - i / 7) < 0.04 for i in range(1,8)),size)
    for what,pitch,how in (("no pitch",0,0x0F),("neither",40,0x07)): Check("silent : " + what,max(Sound(pitch,how)[24000:]) == 0)
    for how in (0x17,0x1F): e = Edges(Sound(9,how,200));gaps = { b - a for a,b in zip(e,e[1:]) };Check("noise, {0:02X}".format(how),len(gaps) > 6,len(gaps))

if __name__ == "__main__":
    with ThreadPoolExecutor(6) as pool: list(pool.map(lambda test: test(),(Pictures,Memory,Cartridges,Controls,Times,Sounds)))
    print("{0} checks, {1} wrong".format(checks,wrong))
    sys.exit(wrong != 0)
