# The tests

`make -C source/components/cpu2650/test` is the 2650's : `../components/cpu2650.md`.

`python3 source/tests/arcadia/run.py` needs `build/arcadia`, and nothing else. It takes about 4 seconds, and GitHub runs it too.

**It makes cartridges of its own**, which are small 2650 programs. It draws what each picture should be another way, by things and not by lines, and compares every pixel, and what has touched what. With them :

- Characters chosen by chance in every row, with the usual colours and with any two, 13 rows and 26, high and low, moved across, and starting at each end.
- Graphics, and rows that change in and out of them.
- Objects of each size and colour, on characters, on each other, and at the edges.
- Colours changed as a row starts, which are for the next.
- The places that the video chip is at, and that the cartridge can't be written to.
- Each size of cartridge, and ones like Golf.
- Every key, button and way of both sticks.
- For each console : a blank in each field, where it starts, and how fast the CPU is.
- The sound's pitch, how loud it is, and its noise.
- Files that aren't cartridges.

`python3 source/tests/mame/compare.py <cartridge or directory>` compares the pictures with MAME's. It needs MAME.
