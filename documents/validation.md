# What was tried

31st December 2026, on the PC unless it says otherwise. No real one was there to compare it with.

## The tests

`python3 source/tests/channelf/run.py` : 128 checks, none wrong, for all three consoles. `development/tests.md` says what they are.

## Against MAME

**All 34 cartridges, and the console with none, had the same picture as MAME 0.289, pixel for pixel**, after 6 seconds with nothing pressed.

**With a game chosen and started, 33 of the 35 were still the same**, after 10 seconds. The other two are both of Maze, which draws a new maze each time from what is in memory.

MAME calls the console's buttons 2 and 3 HOLD and MODE. They are MODE and HOLD : the ROM says `M?` for 2, and stops the game for 3.

## Programs

Each cartridge was started, with 1, 1 and then 4 pressed, and the right controller pushed down and moved left, and its picture looked at. All 34 played, or asked for something.

## On Windows

It was run with Wine. Maze, Alien Invasion and the chess cartridge, being played, had the same picture as on Linux, dot for dot.

## On the board

All three consoles at full speed, with every field drawn : 60.6 a second, and 50.0 on the European one. It takes about 6% of core 0. Alien Invasion, Video Whizball and Dodge It were seen there. The owner tried it, and it seemed fine.
