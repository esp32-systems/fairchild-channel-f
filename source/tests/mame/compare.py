#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      compare.py
#       Purpose :   Runs cartridges here and in MAME, and compares the pictures' memory.
#       Date :      31st December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 compare.py <cartridge, directory of them, or none> ... [--fields 360] [--keys B1@4000-4300,...] [--out directory]
#
#       The same switches are held in both (-hold's names). It is the picture's memory, all 128 x 64 pixels of it, which are compared, after
#       that many fields of ours. It says how many pixels are the same, and draws both, ours on the left : <name>.png in the directory
#       given. What moves can differ, as the two aren't stopped at the same clock.
#
#       It needs MAME, PIL and numpy, and the ROMs in build/roms/fairchild-channel-f.
#
import argparse,os,re,shutil,subprocess,tempfile
import numpy
from concurrent.futures import ThreadPoolExecutor
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
EMULATOR = os.path.join(ROOT,"build/channelf")
ROMS = os.path.join(ROOT,"build/roms/fairchild-channel-f")
QUIET = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
CLOCK,FRAME = 1789773,29568
NAMES = { "L":(":LEFT_C","RLDUACPF"),"R":(":RIGHT_C","RLDUACPF"),"B":(":PANEL","1234") }
COLOURS = numpy.array([ (16,16,16),(253,253,253),(255,49,83),(2,204,93),(75,63,243),(224,224,224),(145,255,166),(206,208,255) ],numpy.uint8)
MAP = numpy.array([ [ 0,1,1,1 ],[ 7,4,2,3 ],[ 5,4,2,3 ],[ 6,4,2,3 ] ])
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
    local f,m = io.open("theirs.bin","wb"),manager.machine.memory.regions[":vram"]
    for a = 0,8191 do f:write(string.char(m:read_u8(a))) end
    f:close();manager.machine:exit()
end)
"""

def Picture(memory):
    p = numpy.frombuffer(memory,numpy.uint8).reshape(64,128) & 3
    rows = (p[:,126] & 2) | (p[:,125] >> 1)
    return COLOURS[MAP[rows[:,None],p]]

def Compare(cartridge,keys,fields,out):
    name = os.path.basename(cartridge)
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(d + "/roms/channelf")
        for f in os.listdir(ROMS): shutil.copy(os.path.join(ROMS,f),d + "/roms/channelf")
        cart = []
        if name != "none": shutil.copy(cartridge,d + "/cart.bin");cart = [ "-cart",d + "/cart.bin" ]
        held = [ re.fullmatch(r"([LRB])(\w)@(\d+)-(\d+)",k).groups() for k in keys ]
        text = ",".join('{{ "{0}",{1},{2},{3} }}'.format(NAMES[k[0]][0],1 << NAMES[k[0]][1].index(k[1]),*k[2:]) for k in held)
        ms = fields * FRAME * 1000 // CLOCK
        open(d + "/keys.lua","w").write(LUA.format(text,ms))
        m = subprocess.run([ "mame","channelf","-bios","sl31253" ] + cart + [ "-rompath",d + "/roms","-video","none","-sound","none","-nothrottle",
                             "-autoboot_script",d + "/keys.lua","-autoboot_delay","0","-seconds_to_run",str(ms // 1000 + 3),"-cfg_directory",d,"-nvram_directory",d,
                             "-skip_gameinfo" ],env = QUIET,cwd = d,stdin = subprocess.DEVNULL,capture_output = True,text = True,timeout = 120)
        o = subprocess.run([ EMULATOR,"-storage",d,"-headless","-speed","0","-frames",str(fields),"-dump",d + "/ours.bin" ] + ([ "-cart",cartridge ] if cart else []) +
                           [ w for k in keys for w in ("-hold",k) ],env = QUIET,cwd = ROOT,stdin = subprocess.DEVNULL,capture_output = True,text = True,timeout = 120)
        if not os.path.exists(d + "/theirs.bin"): return name,None,"MAME : " + (m.stderr + m.stdout).strip()[-200:]
        if not os.path.exists(d + "/ours.bin"): return name,None,"ours : " + (o.stdout + o.stderr).strip()[-200:]
        theirs,ours = Picture(open(d + "/theirs.bin","rb").read()),Picture(open(d + "/ours.bin","rb").read()[0x10000:])
    both = numpy.full((64,260,3),(255,128,0),numpy.uint8);both[:,:128] = ours;both[:,132:] = theirs
    Image.fromarray(both).resize((1040,256),Image.NEAREST).save(os.path.join(out,name + ".png"))
    return name,(ours == theirs).all(axis = 2).sum() * 100 / 8192,""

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
        work = lambda c: Compare(c if c == "none" else os.path.abspath(c),[ k for k in args.keys.split(",") if k ],args.fields,args.out)
        for name,percent,note in pool.map(work,all):
            same += percent == 100
            print("{0:<76} {1}{2}".format(name,"FAILED " if percent is None else "{0:5.1f}%".format(percent),note))
    print("{0} of {1} are the same".format(same,len(all)))

if __name__ == "__main__": Main()
