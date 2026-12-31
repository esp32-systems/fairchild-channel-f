# The hardware

## The parts

An F8, which is two chips and a half : the 3850 CPU, with 64 bytes of memory and ports 0 and 1, and two 3851s, each with 1K of ROM and two ports. The first has 4 and 5. Then 2K x 2 bits of memory for each half of the picture, and TTL that shows it.

| | America | Europe |
| --- | --- | --- |
| The F8's clock | 1.7898MHz | 2MHz |
| Lines | 264 | 312 |
| Fields a second | 60.5 | 50.1 |
| The F8's clocks in a field | 29568 | 39936 |
| Lines for each row of pixels | 4 | 5 |

## Memory

| | |
| --- | --- |
| $0000-$03FF | `sl31253`, or `sl90025` in the later ones |
| $0400-$07FF | `sl31254` : Hockey and Tennis |
| $0800- | The cartridge : `../cartridges.md` |

## Ports

An F8's port is a latch, whose outputs are joined to the pins, upside down. So a read gives a 1 where a 1 was written, or where something outside pulls the pin down. **A program has to write 0 first**, and most do.

| | Read | Write |
| --- | --- | --- |
| 0 | Bits 0-3 : TIME, MODE, HOLD and START, **0 when it is pressed** | Bit 5 going on writes a pixel. Bit 6 on turns off the controllers |
| 1 | The right controller, 0 when pushed | Bits 6 and 7 : the pixel's colour, upside down |
| 4 | The left controller | Bits 0-6 : the pixel's column, upside down |
| 5 | | Bits 0-5 : its row, upside down. 6 and 7 : the tone |

A controller's bits are right, left, back, forward, twisted left, twisted right, pulled up and pushed down, from bit 0.

With bit 6 of port 0 on, the left controller reads 0, and so do bits 6 and 7 of the right one.

## The picture

128 x 64 pixels of 2 bits. A television shows about 102 x 58 of them, from (4,4).

**Columns 125 and 126 say which colours the row has.** Bit 1 of the pixel at 125 is the low bit of the number, and bit 1 of that at 126 the high one :

| | 0 | 1 | 2 | 3 |
| --- | --- | --- | --- | --- |
| 0 | Black | White | White | White |
| 1 | Light blue | Blue | Red | Green |
| 2 | Grey | Blue | Red | Green |
| 3 | Light green | Blue | Red | Green |

## The sound

Bits of the television's line counter, chosen by bits 6 and 7 of port 5 : 1 is on for 8 lines of 16 (1000Hz), 2 for 16 of 32 (500Hz), and 3 is two pulses of 32 lines in each 256, heard as 120Hz. A capacitor makes each die away, to a half in about 9ms, from when port 5 changes.
