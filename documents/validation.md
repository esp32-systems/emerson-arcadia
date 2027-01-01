# What was tried

1st January 2027, on the PC unless it says otherwise. No real one was there to compare it with.

## The tests

The 2650's own (`make -C source/components/cpu2650/test`) : 700,256 checks, none wrong. The console's (`python3 source/tests/arcadia/run.py`) : 200, none wrong. `development/tests.md` says what they are.

## Against MAME

79 cartridges were run in both, and the pictures compared. It was as an Arcadia 2001.

| | The same, pixel for pixel | |
| --- | --- | --- |
| After 360 fields, before any key | 69 of 79 | The others were 98.6% to 99.95% |
| After 500, with START pressed twice, the button, and the stick moved | 43 of 79 | In the others what is moving, or chosen by chance, wasn't the same |

Of the ten, Horse Racing has a 7, which is drawn another way here (`development/sources.md`). The Colours Demo changes its objects' colours all the time, and they are seen here as it does. In the rest what is moving was a pixel or a letter on.

## Programs

All 79 started, and nearly all were in play after START. Among them were 3D Soccer, Alien Invaders, Breakaway, Cat Trax, Doraemon, Escape, Golf, Grand Slam Tennis, Hobo, Jump Bug, Jungler, Macross, Mobile Soldier Gundam, Pleiades, Red Clash, Route 16, Spiders and Tetris.

The Dictionary's two halves do nothing when they are put in alone, as the real ones wouldn't.

## On Windows

It was run with Wine. Cat Trax, Escape, Jungler and Mobile Soldier Gundam, with START pressed and the stick moved, had the same picture as on Linux, dot for dot.

## On the board

Full speed : 60.0 fields a second as an Arcadia 2001, and 50.0 as an MPT-03. Flat out, with Cat Trax in, it did 360 fields a second, six times real speed, and as an MPT-03 333. Cat Trax, Jungler and Spiders were started there.
