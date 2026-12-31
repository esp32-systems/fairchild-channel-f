# Sources

| Source | |
| --- | --- |
| The console's ROMs | How the hardware is used |
| Fairchild's F8 manual | The CPU, and its times |
| MAME : `channelf.cpp`, `channelf_v.cpp`, `channelf_a.cpp`, `rom.cpp` | The ports, the colours, the sound's times and the cartridges' memory. Facts only : none of its code is used |

`hardware.md` has what they said. MAME also keeps each tone on for its first 2ms, which it says is a guess, and this doesn't.

## Code from the owner's other projects

| | |
| --- | --- |
| `cpuf8` | From `videobrain` |
| `channelf` | The shape is `rca-studio-ii`'s `studio2`. The machine and the picture are new |
| The others | From `rca-studio-ii` |

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
