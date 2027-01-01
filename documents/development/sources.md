# Sources

| Source | |
| --- | --- |
| "Signetics MOS Microprocessor Data Manual", 1982 and 1983 | The 2650, and what the 2637 can do |
| MAME : `arcadia.cpp`, `arcadia_v.cpp`, `arcadia_a.cpp`, `bus/arcadia`, `s2650` | The memory, the video chip's registers, the clocks, the blank, the controllers, Golf, and how the 2650 behaves where its manual doesn't say. Some of what is written there is by the owner, from long before this. Facts only : none of its code is used |
| The games | When the video chip takes what it is given, and the sound's pitch |

`hardware.md` has what they said.

**The characters** in the chip were drawn again, to look as they do on a screen. MAME has them as somebody read them from a screen. The top of its 7 is a pixel to the left of the rest, which no other character has, so that was taken for a slip.

## What the games showed

- Space Raiders and Space Squadron wait for the first row of characters to start, and then turn off the two colours, which that row is to have. 3D Bowling does it too, and Space Attack does it with how far across they are. So a row keeps what it had when it started.
- Red Clash and Grand Slam Tennis write where the objects are in the middle of the picture, and their shapes after it. Shown at once, a player never appears. So where they are is for the next frame.
- The notes of Macross's tune are 32, 36, 48 and 54 with one added to the pitch, which are the right distances apart, and Super Bug's are 20, 24, 30 and 40. Without it they are out of tune.

## Code from the owner's other projects

| | |
| --- | --- |
| `arcadia` | The shape is `magnavox-odyssey2`'s. The machine and the video chip are new, and the sticks are `videobrain`'s |
| `cpu2650` | New. Its debugger is `magnavox-odyssey2`'s |
| The others | From `magnavox-odyssey2` |

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
