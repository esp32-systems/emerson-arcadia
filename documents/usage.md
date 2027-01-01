# Using it

It is an Emerson Arcadia 2001 : a 2650 that does 298,000 cycles a second, a picture of 16 by 13 or 26 characters with four objects, in 8 colours, one sound, and two controllers that each have a stick and a keypad. There is nothing in it but what is on the cartridge.

## Playing

1. Put a cartridge in, with "Cartridge" in the menu (Ctrl-F11). **With none there is only a blank picture.**
2. Most have a title, and begin when START is pressed, which is **F1**, or the space. OPTION (F2) and DIFFICULTY (F3) choose the kind of game, before that. Some ask for a number on the keypad, and ENTER.
3. To start again, press the console's RESET button, which is **Delete**.

## The controllers

| | Player 1 | Player 2 |
| --- | --- | --- |
| The stick | The arrow keys | 8, 2 or 5, 4 and 6 on the numeric keypad |
| The fire button | Ctrl | 0 on the numeric keypad |
| The keypad's 1 2 3 | 1 2 3 | Q W E |
| 4 5 6 | 4 5 6 | A S D |
| 7 8 9 | 7 8 9 | Z X C |
| CLEAR 0 ENTER | Backspace, 0, Return | V B N |

The fire button is the keypad's 2, as on the real one : a game can't tell them apart.

**The sticks are like a modern gamepad's** : they say how far they are pushed. So :

- **The mouse is player 1's stick** as well. It moves it, and it stays there, and the left button fires. A key or the gamepad takes it back. It is good for games with a bat, such as Breakaway.
- A key pushes a stick all the way, quickly but not at once, and it goes back to the middle when you let go.
- **"Sticks return"** in the menu, if it is off, makes the keys move a stick slowly, and leave it where it is.

**Gamepads** : the first is player 1's controller, and the second player 2's. Its stick or its pad is the stick, and the bottom button or a shoulder fires. X is the keypad's 1, and B is 3. Start is START, Select OPTION, and Y DIFFICULTY.

## On a PC

```
make -C source/arcadia emulator
build/arcadia -cart cattrax.bin
```

It needs a C compiler, CMake and SDL3. `build/arcadia --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-console <name>` | `arcadia` or `mpt03` |
| `-start <file>` | A cartridge on the storage |
| `-cart <file>` | The same, from anywhere on the PC. `-load` does it too |
| `-load <file>@<address>` | Any file, put in memory at that address, in hexadecimal |
| `-speed <n>` | Times real speed, 0.25 to 16. 0 is flat out |
| `-mute` | No sound |
| `-hold <switch>@<from>-<to>` | Hold a switch, from one time to another in milliseconds. `1U` is the first player's stick up (`U R D L`, and `F` its button), `15` their 5 (`0` to `9`, `C` CLEAR and `E` ENTER), and `CS`, `CO` and `CD` the console's START, OPTION and DIFFICULTY |
| `-debug` | Start in the debugger |
| `-frames <n>` `-screenshot <file>` `-dump <file>` `-samples <file>` | Run for so long, then save the picture, the memory or the sound |
| `-storage <dir>` `-headless` `-control [port]` | Where the "SD card" is, no window, and `control.py` |

## Cartridges

"Cartridge", in the menu, lists them. RETURN starts one. A letter goes to the next name that starts with it. ESC closes the list. They are plain copies of the ROM, `.bin` or `.rom`. A file in red isn't one, and it says why.

It looks in `/software/emerson-arcadia` first. The last one chosen here is in again the next time, until "Take it out".

## The emulator's own keys

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| F1 or the space, F2, F3 | The console's START, OPTION and DIFFICULTY |
| Delete | The console's RESET button |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo : as fast as it will go, and back to normal |
| Ctrl-Escape | Restart, as if it was turned off and on |

## The menu

Arrow keys move and change, and RETURN chooses. The console stops while it is open. What you choose is kept in `arcadia.cfg`, which is in `/software/emerson-arcadia` on the board.

- **Console** : which it is. It turns off and on when this changes.
- **Speed** : of everything. It isn't kept.
- **Sticks return** : to the middle, when they are let go.

## The debugger

It shows the 2650's registers, the addresses that it is to return to, the program, and any memory. Both sets of R1-R3 are there, and the ones being used are brighter. `LN` is the line of the picture that it is on, and `RW` the row of characters. The video chip is at 1800 (`development/hardware.md`).

| | |
| --- | --- |
| F1 | Restart |
| F2 | Go back to where it is |
| F5, Escape, Scroll Lock | Run |
| F7 | One instruction |
| F8 | The same, but all of a routine that it calls |
| F9 | A breakpoint, or none |
| 0-9, A-F | The program's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab | The picture, while it is held |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts cartridges, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
