# Cartridges

A file is a copy of the cartridge's ROM, with nothing added, of up to 12K.

| | |
| --- | --- |
| Up to 4K | At $0000. A 2K one is there twice. Other sizes have $FF after them |
| To 8K | The second 4K is at $2000 |
| To 12K | The third is at $3000 |

**Golf** is 6K, and its last 2K is at $4000. Nothing in the file says so. So the long branches are counted in 6K ones, and if more of them go to $4000 than to $2000, that is where it is put. A copy of 8K with nothing in the last 2K is a 6K one too.

A file that is really a zip isn't taken. There was one in a collection, called `.bin`.

## Writing one

`development/hardware.md` has the memory, and the video chip. The CPU starts at $0000. There are no interrupts : programs wait for its sense pin, which is 1 while the television goes back to the top.
