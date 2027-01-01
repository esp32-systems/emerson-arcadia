// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arc_controls.c
//      Purpose :   Emerson Arcadia 2001 : the controllers, and the console's buttons.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each player has a stick, which says how far it is pushed, and a keypad. The fire buttons are the same as the keypad's 2 :
//
//                          Stick               Fire            Keypad 1 2 3 / 4 5 6 / 7 8 9 / CLEAR 0 ENTER
//          First           The arrows          Ctrl            1 to 9, Backspace, 0, Return
//          Second          The numeric         The numeric     Q W E / A S D / Z X C / V B N
//                          keypad's 8 4 6 2    keypad's 0
//
//      F1 or the space is the console's START, F2 its OPTION and F3 its DIFFICULTY.
//
//      A key moves a stick quickly, but not at once, and it goes back to the middle when it is let go. A gamepad's stick is followed exactly.
//      The mouse is the first player's stick too : it moves it, and it stays there, and the left button fires. A key or the pad takes it
//      back. And if the sticks don't return (the menu has it), keys and pads push a stick slowly, and it stays where it is let go.
//      (That is from videobrain's videobrain_joystick.c.)
//
//      control.py and -hold can hold everything as well, and they push a stick all the way at once.
//

#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "hid_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "arc_module.h"

#define MOST_HOLDS      (32)
#define WAYS            (5)
#define CONSOLE_KEYS    (3)
#define MIDDLE          (0x70)                                                      // Some games take 7F as pushed
#define MOST            (0xFF)
#define STEP            (26)                                                        // A field, for a key
#define DRIFT           (5)                                                         // A field, at most, if they don't return
#define MOUSE_COUNTS    (2)                                                         // The mouse's, for one step
#define NOTHING         (12)                                                        // Of 127 : a stick that isn't being used
#define FIRE_KEY        (1 << 1)                                                    // The keypad's 2
#define ALL_WAYS        (STICK_UP | STICK_RIGHT | STICK_DOWN | STICK_LEFT)

static const uint8_t stickCodes[PLAYERS][WAYS][2] = {                               // Up, right, down, left and the button
    { { KEY_UP },{ KEY_RIGHT },{ KEY_DOWN },{ KEY_LEFT },{ KEY_LEFTCTRL,KEY_RIGHTCTRL } },
    { { KEY_KP8 },{ KEY_KP6 },{ KEY_KP2,KEY_KP5 },{ KEY_KP4 },{ KEY_KP0 } }
};
static const uint8_t padCodes[PLAYERS][PAD_KEYS] = {
    { KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9,KEY_BACKSPACE,KEY_0,KEY_ENTER },
    { KEY_Q,KEY_W,KEY_E,KEY_A,KEY_S,KEY_D,KEY_Z,KEY_X,KEY_C,KEY_V,KEY_B,KEY_N }
};
static const uint8_t consoleCodes[CONSOLE_KEYS][2] = { { KEY_F1,KEY_SPACE },{ KEY_F2 },{ KEY_F3 } };
static const char ways[WAYS+1] = "URDLF",padNames[PAD_KEYS+1] = "123456789C0E",consoleNames[CONSOLE_KEYS+1] = "SOD"; // In -hold

typedef struct { int player;uint8_t ways;uint16_t keys;uint8_t console;int from,to; } HOLD; // Milliseconds

static HOLD holds[MOST_HOLDS];
static int holdCount = 0;
static CONGAMEPAD gamepads[PLAYERS];
static uint8_t heldStick[PLAYERS],heldConsole;
static uint16_t heldKeys[PLAYERS];
static int knobs[PLAYERS][2] = { { MIDDLE,MIDDLE },{ MIDDLE,MIDDLE } };             // Across, and down
static uint16_t keys[PLAYERS];
static uint8_t console;
static bool isReturning = true,isMouse = false;                                     // The mouse has the first player's
static bool isMouseDown = false;                                                    // Its button

uint8_t CONKnob(int player,bool isAcross) { return knobs[player][isAcross ? 0 : 1]; }
uint8_t CONConsole(void) { return console; }
void CONHoldStick(int player,uint8_t bits) { heldStick[player] = bits; }
void CONHoldKeypad(int player,uint16_t k) { heldKeys[player] = k; }
void CONHoldConsole(uint8_t bits) { heldConsole = bits; }
void CONSetGamepad(int player,const CONGAMEPAD *g) { gamepads[player] = *g; }
void CONSetReturns(int on) { isReturning = on != 0;isMouse = false; }
int CONGetReturns(void) { return isReturning; }

uint8_t CONKeypad(int player,int column) {
    const uint16_t k = keys[player] >> column;
    return ((k & 1) << 3) | ((k >> 3 & 1) << 2) | ((k >> 6 & 1) << 1) | (k >> 9 & 1);
}

bool CONAddHold(const char *spec) {
    char side,which;
    unsigned from,to;
    if (holdCount == MOST_HOLDS || sscanf(spec,"%c%c@%u-%u",&side,&which,&from,&to) != 4 || to <= from) return false;
    HOLD *h = &holds[holdCount];
    *h = (HOLD){ (side == '2') ? 1 : 0,0,0,0,from,to };
    if (which >= 'a') which &= ~0x20;
    const char *way = strchr(ways,which),*key = strchr(padNames,which),*button = strchr(consoleNames,which);
    if (side == '1' || side == '2') {
        if (way != NULL) h->ways = 1 << (way - ways); else if (key != NULL) h->keys = 1 << (key - padNames); else return false;
    } else if (side == 'C' || side == 'c') {
        if (button == NULL) return false;
        h->console = 1 << (button - consoleNames);
    } else return false;
    holdCount++;
    return true;
}

static bool _IsDown(const uint8_t *codes) {
    for (int i = 0;i < 2;i++) if (codes[i] != 0 && KBDIsUSBKeyDown(codes[i])) return true;
    return false;
}

static void _Add(int *knob,int change) {
    const int to = *knob + change;
    *knob = (to < 0) ? 0 : (to > MOST) ? MOST : to;
}

/**
 * @brief      Move a knob towards where a key pushes it, or back to the middle. (Or only push it, if they don't return.)
 */
static void _Push(int *knob,bool isLess,bool isMore) {
    if (!isReturning) { _Add(knob,isLess == isMore ? 0 : isLess ? -DRIFT : DRIFT);return; }
    const int to = (isLess == isMore) ? MIDDLE : isLess ? 0 : MOST,change = to - *knob;
    *knob += (change > STEP) ? STEP : (change < -STEP) ? -STEP : change;
}

static int _FromStick(int value) {
    const int knob = MIDDLE + value * ((value < 0) ? MIDDLE : MOST - MIDDLE) / 127;
    return (knob < 0) ? 0 : (knob > MOST) ? MOST : knob;
}

/**
 * @brief      See what the mouse has done, and move the first player's stick.
 */
static void _FromMouse(int *knob) {
    static int32_t lastX,lastY;
    static int moreX = 0,moreY = 0;                                                 // Moved, and not used yet
    static bool isKnown = false;                                                    // Where it was
    int32_t x,y,pressed;
    isMouseDown = false;
    if (!HIDGetMouseMovement(&x,&y)) return;
    if (isKnown) { moreX += x - lastX;moreY += y - lastY; }
    lastX = x;lastY = y;isKnown = true;
    if (moreX / MOUSE_COUNTS != 0 || moreY / MOUSE_COUNTS != 0) isMouse = true;
    _Add(&knob[0],moreX / MOUSE_COUNTS);_Add(&knob[1],moreY / MOUSE_COUNTS);
    moreX %= MOUSE_COUNTS;moreY %= MOUSE_COUNTS;
    HIDGetMouseStatus(&x,&y,&pressed);
    isMouseDown = (pressed & 1) != 0;
}

/**
 * @brief      A player's keys and stick.
 *
 * @param[in]  held  The ways that -hold has the stick
 */
static void _Player(int n,uint8_t held) {
    const CONGAMEPAD *g = &gamepads[n];
    uint8_t now = g->isThere ? g->ways : 0;
    for (int i = 0;i < WAYS;i++) if (_IsDown(stickCodes[n][i])) now |= 1 << i;
    for (int i = 0;i < PAD_KEYS;i++) if (KBDIsUSBKeyDown(padCodes[n][i])) keys[n] |= 1 << i;
    if (g->isThere) { keys[n] |= g->keys;console |= g->console; }
    held |= heldStick[n];
    if (((now | held) & STICK_FIRE) || (n == 0 && isMouseDown)) keys[n] |= FIRE_KEY;
    const int x = g->isThere ? g->x : 0,y = g->isThere ? g->y : 0;
    const bool isStick = x * x + y * y > NOTHING * NOTHING;
    if (n == 0 && (isStick || ((now | held) & ALL_WAYS))) isMouse = false;
    if (held & ALL_WAYS) {
        knobs[n][0] = (held & STICK_LEFT) ? 0 : (held & STICK_RIGHT) ? MOST : MIDDLE;
        knobs[n][1] = (held & STICK_UP) ? 0 : (held & STICK_DOWN) ? MOST : MIDDLE;
    } else if (isStick && isReturning) { knobs[n][0] = _FromStick(x);knobs[n][1] = _FromStick(y); }
    else if (isStick) { _Add(&knobs[n][0],x * DRIFT / 127);_Add(&knobs[n][1],y * DRIFT / 127); }
    else if (n != 0 || !isMouse) { _Push(&knobs[n][0],now & STICK_LEFT,now & STICK_RIGHT);_Push(&knobs[n][1],now & STICK_UP,now & STICK_DOWN); }
}

void CONUpdate(void) {
    const int64_t now = MCHClock() * 1000 / MCHThis()->clock;
    uint8_t held[PLAYERS] = { 0,0 };
    console = heldConsole;
    for (int n = 0;n < PLAYERS;n++) keys[n] = heldKeys[n];
    for (int i = 0;i < CONSOLE_KEYS;i++) if (_IsDown(consoleCodes[i])) console |= 1 << i;
    for (const HOLD *h = holds;h < holds + holdCount;h++) {
        if (now < h->from || now >= h->to) continue;
        held[h->player] |= h->ways;keys[h->player] |= h->keys;console |= h->console;
    }
    _FromMouse(knobs[0]);
    for (int n = 0;n < PLAYERS;n++) _Player(n,held[n]);
}
