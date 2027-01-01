// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arc_module.h
//      Purpose :   Emerson Arcadia 2001 : its parts.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine, and what goes with it. (The framework is the Magnavox Odyssey 2 emulator's.)
//

#pragma once

#ifndef RUNTIME
#include "sdkconfig.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include "cpu_module.h"

enum { MODEL_ARCADIA,MODEL_MPT03,MODELS };

//
//      Time is in parts of a television's colour cycle : halves in America, and quarters in Europe.
//
typedef struct {
    const char *name;
    int clock;                                                                      // Of those, in a second
    int cycle;                                                                      // in one of the CPU's clocks
    int line,lines;                                                                 // in a line, and lines in a frame
    int blank;                                                                      // The line that the blank at the bottom starts on
} MCHMODEL;

#define MCH_NORMAL      (100)                                                       // Speeds are percentages
#define MCH_MAX_SPEED   (1600)
#define MCH_MIN_SPEED   (25)
#define PEEK_SIZE       (0x8000)

#define SEEN_ABOVE      (12)                                                        // Lines shown above the chip's first,
#define SEEN_HEIGHT     (240)                                                       // and how many in all
#define SEEN_WIDTH      (192)
typedef struct {
    uint8_t row;                                                                    // 0-239
    bool all;                                                                       // Draw it even if it is the same
    uint8_t pixels[SEEN_WIDTH];                                                     // 0-7
} MCHLINE;

typedef struct {
    uint64_t cycles,busy;                                                           // The CPU's clocks, and microseconds
    uint32_t frames,drawn;
} MCHSTATISTICS;

//      arc_machine.c
bool MCHInitialise(void);                                                           // false if there isn't enough memory
void MCHSetModel(int model);                                                        // Then reset it
int MCHGetModel(void);
const MCHMODEL *MCHModel(int model);
const MCHMODEL *MCHThis(void);                                                      // The one that it is
void MCHReset(void);                                                                // Turn it off, and on
void MCHPressReset(void);                                                           // The console's RESET button
void MCHRunFrame(bool draw);
int64_t MCHClock(void);                                                             // The time since the start, at the frame's start
int MCHFrameTime(void);                                                             // Microseconds
uint8_t MCHPeek(uint16_t address);
void MCHPoke(uint16_t address,uint8_t data);                                        // Any of it, the ROM too
void MCHGetDebugInfo(int n,char *buffer);                                           // A name, a tab and a value
//      arc_run.c
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int percent);                                                      // 0 is flat out
int MCHGetSpeed(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
MCHSTATISTICS *MCHGetStatistics(void);
//      arc_uvi.c : the video chip, a 2637. Addresses are 000-2FF.
#define UVI_SIZE        (0x0300)
void UVIReset(void);
uint8_t UVIRead(int address);
void UVIWrite(int address,uint8_t data);
void UVILine(int line,bool draw,bool all);                                          // The beam starts this line
bool UVIIsBlank(void);                                                              // The CPU's sense
int UVIGetLine(void);
uint8_t UVISound(void);                                                             // 0-7, in this line
//      arc_characters.c : the ones that are in the chip
#define OWN_SHAPES      (0x38)                                                      // The first that is from its memory
void CHAInitialise(void);
uint8_t CHAShape(int character,int line);                                           // 0-7. Bit 7 is on the left
//      arc_video.c
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
bool VIDStart(void);                                                                // A frame : true if all of it is to be drawn
void VIDLine(const MCHLINE *l);
void VIDEnd(void);
//      arc_sound.c
bool AUDInitialise(int sampleRate);
void AUDWrite(uint8_t level,int64_t now);                                           // 0-7
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
void AUDSetOn(int on);                                                              // The menu's "Sound"
int AUDGetOn(void);
//      arc_cartridge.c
#define CART_MOST       (0x3000)
#define CART_TITLE      (33)
#define CART_PAGE       (0x1000)                                                    // The CPU has 8 of these
const char *CARCheck(int32_t size);                                                 // NULL, or what is wrong with a file
const char *CARInsert(const char *name);                                            // On the storage, "" for none. Then the machine is to be reset
const char *CARInsertData(const char *name,const uint8_t *data,int32_t size);       // Or one that has been read
uint8_t *CARPage(int page);                                                         // What is in 0-7. NULL for the video chip
bool CARIsIn(void);
const char *CARWhere(void);                                                         // Its file, or ""
const char *CARTitle(void);
//      arc_controls.c
#define PLAYERS         (2)
#define PAD_COLUMNS     (3)
#define PAD_KEYS        (12)
enum { STICK_UP = 1,STICK_RIGHT = 2,STICK_DOWN = 4,STICK_LEFT = 8,STICK_FIRE = 16 };
enum { CONSOLE_START = 1,CONSOLE_OPTION = 2,CONSOLE_DIFFICULTY = 4 };
typedef struct {
    bool isThere;
    int8_t x,y;                                                                     // The stick, -127 to 127
    uint8_t ways;                                                                   // STICK_, from its pad and buttons
    uint16_t keys;                                                                  // A bit for each of the keypad's : 1 to 9, CLEAR, 0, ENTER
    uint8_t console;
} CONGAMEPAD;
void CONUpdate(void);                                                               // Once a frame
uint8_t CONKnob(int player,bool isAcross);                                          // 0 is left or up, and FF right or down
uint8_t CONKeypad(int player,int column);                                           // Bits 3 to 0 are its keys, from the top, and 1 is down
uint8_t CONConsole(void);                                                           // The buttons on the console
void CONHoldStick(int player,uint8_t bits);                                         // From control.py
void CONHoldKeypad(int player,uint16_t keys);
void CONHoldConsole(uint8_t bits);
bool CONAddHold(const char *spec);                                                  // -hold 1U@1000-2000 : milliseconds. false if it isn't understood
void CONSetGamepad(int player,const CONGAMEPAD *g);
void CONSetReturns(int on);                                                         // The sticks go back to the middle
int CONGetReturns(void);
