# The hardware

| | Arcadia 2001 | MPT-03 |
| --- | --- | --- |
| The colour clock | 3.579545MHz | 4.433619MHz |
| The 2650's clock | A quarter of it, 894,886Hz | A fifth, 886,724Hz |
| A line | 227.5 of the colour clock, 56.9 of the CPU's | 283.75, and 56.75 |
| A field | 262 lines, 60.1 a second | 312, 50.1 |
| The blank starts | At line 216 | 269 |

There are two big chips, the 2650 and the 2637, and no ROM.

## The memory

| | |
| --- | --- |
| $0000-$0FFF | The cartridge |
| $1800-$1BFF | The video chip, which has all of the memory on it. It is also at $1000, $1400 and $1C00, and $1B00 is the same as $1900 |
| $2000-$2FFF | The cartridge's second 4K, and $3000 the third if there is one |
| $4000-$7FFF | The same as $0000-$3FFF. Golf has its second part at $4000 |

The CPU's sense is 1 in the blank. Its ports have nothing on them, and nothing interrupts it.

## The video chip

| | |
| --- | --- |
| $1800-$18CF | 13 rows of 16 characters |
| $18D0-$18EF, $18F8-$18FB | Free |
| $18F0-$18F7 | 4 objects : how far down, as 256 less it, and how far across, from 43 at the left of the characters |
| $18FC | How far down the characters start, as 255 less it |
| $18FD | 0-6 the sound's pitch, 7 any of two colours and two backgrounds |
| $18FE | 0-2 how loud, 3 the tone, 4 noise, 5-7 how far to the right the characters are moved |
| $18FF | The row that it is on in bits 0-3, 0 to 12, or 13 when it isn't in any. Bits 4-7 are 1 |
| $1900-$1902 | The first player's keypad, a column each. Bit 3 is the top one (1, 2, 3) and bit 0 the bottom (CLEAR, 0, ENTER). 1 is down |
| $1904-$1906 | The second's |
| $1908 | The console's buttons : 0 START, 1 OPTION, 2 DIFFICULTY |
| $1980-$19BF | 8 shapes of 8 bytes. The first four are the objects', and all are characters $38-$3F |
| $19F8 | 0-2 the other background, 3-5 the other colour, 6 26 rows, 7 graphics |
| $19F9 | 0-2 the background, 3-5 the colour, 6 the sticks across and not down, 7 characters 8 lines high and not 16 |
| $19FA | 0-2 the fourth object's colour, 3-5 the third's. 6 and 7 are 0 if they are twice as high |
| $19FB | The same, for the second and the first |
| $19FC | 0 in bits 0-3 : that object has touched a character |
| $19FD | 0 in bits 0-5 : these have touched, 1 and 2, 1 and 3, 1 and 4, 2 and 3, 2 and 4, 3 and 4 |
| $19FE, $19FF | The second player's stick, and the first's. 0 is left or up |
| $1A00-$1ACF | The other 13 rows |
| $1AD0-$1AFF | Free |

The colours are white, yellow, cyan, green, magenta, red, blue and black.

**A character** is 6 bits. Usually the other two are bits 1 and 2 of its colour, and bit 3 of $19F9 is bit 0. With bit 7 of $18FD, bit 6 chooses between the colours in $19F8 (0) and $19F9, and bit 7 between the backgrounds.

**Graphics** are six blocks in each character, three across of 3, 3 and 2 pixels. $C0 turns them on for the rest of its row, and $40 off.

**What is taken when** : a row's characters, with everything about their colours and how far across they are, when its first line starts. Where the objects are, at the top of the frame. Shapes, and the objects' colours, in each line. What has touched what is clear again at the top, and the sticks are measured in the picture and read in the blank.

**The sound** changes over after each pitch and one more lines. So it is the line rate, over twice that. 0 is none.
