# components/arcadia : the console

`arc_machine.c` has the memory and the frame. The 2650 is built in it.

**Time is in parts of the television's colour cycle**, half in America and a quarter in Europe, as a line is then a whole number of them : 455 or 1135. One of the CPU's clocks is 8 or 20, so a line isn't a whole number of those, and the CPU runs a little over and makes it up.

**The memory** is eight pages of 4K. One that is NULL is the video chip.

**A frame** is run a line at a time. The video chip does its line first, and then the CPU has the time of it.

`arc_run.c` keeps it in time : a frame at a time, by the clock, at the speed that was chosen.

## The video chip : `arc_uvi.c`

It draws on core 0, as programs read what has touched what. `UVILine()` is a line : `_Rows()` starts a row of characters if one is due, and takes its 16 codes and its colours ; `_Characters()` draws it, and marks what is solid ; and `_Objects()` draws the objects, and looks at what they touch.

A finished line is queued for `arc_video.c`, on core 1, which makes the display's lines. One that hasn't changed isn't drawn.

`UVISound()` is the sound, a line at a time.

`arc_characters.c` has the characters that are in the chip. The first 16 are worked out, and the others drawn.

## The sound : `arc_sound.c`

The video chip's level goes in a queue to core 1, with its time, when it changes.

## The controllers : `arc_controls.c`

A stick is two numbers, 0 to 255, which the video chip reads at the end of each picture. Keys push it there, and a gamepad's stick and the mouse set it. `control.py` and `-hold` press the same switches.

## Cartridges : `arc_cartridge.c`

The file is checked before the old one is taken out. `../cartridges.md` has what can be in one.
