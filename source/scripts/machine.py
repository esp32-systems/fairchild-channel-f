#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Channel F in control.py.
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

NAME = "the Channel F"
GREETING = "CHANNELFCONTROL"
ROMS = "fairchild-channel-f"
HAS = "try sound network profile regs load"
REGISTERS = ["A","W","IS","PC0","PC1","DC0","DC1"]
FLAGS = ("W","---IOZC+")
START_DIRECTORY = "/software/fairchild-channel-f"
LOAD_AT = None

def Cartridge(link):
    where,title = [ bytes.fromhex(h).decode("latin-1") for h in (link.Command("CART") + " ").split(" ")[:2] ]
    print("{0} : {1}".format(where,title) if where else "There is none in")

#
#       The switches : L or R, then U D L R for the ways it goes, A or C to twist it, P to pull it up and F to push it down. B1 to B4 are the
#       console's buttons. Those joined with + go together, and :2 holds them for 2 seconds.
#
LETTERS = [ "RLDUACPF","RLDUACPF","1234" ]

def PressPads(link,text):
    names,_,seconds = text.upper().partition(":")
    pads = [ 0,0,0 ]
    for name in names.split("+"):
        n = "LRB".find(name[:1])
        if len(name) != 2 or n < 0 or name[1] not in LETTERS[n]: raise ControlError("pad : L or R and one of U D L R A C P F, or B1 to B4")
        pads[n] |= 1 << LETTERS[n].index(name[1])
    for n in range(3): link.Command("PAD",n,"{0:X}".format(pads[n]))
    end = time.time() + (float(seconds) if seconds else 0.15)
    while time.time() < end:
        time.sleep(min(5,max(0,end - time.time())))
        link.Command("STATUS")                                                  # (Or the board would think that it had gone.)
    for n in range(3): link.Command("PAD",n,"0")
    time.sleep(0.1)

CONSOLES = [ "f","ii","european" ]

@Command("console [f | ii | european]","which console it is, or change it, and restart","media",(0,1))
def Console(link,storage,words,args):
    if words and words[0].lower() not in CONSOLES: raise ControlError("console : " + ", ".join(CONSOLES))
    print(bytes.fromhex(link.Command("CONSOLE",*[ CONSOLES.index(w.lower()) for w in words ])).decode("latin-1"))

@Command("resetkey","press the console's RESET button","machine")
def ResetKeyCommand(link,storage,words,args):
    link.Command("RESETKEY")

@Command("scratch","the F8's 64 registers")
def ScratchCommand(link,storage,words,args):
    d = bytes.fromhex(link.Command("SCRATCH"))
    for i in range(0,64,16): print("{0:02X}  ".format(i) + " ".join("{0:02X}".format(b) for b in d[i:i + 16]))

@Command("vram <file>","save the picture's memory in a file on the PC : 128 x 64, a byte for each pixel",words = (1,1))
def VRAMCommand(link,storage,words,args):
    with open(words[0],"wb") as f:
        for y in range(64): f.write(bytes.fromhex(link.Command("VRAM","{0:X}".format(y * 128),"80")))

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

@Command("pad <switches> ...","press the controllers' switches, one after another : LU is the left one up (U D L R, A and C to twist, P pull, F push), and B1 the console's first button. Those joined with + go together, and LU:2 is 2 seconds","input",words = (1,MANY))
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
