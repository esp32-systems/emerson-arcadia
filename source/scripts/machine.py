#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Arcadia 2001 in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

import time
from control import *

NAME = "the Arcadia 2001"
GREETING = "ARCADIACONTROL"
ROMS = ""
HAS = "try sound network profile regs load"
REGISTERS = [ "R0","R1","R2","R3","PSU","PSL","PC" ]
FLAGS = ("PSL","-_HRWVLC")
START_DIRECTORY = "/software/emerson-arcadia"
LOAD_AT = None

def Cartridge(link):
    where,title = [ bytes.fromhex(h).decode("latin-1") for h in (link.Command("CART") + " ").split(" ")[:2] ]
    print("{0} : {1}".format(where,title) if where else "There is none in")

#
#       The switches : 1 or 2 for a player, then U R D L for the ways the stick goes, F for the button, or 0-9, C (CLEAR) or E (ENTER) on the
#       keypad. Then CS, CO and CD are the console's START, OPTION and DIFFICULTY. Those joined with & go together, and :2 holds them for 2
#       seconds.
#
WAYS,KEYS,BUTTONS = "URDLF","123456789C0E","SOD"

def PressPads(link,text):
    names,_,seconds = text.partition(":")
    sticks,pads,console = [ 0 ] * 2,[ 0 ] * 2,0
    for name in names.upper().split("&"):
        if len(name) == 2 and name[0] in "12" and name[1] in WAYS: sticks[int(name[0]) - 1] |= 1 << WAYS.index(name[1])
        elif len(name) == 2 and name[0] in "12" and name[1] in KEYS: pads[int(name[0]) - 1] |= 1 << KEYS.index(name[1])
        elif len(name) == 2 and name[0] == "C" and name[1] in BUTTONS: console |= 1 << BUTTONS.index(name[1])
        else: raise ControlError("pad : 1 or 2, and one of U R D L F 0-9 C E, or CS CO CD for START, OPTION and DIFFICULTY")
    def Hold(s,p,c):
        for n in range(2): link.Command("PAD",n,"{0:X}".format(s[n]));link.Command("KEYPAD",n,"{0:X}".format(p[n]))
        link.Command("BUTTONS","{0:X}".format(c))
    Hold(sticks,pads,console)
    end = time.time() + (float(seconds) if seconds else 0.15)
    while time.time() < end:
        time.sleep(min(5,max(0,end - time.time())))
        link.Command("STATUS")                                                  # (Or the board would think that it had gone.)
    Hold([ 0 ] * 2,[ 0 ] * 2,0)
    time.sleep(0.1)

CONSOLES = [ "arcadia","mpt03" ]

@Command("console [arcadia | mpt03]","which console it is, or change it, and restart","media",(0,1))
def Console(link,storage,words,args):
    if words and words[0].lower() not in CONSOLES: raise ControlError("console : " + ", ".join(CONSOLES))
    print(bytes.fromhex(link.Command("CONSOLE",*[ CONSOLES.index(w.lower()) for w in words ])).decode("latin-1"))

@Command("resetkey","press the console's RESET button","machine")
def ResetKeyCommand(link,storage,words,args):
    link.Command("RESETKEY")

@Command("cart [name | -]","what cartridge is in, or change it, and restart","media",(0,1))
def Cart(link,storage,words,args):
    if words:
        link.Command("START",*([] if words[0] in ("-","none") else [ Name(words[0]) ]),timeout = 60)
        time.sleep(0.5)
    Cartridge(link)

@Command("start <file | ->","put in a cartridge that is on the storage (- takes it out), and restart","media",words = (1,1))
def StartCommand(link,storage,words,args):
    link.Command("START",*([ Name(words[0]) ] if words[0] != "-" else []),timeout = 60)
    time.sleep(0.5)
    Cartridge(link)

@Command("pad <switches> ...","press switches, one after another : 1U is the first player's stick up (U R D L, and F its button), 15 the 5 on the keypad (0-9, C CLEAR, E ENTER), and CS CO CD the console's START, OPTION and DIFFICULTY. Those joined with & go together, and 1U:2 is 2 seconds","input",words = (1,MANY))
def PadCommand(link,storage,words,args):
    for switches in words: PressPads(link,switches)

def SpeedName(n): return "Flat out" if n == 0 else "{0} times real speed".format(n / 100)  # (It is in hundredths here)

@Command("cores [seconds] [speed]","what each core is doing (default : 10 seconds, real speed)",words = (0,2))
def CoresCommand(link,storage,words,args):
    Measure(link,float(words[0]) if words else 10,int(float(words[1]) * 100) if len(words) > 1 else 100,True)

@Command("speed [n]","show or set the speed : 0.25 to 16 times, 0 flat out",words = (0,1))
def SpeedCommand(link,storage,words,args):
    n = int(link.Command("SPEED",*["{0:X}".format(int(float(w) * 100)) for w in words]),16)
    print(SpeedName(n))
