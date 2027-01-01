// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself, gamepads, and starting a cartridge
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Esc                Turn it off and on
//      Ctrl-F12                Turbo, on or off
//      Delete                  The console's RESET button
//
//      A gamepad is a controller : its stick is the stick, and the bottom button or the shoulders its fire button, which is the keypad's 2. X is
//      1, and B is 3. Start is the console's START, Select its OPTION and Y its DIFFICULTY.
//

#include "arcadia.h"
#include "arc_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define KEYPAD_1        (1 << 0)
#define KEYPAD_3        (1 << 2)

static volatile bool turboWanted = false,resetWanted = false,clearWanted = false;
static const char *problem = "";

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    const bool isDebuggers = DBGIsStopped();
    DBGKeyPressed(code);
    if (isDebuggers) return;
    #endif
    if (code == KEY_DELETE) clearWanted = true;
    if (code == KEY_ESC && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }
void INPRestart(void) { MCHReset(); }
const char *INPProblem(void) { return problem; }

bool INPStartFile(const char *name) {
    const char *p = CARInsert(name);
    problem = (p == NULL) ? "" : p;
    if (p != NULL) { LOG("%s : %s",name,p);return false; }
    if (name[0] != '\0') LOG("Cartridge : %s",CARTitle());
    INPRestart();
    return true;
}

static int8_t _Most(int value) { return (value > 127) ? 127 : (value < -127) ? -127 : value; }

static CONGAMEPAD _Gamepad(const HIDGAMEPAD *p) {
    CONGAMEPAD g = { .isThere = p != NULL && p->connected };
    if (!g.isThere) return g;
    g.x = _Most(p->lx);g.y = _Most(p->ly);
    g.ways = ((p->dx > 0) ? STICK_RIGHT : (p->dx < 0) ? STICK_LEFT : 0) | ((p->dy > 0) ? STICK_DOWN : (p->dy < 0) ? STICK_UP : 0) |
             ((p->buttons & (HIDPAD_A | HIDPAD_LB | HIDPAD_RB)) ? STICK_FIRE : 0);
    g.keys = ((p->buttons & HIDPAD_X) ? KEYPAD_1 : 0) | ((p->buttons & HIDPAD_B) ? KEYPAD_3 : 0);
    g.console = ((p->buttons & HIDPAD_MENU) ? CONSOLE_START : 0) | ((p->buttons & HIDPAD_VIEW) ? CONSOLE_OPTION : 0) |
                ((p->buttons & HIDPAD_Y) ? CONSOLE_DIFFICULTY : 0);
    return g;
}

void INPUpdate(void) {
    for (int i = 0;i < PLAYERS;i++) {
        const CONGAMEPAD g = _Gamepad(HIDReadGamepad(i));
        CONSetGamepad(i,&g);
    }
    if (clearWanted) { clearWanted = false;MCHPressReset(); }
    if (turboWanted) { turboWanted = false;MCHSetSpeed(MCHGetSpeed() == 0 ? MCH_NORMAL : 0); }
    if (resetWanted) { resetWanted = false;INPRestart(); }
}
