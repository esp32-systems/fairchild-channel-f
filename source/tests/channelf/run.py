#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Tests the console, with ROMs and cartridges of its own.
#       Date :      31st December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py
#
#       It needs none of Fairchild's code. It makes ROMs and cartridges that are F8 programs, runs build/channelf with each, and looks at the
#       memory, the picture and the sound that it leaves. Exits 1 if anything is wrong.
#
import os,struct,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
PROGRAM = os.path.join(ROOT,"build/channelf")
CLOCKS = { "f":1789773,"ii":1789773,"european":2000000 }
FRAMES = { "f":29568,"ii":29568,"european":39936 }
FIRST = { "f":"sl31253.rom","ii":"sl90025.rom","european":"sl90025.rom" }
COLOURS = [ 0x101010,0xFDFDFD,0xFF3153,0x02CC5D,0x4B3FF3,0xE0E0E0,0x91FFA6,0xCED0FF ]
MAP = [ [ 0,1,1,1 ],[ 7,4,2,3 ],[ 5,4,2,3 ],[ 6,4,2,3 ] ]
RAM = 0x2800
wrong = checks = 0

def Check(what,ok,seen = ""):
    global wrong,checks
    checks += 1
    if not ok: wrong += 1;print("Wrong : {0} {1}".format(what,seen))

#
#       Pieces of F8 program. A is lost in all of them.
#
def OUT(port,d):    return [ 0x20,d,0xB0 | port ] if port < 16 else [ 0x20,d,0x27,port ]     # LI, OUTS or OUT
def IN(port):       return [ 0xA0 | port ] if port < 16 else [ 0x26,port ]
def TO(a):          return [ 0x2A,a >> 8,a & 255 ]                              # DCI
def PIXEL(x,y,c):   return OUT(1,(~c & 3) << 6) + OUT(4,~x & 127) + OUT(5,~y & 63) + OUT(0,0x20) + OUT(0,0)
STORE = [ 0x17 ]                                                                # ST : A, and on one
STOP = [ 0x90,0xFF ]                                                            # BR to itself

def Cartridge(code,size = 0x800):                                               # The ROM goes to 0802
    assert len(code) + 2 <= size,len(code)
    return (bytes([ 0x55,0x2B ]) + bytes(code)).ljust(size,b"\xEE")

class Result: pass

def Run(console,cartridge,ms = 300,*options):
    with tempfile.TemporaryDirectory() as work:
        roms = os.path.join(work,"systems/roms/fairchild-channel-f")
        os.makedirs(roms)
        for i,name in enumerate([ "sl31253.rom","sl31254.rom","sl90025.rom" ]):
            open(os.path.join(roms,name),"wb").write(bytes([ 0x70,0x29,0x08,0x02 ]).ljust(0x400,bytes([ 0xA0 + i ])))    # LIS 0 ; JMP 0802
        dump,shot,sound,cart = [ os.path.join(work,n) for n in ("dump","shot","sound","c.bin") ]
        if cartridge is not None: open(cart,"wb").write(cartridge);options = options + ("-start","/c.bin")
        p = subprocess.run([ PROGRAM,"-storage",work,"-headless","-console",console,"-speed","0","-frames",str(ms * CLOCKS[console] // 1000 // FRAMES[console]),
                             "-dump",dump,"-screenshot",shot,"-samples",sound,*options ],stdin = subprocess.DEVNULL,stdout = subprocess.PIPE,
                           stderr = subprocess.STDOUT,timeout = 60,env = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy"))
        r = Result()
        r.log,r.code = p.stdout.decode(),p.returncode
        if p.returncode != 0: return r
        data = open(shot,"rb").read();r.picture = data[data.index(b"255\n") + 4:]
        data = open(dump,"rb").read();r.memory,r.vram = data[:0x10000],data[0x10000:]
        r.sound = struct.unpack("<{0}h".format(os.path.getsize(sound) // 2),open(sound,"rb").read())[::2]
    return r

def At(r,x,y,line = 0):                                                         # A pixel's colour, from where it is in the VRAM
    p = ((12 + (y - 4) * 12 + line) * 1280 + 181 + (x - 4) * 9 + 4) * 3
    return int.from_bytes(r.picture[p:p + 3],"big")

def Pictures():
    points = [ (4,4,1),(105,4,1),(4,61,1),(105,61,1),(3,30,3),(106,30,3),(50,3,3),(50,62,3),(127,63,2) ]
    code,want = [],{}
    for n in range(4):                                                          # A row for each of the four sets of colours
        y = 10 + n * 8
        code += PIXEL(125,y,(n & 1) * 2) + PIXEL(126,y,n & 2)
        for c in range(4): code += PIXEL(20 + c * 3,y,c);want[(20 + c * 3,y)] = c
    for p in points: code += PIXEL(*p)
    for console in CLOCKS:
        r = Run(console,Cartridge(code + STOP))
        Check(console + " : pixels in the memory",all(r.vram[y * 128 + x] == c for (x,y),c in want.items()) and all(r.vram[y * 128 + x] == c for x,y,c in points))
        Check(console + " : and no others",sum(1 for b in r.vram if b) == 12 + 4 + len(points),sum(1 for b in r.vram if b))
        for (x,y),c in want.items():
            seen = [ At(r,x,y,line) for line in (0,11) ]
            Check("{0} : colour {1} on row {2}".format(console,c,y),seen == [ COLOURS[MAP[(y - 10) // 8][c]] ] * 2,[ hex(s) for s in seen ])
        Check(console + " : the corners",all(At(r,x,y) == COLOURS[1] for x,y,_ in points[:4]))
        lit = [ i for i in range(0,len(r.picture),3) if r.picture[i:i + 3] not in (b"\x10\x10\x10",b"\0\0\0") ]
        left,right = min(i // 3 % 1280 for i in lit),max(i // 3 % 1280 for i in lit)
        Check(console + " : nothing beyond them",(left,right,min(lit) // 3840,max(lit) // 3840) == (181,1098,12,707),(left,right))

def Controls():                                                                 # Read with the controllers on, and off
    copy = lambda enable: OUT(0,enable) + OUT(1,0) + OUT(4,0) + [ v for p in (0,1,4) for v in IN(p) + STORE ]
    loop = TO(RAM) + copy(0) + copy(0x40)
    code = loop + [ 0x90,(-len(loop) - 1) & 255 ]
    empty = Run("f",Cartridge(code)).memory[RAM:RAM + 6]
    Check("nothing pushed",empty == bytes([ 0x0F,0xFF,0xFF,0x4F,0x3F,0 ]),empty.hex())
    for pad,letters in enumerate([ "RLDUACPF","RLDUACPF","1234" ]):
        for bit,letter in enumerate(letters):
            m = Run("f",Cartridge(code),300,"-hold","LRB"[pad] + letter + "@100-900").memory[RAM:RAM + 6];b = 1 << bit
            gone = [ [ 0,0,b,0,0,0 ],[ 0,b,0,0,b & 0x3F,0 ],[ b,0,0,b,0,0 ] ][pad]               # A 1 is one that isn't pushed
            Check("switch " + "LRB"[pad] + letter,m == bytes(e ^ g for e,g in zip(empty,gone)),m.hex())
    m = Run("f",Cartridge(TO(RAM) + [ v for p in (0,1,4,5) for v in OUT(p,0xDF - p) + IN(p) + STORE ] + STOP)).memory
    Check("the ports keep what is written",m[RAM:RAM + 4] == bytes([ 0xDF,0xFF,0xDB,0xDA ]),m[RAM:RAM + 4].hex())

def Memory():
    for console in CLOCKS:
        code = [ v for a in (0x10,0x410,0x900,0x1000,0x2700,0x2800,0x2FFF,0x3000,0xFFFF) for v in TO(a) + [ 0x20,0x5A ] + STORE ] + STOP
        m = Run(console,Cartridge(code)).memory
        Check(console + " : its ROMs",(m[0x10],m[0x410]) == ({ "sl31253.rom":0xA0,"sl90025.rom":0xA2 }[FIRST[console]],0xA1))
        Check(console + " : a 2K cartridge",(m[0x900],m[0xFFF],m[0x1000],m[0x2700],m[0x2800],m[0x2FFF],m[0x3000]) == (0xEE,0xEE,0xFF,0xFF,0x5A,0x5A,0xFF))
    m = Run("f",None).memory
    Check("no cartridge",m[0x800:] == b"\xFF" * 0xF800)
    m = Run("f",Cartridge(TO(0x2900) + [ 0x20,0x5A ] + STORE + STOP,0x4000)).memory
    Check("16K has no RAM",m[0x2900] == 0xEE and m[0x47FF] == 0xEE and m[0x4800] == 0xFF)
    choose = [ 1,2,31,0x20,0x21,0 ]
    code = TO(RAM) + [ 0x2C ] + [ v for b in choose for v in [ 0x2A,0x30,0,0x20,b ] + STORE + [ 0x2A,0x0F,0xFF,0x16,0x2C ] + STORE + [ 0x2C ] ] + STOP  # XDC keeps where
    cart = bytearray(Cartridge(code,0x1000) * 64)
    for i in range(64): cart[i * 0x1000 + 0x7FF] = i
    m = Run("f",bytes(cart)).memory
    Check("the banks of a multi-cartridge",m[RAM:RAM + 6] == bytes([ 2,4,62,1,3,0 ]),m[RAM:RAM + 6].hex())

def Bits():                                                                     # The 2102 : each bit of the address
    high = lambda a: (a & 1) | (a & 2) << 3 | (a & 0x70) >> 3 | (a & 0x380) >> 2
    low = lambda a: (a & 8) >> 2 | (a & 4)
    for base in (0x20,0x24):
        places = [ 0 ] + [ 1 << n for n in range(10) ]
        code = []
        for odd in (0,1):
            code += TO(RAM + odd * 16)
            for i,a in enumerate(places): code += OUT(base + 1,high(a)) + OUT(base,low(a) | 1 | (8 if (i & 1) != odd else 0))
            for a in places: code += OUT(base + 1,high(a)) + OUT(base,low(a)) + IN(base) + STORE
        m = Run("f",Cartridge(code + STOP)).memory
        for odd in (0,1):
            seen = [ m[RAM + odd * 16 + i] >> 7 for i in range(11) ]
            Check("the 2102 at {0:X}".format(base),seen == [ (i & 1) ^ odd for i in range(11) ],seen)

def Frequency(sound,start,end):
    s = sound[int(start * 48):int(end * 48)]
    ups = [ i for i in range(1,len(s)) if s[i - 1] <= 0 < s[i] ]
    return 48000 * (len(ups) - 1) / (ups[-1] - ups[0]) if len(ups) > 2 else 0

def Sounds():
    for console in CLOCKS:
        line = CLOCKS[console] / { "f":896,"ii":896,"european":1024 }[console]  # Eights of lines, a second
        for tone in (1,2,3):
            r = Run(console,Cartridge(OUT(5,tone << 6) + STOP),1000)
            loud = [ i for i in range(len(r.sound)) if r.sound[i] ]
            start = loud[0] / 48
            Check("{0} : tone {1}'s start".format(console,tone),start < 60 and (5000 if tone == 3 else 10000) < max(r.sound) <= 14000,(start,max(r.sound)))
            if tone < 3:
                f = Frequency(r.sound,start,start + 60)
                Check("{0} : tone {1}'s frequency".format(console,tone),abs(f / (line / 2 / tone) - 1) < 0.02,f)
            top = lambda ms: max(r.sound[int((start + ms) * 48):int((start + ms + 18) * 48)])
            Check("{0} : tone {1} dies away".format(console,tone),abs(top(36) / top(0) - 1 / 16) < 0.03,top(36) / top(0))
        r = Run(console,Cartridge([ 0x70,0x50 ] + OUT(5,0) + STOP),300)
        Check(console + " : silence",not any(r.sound))

def Times():                                                                    # A count of what is done in a second
    for console in CLOCKS:
        loop = [ 0x40,0x1F,0x50,0x94,0xFC & 255 ]                               # LR A,0 ; INC ; LR 0,A ; BNZ : 4, 4, 4 and 14 clocks
        code = [ 0x70,0x50,0x51 ] + loop + [ 0x41,0x1F,0x51 ] + TO(RAM) + STORE + [ 0x90,(-len(loop) - 8) & 255 ]
        n = Run(console,Cartridge(code),2000).memory[RAM]
        once = 256 * 26 - 4 + 4 * 3 + 12 + 10 + 14
        want = (2000 * CLOCKS[console] // 1000 // FRAMES[console] + 1) * FRAMES[console] / once             # (And one for the picture)
        Check(console + " : how fast it is",abs(n - want % 256) < 3,(n,want))

def Files():
    for what,data in [ ("too short",b"\x55" * 200),("not a cartridge",b"\x54" * 2048),("too long",b"\x55" * 0x40001) ]:
        r = Run("f",data)
        Check("a file that is " + what,r.code == 1 and what in r.log,r.log[-200:])

if __name__ == "__main__":
    with ThreadPoolExecutor(6) as pool: list(pool.map(lambda test: test(),(Pictures,Controls,Memory,Bits,Sounds,Times,Files)))
    print("{0} checks, {1} wrong".format(checks,wrong))
    sys.exit(wrong != 0)
