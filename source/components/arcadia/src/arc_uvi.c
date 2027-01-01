// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arc_uvi.c
//      Purpose :   Emerson Arcadia 2001 : its video chip, a Signetics 2637 (the Universal Video Interface).
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It has the CPU's memory on it, 512 bytes, and 128 of its own :
//
//      000-0CF     The characters, 13 rows of 16. 0D0-0EF aren't used by it
//      0F0-0F7     4 objects : how far down each is (from 256), and how far across
//      0FC         How far down the characters start, from 255
//      0FD         0-6 the sound's pitch, 7 each character has any of 2 colours and 2 backgrounds
//      0FE         0-2 how loud, 3 a tone, 4 noise, 5-7 move the characters that many pixels to the right
//      0FF         The row that it is on, 0-12, or 13 when there is none
//      100-108     The keypads, and the console's buttons (arc_controls.c)
//      180-1BF     8 shapes. The first 4 are the objects', and all are characters 38-3F
//      1F8         0-2 the other background, 3-5 the other colour, 6 there are 26 rows, 7 they are graphics
//      1F9         0-2 the background, 3-5 the characters' colour, 6 which way the sticks are read, 7 characters are 8 lines high and not 16
//      1FA, 1FB    The objects' colours, 2 in each, and bits 6 and 7 are 0 for those that are twice as high
//      1FC, 1FD    What has touched what : a bit is 0 for an object and a character, or for a pair of objects. They are 1 again at the top
//      1FE, 1FF    The second player's stick, and the first's
//      200-2CF     The other 13 rows. Then 2D0-2FF aren't used
//
//      A character is 6 bits, and two for its colour : which two bits are is in _Colours(). A row that starts with C0 is graphics, and one with
//      40 isn't. Those have 6 blocks in each character.
//
//      It is done a line at a time, when the line starts. A row of characters is read at its first line, with its colours and how far across it is,
//      and where the objects are at the top of the frame. The shapes, and the objects' colours, are read in each line.
//
//      That is from what games do. Space Raiders waits for a row to start, and then sets the colours of the next ; and Space Attack does with how
//      far across they are. Red Clash and Grand Slam Tennis move objects in the middle of the picture, and change their shapes after it, so both
//      must be for the next one.
//
//      The other characters are in arc_characters.c.
//

#include <string.h>
#include "common_module.h"
#include "arc_module.h"

#define ROWS            (13)                                                        // of characters, in each part of the memory
#define COLUMNS         (16)
#define LEFT            (32)                                                        // Where the characters start
#define OBJECTS         (4)
#define OBJECT_LEFT     (43)                                                        // An object there is at the start of them
#define NO_ROW          (13)
#define NOISE           (0x00F0)                                                    // What the noise starts with

enum { POSITIONS = 0xF0,DOWN = 0xFC,PITCH,LOUDNESS,ROW,KEYPADS,CONSOLE = 0x108,SHAPES = 0x180,OTHER = 0x1F8,COLOUR,OBJECTS_23,OBJECTS_01,
       HIT_CHARACTER,HIT_OBJECT,STICK_2,STICK_1,LOWER = 0x200 };

static uint8_t reg[UVI_SIZE];
static int line,height = 262;                                                       // Where the beam is
static int row,rowLine;                                                             // The characters' row (NO_ROW), and the next line in it
static uint8_t text[COLUMNS],places[OBJECTS * 2];                                   // This frame's objects are at places
static uint8_t knobs[PLAYERS];
static uint8_t usual,other,shift;static bool isMixed;                               // The row's colours (1F9 and 1F8), how far across, and any of 2
static int count;static bool isHigh;static uint16_t noise;                          // The sound's
static MCHLINE job;

uint8_t UVIRead(int a) {
    if (a >= KEYPADS && a < SHAPES) {
        const int n = a - KEYPADS;
        if (a == CONSOLE) return CONConsole();
        return (a > CONSOLE) ? reg[a] : 0xF0 | (((n & 3) < PAD_COLUMNS) ? CONKeypad(n >> 2,n & 3) : 0);
    }
    if (a == ROW) return 0xF0 | row;
    return (a == STICK_1) ? knobs[0] : (a == STICK_2) ? knobs[1] : reg[a];
}

void UVIWrite(int a,uint8_t data) {
    if (a == PITCH && (data & 0x7F) == 0) noise = NOISE;
    reg[a] = data;
}

bool UVIIsBlank(void) { return line >= MCHThis()->blank; }
int UVIGetLine(void) { return line; }

void UVIReset(void) {
    memset(reg,0,sizeof(reg));memset(places,0,sizeof(places));memset(knobs,0x70,sizeof(knobs));
    line = 0;row = NO_ROW;rowLine = height;
    count = 0;isHigh = false;noise = NOISE;
}

// *******************************************************************************************
//
//                                          A line
//
// *******************************************************************************************

/**
 * @brief      What is in a line of a character. Graphics have 6 blocks : 3 across, of 3, 3 and 2 pixels.
 */
static inline uint8_t _Shape(uint8_t c,int l,bool isGraphics) {
    c &= 0x3F;
    if (isGraphics) {
        const int blocks = (l < 4) ? c : c >> 3;
        return ((blocks & 1) ? 0x03 : 0) | ((blocks & 2) ? 0x1C : 0) | ((blocks & 4) ? 0xE0 : 0);
    }
    return (c >= OWN_SHAPES) ? reg[SHAPES + (c - OWN_SHAPES) * 8 + l] : CHAShape(c,l);
}

/**
 * @brief      A character's two colours.
 */
static inline void _Colours(uint8_t c,uint8_t *ink,uint8_t *paper) {
    if (isMixed) {
        *ink = (((c & 0x40) ? usual : other) >> 3) & 7;
        *paper = ((c & 0x80) ? usual : other) & 7;
    } else {
        *ink = ((usual >> 3) & 1) | ((c >> 5) & 6);
        *paper = usual & 7;
    }
}

/**
 * @brief      Draw the line of the characters that it is on.
 *
 * @param      pixels  The line
 * @param      solid   Set for each pixel of a character
 */
static inline void _Characters(uint8_t *pixels,bool *solid) {
    const int l = (reg[COLOUR] & 0x80) ? rowLine : rowLine >> 1;
    bool isGraphics = (other & 0x80) != 0;
    int x = LEFT + shift;
    for (int i = 0;i < COLUMNS;i++) {
        const uint8_t c = text[i];
        uint8_t ink,paper;
        if (c == 0xC0) isGraphics = true; else if (c == 0x40) isGraphics = false;
        _Colours(c,&ink,&paper);
        for (uint8_t shape = _Shape(c,l & 7,isGraphics),bit = 0x80;bit != 0;bit >>= 1,x++) {
            solid[x] = (shape & bit) != 0;
            pixels[x] = solid[x] ? ink : paper;
        }
    }
}

/**
 * @brief      Draw this line of the objects. Those with higher numbers are on top.
 */
static inline void _Objects(uint8_t *pixels,const bool *solid) {
    static const uint8_t pairs[OBJECTS][OBJECTS] = { { 0,0x01,0x02,0x04 },{ 0x01,0,0x08,0x10 },{ 0x02,0x08,0,0x20 },{ 0x04,0x10,0x20,0 } };
    uint8_t there[SEEN_WIDTH];
    bool isAny = false;
    for (int n = 0;n < OBJECTS;n++) {
        const uint8_t look = reg[(n < 2) ? OBJECTS_01 : OBJECTS_23];
        const bool isTall = !(look & ((n & 1) ? 0x40 : 0x80));
        const int from = line - (256 - places[n * 2]),l = isTall ? from >> 1 : from;
        if (from < 0 || l >= 8) continue;
        const uint8_t shape = reg[SHAPES + n * 8 + l],colour = ((n & 1) ? look : look >> 3) & 7;
        if (shape == 0) continue;
        if (!isAny) { memset(there,0,sizeof(there));isAny = true; }
        for (int i = 0,x = places[n * 2 + 1] - OBJECT_LEFT + LEFT;i < 8;i++,x++) {
            if (!(shape & (0x80 >> i)) || x < 0 || x >= SEEN_WIDTH) continue;
            pixels[x] = colour;
            if (solid[x]) reg[HIT_CHARACTER] &= ~(1 << n);
            for (int other = 0;other < n;other++) if (there[x] & (1 << other)) reg[HIT_OBJECT] &= ~pairs[n][other];
            there[x] |= 1 << n;
        }
    }
}

/**
 * @brief      Start a row of characters, if one starts here.
 */
static inline void _Rows(void) {
    const int tall = (reg[COLOUR] & 0x80) ? 8 : 16,from = line - (255 - reg[DOWN]);
    if (++rowLine < tall) return;
    row = NO_ROW;
    if (from < 0 || from % tall != 0 || from / tall >= ((reg[OTHER] & 0x40) ? ROWS * 2 : ROWS)) { rowLine = height;return; }
    const int n = from / tall;
    row = n % ROWS;rowLine = 0;
    usual = reg[COLOUR];other = reg[OTHER];shift = reg[LOUDNESS] >> 5;isMixed = (reg[PITCH] & 0x80) != 0;
    memcpy(text,reg + ((n < ROWS) ? 0 : LOWER) + row * COLUMNS,COLUMNS);
}

void KEEPINRAM(UVILine)(int to,bool draw,bool all) {
    line = to;height = MCHThis()->lines;
    if (line == 0) { reg[HIT_CHARACTER] = 0xFF;reg[HIT_OBJECT] = 0xFF;rowLine = height;memcpy(places,reg + POSITIONS,sizeof(places)); }
    if (line == MCHThis()->blank) {                                                 // The sticks have been measured
        const bool isAcross = (reg[COLOUR] & 0x40) != 0;
        for (int n = 0;n < PLAYERS;n++) knobs[n] = CONKnob(n,isAcross);
    }
    _Rows();
    bool solid[SEEN_WIDTH] = { false };
    memset(job.pixels,((row != NO_ROW) ? usual : reg[COLOUR]) & 7,SEEN_WIDTH);
    if (row != NO_ROW) _Characters(job.pixels,solid);
    _Objects(job.pixels,solid);
    const int seen = (line + SEEN_ABOVE) % height;
    if (!draw || seen >= SEEN_HEIGHT) return;
    job.row = seen;job.all = all;
    VIDLine(&job);
}

/**
 * @brief      The sound, a line at a time. It changes over when the pitch has been counted, and then the noise has its next bit.
 */
uint8_t KEEPINRAM(UVISound)(void) {
    const uint8_t pitch = reg[PITCH] & 0x7F,how = reg[LOUDNESS];
    if (pitch == 0) return 0;
    if (++count > pitch) {
        count = 0;isHigh = !isHigh;
        noise = noise >> 1 | (((noise ^ noise >> 4) & 1) << 8);
    }
    if (!(how & 0x18)) return 0;
    return ((!(how & 0x08) || isHigh) && (!(how & 0x10) || (noise & 1))) ? how & 7 : 0;
}
