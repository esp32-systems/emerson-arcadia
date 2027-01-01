#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      compare.py
#       Purpose :   Runs cartridges here and in MAME, and compares the pictures' memory.
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 compare.py <cartridge, or directory of them> ... [--fields 360] [--keys CS@4000-4300,...] [--out directory]
#
#       The same keys and sticks are held in both (-hold's names). It is the pictures, all 192 pixels by 228 lines, which are compared, after that many
#       fields of ours. As the two don't start at quite the same moment, and MAME shows the objects a field sooner, a few fields either side are
#       tried, and the best is given. It says how many pixels are the same, and draws both, ours on the left : <name>.png in the directory given.
#
#       It needs MAME, PIL and numpy. MAME has only the American one.
#
import argparse,os,re,shutil,subprocess,tempfile
import numpy
from concurrent.futures import ThreadPoolExecutor
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
EMULATOR = os.path.join(ROOT,"build/arcadia")
QUIET = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
RATE = 7159090 / (455 * 262)
STICK,KEYS,CONSOLE = "LRDU","123456789C0E","SOD"
WIDTH,TOP,HEIGHT = 192,12,228
LUA = """local held = {{ {0} }}
emu.register_periodic(function()
    local now = manager.machine.time:as_double() * 1000
    local down = {{}}
    for _,h in ipairs(held) do                                                  -- (One can be held more than once.)
        local k = h[1] .. h[2]
        down[k] = down[k] or (now >= h[3] and now < h[4])
    end
    for _,h in ipairs(held) do
        for _,f in pairs(manager.machine.ioport.ports[h[1]].fields) do
            if f.mask == h[2] then f:set_value(down[h[1] .. h[2]] and 1 or 0) end
        end
    end
end)
local done = false
emu.register_frame_done(function()
    if done or manager.machine.time:as_double() * 1000 < {1} then return end
    done = true
    local f = io.open("theirs.bin","wb")
    f:write((manager.machine.screens[":screen"]:pixels()))
    f:close();manager.machine:exit()
end)
"""

def Switch(name):                                                               # MAME's port, and its bit
    if name[0] == "C": return ":panel",1 << CONSOLE.index(name[1])
    player = int(name[0]) - 1
    if name[1] in STICK: return ":joysticks",1 << STICK.index(name[1]) + player * 4
    key = KEYS.index("2" if name[1] == "F" else name[1])
    return ":controller{0}_col{1}".format(player + 1,key % 3 + 1),8 >> key // 3

def Ours(d,cartridge,keys,fields):
    shot = os.path.join(d,"ours{0}.ppm".format(fields))
    subprocess.run([ EMULATOR,"-storage",d,"-headless","-speed","0","-frames",str(fields),"-screenshot",shot,"-cart",cartridge ] +
                   [ w for k in keys for w in ("-hold",k) ],env = QUIET,cwd = ROOT,stdin = subprocess.DEVNULL,capture_output = True,timeout = 120)
    return numpy.array(Image.open(shot))[1 + TOP * 3::3,162:1120:5]

def Compare(cartridge,keys,fields,out):
    name = os.path.basename(cartridge)
    with tempfile.TemporaryDirectory() as d:
        shutil.copy(cartridge,d + "/cart.bin")
        held = [ k.split("@") for k in keys ]
        text = ",".join('{{ "{0}",{1},{2} }}'.format(*Switch(k),t.replace("-",",")) for k,t in held)
        ms = fields * 1000 / RATE
        open(d + "/keys.lua","w").write(LUA.format(text,ms))
        m = subprocess.run([ "mame","arcadia","-cart",d + "/cart.bin","-video","none","-sound","none","-nothrottle","-autoboot_script",d + "/keys.lua",
                             "-autoboot_delay","0","-seconds_to_run",str(int(ms / 1000) + 3),"-cfg_directory",d,"-nvram_directory",d,"-skip_gameinfo" ],
                           env = QUIET,cwd = d,stdin = subprocess.DEVNULL,capture_output = True,text = True,timeout = 120)
        if not os.path.exists(d + "/theirs.bin"): return name,None,"MAME : " + (m.stderr + m.stdout).strip()[-300:]
        theirs = numpy.frombuffer(open(d + "/theirs.bin","rb").read(),numpy.uint8).reshape(-1,WIDTH,4)[:HEIGHT,:,2::-1]
        best = -1
        for offset in (0,1,-1,2,-2,3,-3):
            try: p = Ours(d,cartridge,keys,fields + offset)
            except OSError: return name,None,"ours didn't run"
            percent = (p == theirs).all(axis = 2).mean() * 100
            if percent > best: best,ours,where = percent,p,offset
            if best == 100: break
    both = numpy.full((HEIGHT,WIDTH * 2 + 8,3),(255,128,0),numpy.uint8);both[:,:WIDTH] = ours;both[:,WIDTH + 8:] = theirs
    Image.fromarray(both).save(os.path.join(out,name + ".png"))
    return name,best,"" if where == 0 else "  ({0:+d})".format(where)

def Main():
    p = argparse.ArgumentParser()
    p.add_argument("cartridges",nargs = "+");p.add_argument("--fields",type = int,default = 360)
    p.add_argument("--keys",default = "");p.add_argument("--jobs",type = int,default = 8);p.add_argument("--out",default = "compared")
    args = p.parse_args()
    all = []
    for c in args.cartridges: all += [ os.path.join(c,n) for n in sorted(os.listdir(c)) ] if os.path.isdir(c) else [ c ]
    os.makedirs(args.out,exist_ok = True)
    same = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        work = lambda c: Compare(os.path.abspath(c),[ k for k in args.keys.split(",") if k ],args.fields,args.out)
        for name,percent,note in pool.map(work,all):
            same += percent == 100
            print("{0:<76} {1}{2}".format(name,"FAILED " if percent is None else "{0:6.2f}%".format(percent),note))
    print("{0} of {1} are the same".format(same,len(all)))

if __name__ == "__main__": Main()
