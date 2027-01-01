# Using it

It is a Fairchild Channel F : an F8 at 1.79MHz, 128 x 64 pixels in four colours a row, three tones and two controllers. It needs ROMs : `roms.md`.

## Playing

1. Put a cartridge in, with "Cartridge" in the menu (Ctrl-F11), or leave it empty for Hockey and Tennis, which are built in.
2. `G?` asks which game : press **1 to 4**, the buttons on the console. Then most say `S?`, and **4 starts**.
3. Play with the **right** controller, if there is one player.
4. To choose another, press the console's RESET button, which is **Delete** or **Backspace**.

| The console's buttons | At `G?` | At `S?` |
| --- | --- | --- |
| 1, TIME | Game 1 | It asks `T?` : how long, with 1 to 4 |
| 2, MODE | Game 2 | It asks `M?` : which way of playing, with 1 to 4 |
| 3, HOLD | Game 3 | In a game, it stops it, and says `S?` |
| 4, START | Game 4 | Start, or go on |

With nothing in, 1 is Hockey and 2 is Tennis.

## The controllers

Each is a handle with a knob on top, which goes eight ways, **twists** both ways, **pulls up** and **pushes down**. Many games use the twist, to turn or to aim, and the push to fire.

| | Left | Right | Or, right |
| --- | --- | --- | --- |
| Forward, back | `W` `S` | Up, down | `I` `K` |
| Left, right | `A` `D` | Left, right | `J` `L` |
| Twist left, right | `Q` `E` | `Z` `X` | `U` `O` |
| Pull up | `R` | `C` | `P` |
| Push down | `F` | Space | `;` |

They go by where the keys are, not what is on them.

**A gamepad** is a controller : the first is the right one, unless "Gamepads" in the menu says otherwise. The stick or pad moves it, the bottom button pushes it down, the top one pulls it up, and the left and right ones twist it, as the shoulders do. Select is the console's 1 and Start its 4.

## On a PC

```
make -C source/channelf emulator
build/channelf -cart maze.bin
```

It needs a C compiler, CMake and SDL3. `build/channelf --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-console <name>` | `f`, `ii` (System II) or `european` |
| `-start <file>` | A cartridge on the storage |
| `-cart <file>` | The same, from anywhere on the PC. `-load` does it too |
| `-load <file>@<address>` | Any file, put in memory at that address, in hexadecimal |
| `-speed <n>` | Times real speed, 0.25 to 16. 0 is flat out |
| `-mute` | No sound |
| `-hold <switch>@<from>-<to>` | Hold a switch, from one time to another in milliseconds. `LU` is the left controller up (`U D L R`, `A` and `C` to twist it, `P` pull and `F` push), and `B1` the console's first button |
| `-debug` | Start in the debugger |
| `-frames <n>` `-screenshot <file>` `-dump <file>` `-samples <file>` | Run for so long, then save the picture, the memory or the sound |
| `-storage <dir>` `-headless` `-control [port]` | Where the "SD card" is, no window, and `control.py` |

## Cartridges

"Cartridge", in the menu, lists them. RETURN starts one. A letter goes to the next name that starts with it. ESC closes the list. They are plain copies of the ROM, `.bin`, `.rom` or `.chf`. A file in red isn't one, and it says why.

It looks in `/software/fairchild-channel-f` first. The last one chosen here is in again the next time, until "Take it out".

## The emulator's own keys

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Delete, Backspace | The console's RESET button |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo : as fast as it will go, and back to normal |
| Ctrl-Escape | Restart, as if it was turned off and on |

## The menu

Arrow keys move and change, and RETURN chooses. The console stops while it is open. What you choose is kept in `channelf.cfg`, which is in `/software/fairchild-channel-f` on the board.

- **Console** : it turns off and on when this changes. The System II and the European one need `sl90025.rom`.
- **Speed** : of everything. It isn't kept.
- **Gamepads** : which controller the first one is.

## The debugger

It shows the F8's registers, the program and memory. `IO` is what was last written to ports 0, 1, 4 and 5.

| | |
| --- | --- |
| F1 | Restart |
| F2 | Go back to where it is |
| F5, Escape, Scroll Lock | Run |
| F7 | One instruction |
| F8 | The same, but all of a routine that it calls |
| F9 | A breakpoint, or none |
| 0-9, A-F | The program's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab | The picture, while it is held |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts cartridges, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
