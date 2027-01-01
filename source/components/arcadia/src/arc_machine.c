// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arc_machine.c
//      Purpose :   Emerson Arcadia 2001 : its memory, and the frame.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The CPU has 32K, which here is 8 pages of 4K :
//
//          0000    The cartridge
//          1000    The video chip (arc_uvi.c), 1K, four times. 300-3FF of it are the same as 100-1FF
//          2000    The cartridge's second 4K
//          3000    As 1000, or its third
//          4000    As 0000-3FFF, as the top address line isn't used. Golf has its second part here
//
//      There is no ROM but the cartridge's, and no interrupts. The CPU's sense pin is 1 while the beam goes back to the top. Its ports
//      have nothing on them.
//
//      In America the colour clock is 3.579545MHz. The CPU's is a quarter of that, and a line is 227.5 of it. In Europe it is 4.433619MHz,
//      a fifth, and 283.75.
//

#include <string.h>
#include <stdio.h>
#include "common_module.h"
#include "arc_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define PAGES           (8)

static const MCHMODEL models[MODELS] = {
    { "Arcadia 2001",7159090,8,455,262,216 },
    { "MPT-03, 50Hz",17734476,20,1135,312,269 }
};

static uint8_t *readPage[PAGES];                                                    // NULL is the video chip
static int model = MODEL_ARCADIA;
static const MCHMODEL *this = &models[MODEL_ARCADIA];
static uint32_t resets = 0;
static int64_t frameStart = 0;                                                      // Ever
static int64_t before = 0;                                                          // and up to this CPUExecute()

int64_t MCHClock(void) { return frameStart; }
const MCHMODEL *MCHModel(int n) { return &models[n]; }
const MCHMODEL *KEEPINRAM(MCHThis)(void) { return this; }
int MCHGetModel(void) { return model; }
int MCHFrameTime(void) { return (int)((int64_t)this->line * this->lines * 1000000 / this->clock); }

/**
 * @brief      Where an address is in the video chip's.
 */
static inline int _InChip(uint16_t a) { return ((a & 0x300) == 0x300) ? (a & 0xFF) | 0x100 : a & 0x3FF; }

static inline uint8_t _Read(uint16_t a) {
    const uint8_t *page = readPage[a / CART_PAGE];
    return (page != NULL) ? page[a % CART_PAGE] : UVIRead(_InChip(a));
}

static inline void _Write(uint16_t a,uint8_t data) { if (readPage[a / CART_PAGE] == NULL) UVIWrite(_InChip(a),data); }

uint8_t MCHPeek(uint16_t a) { return (a < PEEK_SIZE) ? _Read(a) : 0xFF; }

void MCHPoke(uint16_t a,uint8_t data) {
    if (a >= PEEK_SIZE) return;
    if (readPage[a / CART_PAGE] != NULL) readPage[a / CART_PAGE][a % CART_PAGE] = data; else _Write(a,data);
}

#define CPU_READ8(a)            _Read(a)
#define CPU_WRITE8(a,d)         _Write(a,d)
#define CPU_IN(s,p)             (0xFF)
#define CPU_OUT(s,p,d)          { }
#define CPU_SENSE()             UVIIsBlank()
#include "cpu_execute.h"

void MCHGetDebugInfo(int n,char *buffer) {
    if (n == 0) sprintf(buffer,"LN\t%d RW %X",UVIGetLine(),MCHPeek(0x18FF) & 15);
}

// *******************************************************************************************
//
//                                   Starting, and reset
//
// *******************************************************************************************

bool MCHInitialise(void) {
    CHAInitialise();
    return VIDInitialise();
}

void MCHSetModel(int n) { model = n;this = &models[n]; }

/**
 * @brief      The console's RESET button : it resets the CPU, and nothing else.
 */
void MCHPressReset(void) {
    resets++;
    CPUReset();
}

void MCHReset(void) {
    for (int p = 0;p < PAGES;p++) readPage[p] = CARPage(p);
    memset(cpu2650.r,0,sizeof(cpu2650.r));
    UVIReset();
    MCHPressReset();
    VIDRedraw();
}

// *******************************************************************************************
//
//                                         A frame
//
// *******************************************************************************************

/**
 * @brief      Run the CPU to a time. It can take several goes, as the debugger may stop it.
 *
 * @return     false if it was reset on the way, or it is all being closed.
 */
static bool KEEPINRAM(_RunTo)(int64_t time) {
    const uint32_t was = resets;
    while (before < time) {
        const int ran = CPUExecute((int)((time - before + this->cycle - 1) / this->cycle));
        before += ran * this->cycle;
        MCHGetStatistics()->cycles += ran;
        #ifdef CPU_DEBUGGER
        if (!COMAppRunning()) return false;                                         // (The debugger ran nothing.)
        #endif
        if (resets != was) return false;
    }
    return true;
}

void KEEPINRAM(MCHRunFrame)(bool draw) {
    static uint8_t level = 0;
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    CONUpdate();
    const bool all = draw && VIDStart();
    for (int line = 0;line < this->lines;line++) {
        UVILine(line,draw,all);
        const uint8_t now = UVISound();
        if (now != level) { level = now;AUDWrite(level,frameStart + line * this->line); }
        if (!_RunTo(frameStart + (line + 1) * this->line)) { frameStart = before;return; }
    }
    if (draw) VIDEnd();
    frameStart += this->line * this->lines;
    AUDAdvance(frameStart);
}
