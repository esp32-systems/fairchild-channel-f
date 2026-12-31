# components/channelf : the console

`chf_machine.c` has the memory, the ports and the frame. The F8 is built in it. `models` has what differs between the consoles : the ROM, the clock, and how long a frame, a row and a tone's step are.

**Memory** is 256 pages, each of which has where it is read and where it is written. `_MakeMap()` sets them, for the console and the cartridge. One that can't be written goes to a spare page.

**The picture's memory** is a byte for each pixel, 8K. The CPU only gets at it by the ports.

**A frame** is a number of the CPU's clocks, as nothing interrupts it. It runs to when the beam gets to each row, and that row is sent to be drawn.

`chf_run.c` keeps it in time : a frame at a time, by the clock, at the speed that was chosen.

## The picture : `chf_video.c`

Each row goes in a queue to core 1, which makes it 12 lines of the display, 4 at a time, with pixels 9 wide. A row that hasn't changed isn't drawn.

## The sound : `chf_sound.c`

Each change of the tone goes in a queue to core 1, with its time in clocks. There it is a counter, which bits of it make the tone, and a level that dies away.

## The controllers : `chf_controls.c`

Keys go by where they are on the keyboard. Gamepads, `control.py` and `-hold` press the same switches.

## Cartridges : `chf_cartridge.c`

The file is checked before the old one is taken out. `../cartridges.md` has what can be in one.
