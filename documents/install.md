# Installing the Emerson Arcadia 2001 emulator

The emulator runs on the Olimex ESP32-P4-PC board, or on a Windows or Linux PC. It needs no ROMs.

## Installing it on the board

You need the file `arcadia-board.bin`. You copy it to the board over USB with a program called esptool.

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `arcadia-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 arcadia-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 arcadia-board.bin
   ```

When it has finished, the board restarts and runs the emulator.

If you build it yourself, the file is `source/arcadia/build/board/p4/firmware.factory.bin`.

### The SD card

Put the board's SD card in your PC.

Make the directory `emerson-arcadia`, and put cartridges in it.

Put the card back in the board and restart it.

### If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use, by putting `--port COM3` (or whichever it is) before `write-flash`. On Windows, Device Manager shows this under "Ports".

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```

**The port is busy.** Close any other program that is using the board, such as a serial terminal.

## Installing it on Windows

There is nothing to install: the emulator runs from its own folder.

1. Unpack the Windows download into a folder, such as `C:\arcadia`. Keep `arcadia.exe` and `SDL3.dll` together.
2. Double-click `arcadia.exe`. With no cartridge the picture is blank : press Print Screen, and choose one with "Cartridge".

### Starting a game

Press Print Screen, and choose a cartridge's file with "Cartridge". `usage.md` has the keys.
