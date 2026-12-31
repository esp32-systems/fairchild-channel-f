# Cartridges

A file is a copy of the cartridge's ROM, with nothing added, from 256 bytes to 256K. The console has it at $0800, and it goes up from there.

- **The first byte is $55.** The ROM looks for that, and jumps to $0802. A file that doesn't start with it is refused.
- The second byte isn't used.

## Memory of their own

The console has none but the F8's 64 bytes. Every cartridge has these here, so nothing has to say which it needs :

| | |
| --- | --- |
| $2800-$2FFF | 2K of RAM, if the file doesn't reach that far. The chess cartridge has it, and those people make now |
| Ports $20-$21 and $24-$25 | A 2102, 1K of single bits, as in Hangman and Maze. `chf_cartridge.c` says how it is used |

## Multi-cartridges

A file longer than 62K has banks of 8K, at $0800. A write to $3000-$3FFF chooses one : bits 0 to 4 are its number, and bit 5 is 4K further on. It has the RAM at $2800 too.

## Writing one

`development/hardware.md` has the memory and the ports. The first ROM has routines to clear the screen, draw characters and wait, which most cartridges use.
