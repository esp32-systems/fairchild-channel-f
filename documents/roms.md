# The ROMs

They are the console's own program : drawing, choosing a game, and Hockey and Tennis. They aren't in the repository, or built in.

## Where they go

**In `/systems/roms/fairchild-channel-f` on the SD card.** Make the two directories, and put them there, with these names. **The first two are needed**, and the third only for the System II and the European one.

- If one is missing, or is the wrong size, the display says so. It starts by itself when it is there.
- Or send them from the PC to a board that is running, even one that is waiting : put them in `build/roms/fairchild-channel-f`, then `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, or the one that you are in, so it is `systems/roms/fairchild-channel-f/` in that. If they aren't there, `roms/fairchild-channel-f/` beside the program is looked in.

## What is needed

| File | Bytes | | SHA-256 |
| --- | --- | --- | --- |
| `sl31253.rom` | 1024 | The first half, the Channel F's | `876a263d28d8f9e9f51785b91269393f06599debae9ba2ef1cba67a283504e2c` |
| `sl31254.rom` | 1024 | The second half, for all of them | `a8d2c0d958b8ea0ee2855b5416993c149a3050cb3c85b781404d3c2a233defc1` |
| `sl90025.rom` | 1024 | The first half, the later consoles' | `bf3755d849438034f3ff92bde357310074c09088b22cf33e512ec06c65d4eaab` |

They have the same names in MAME, where they are in `channelf.zip`.

## May they be published ?

Nothing was found that says so. They are Fairchild's, so they aren't here.
