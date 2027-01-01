// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arc_characters.c
//      Purpose :   Emerson Arcadia 2001 : the characters that are in the video chip.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The first 16 are for drawing with : two slopes, two blocks, edges, and the same slopes filled. Those are worked out. Then there are the
//      figures, the letters and four others, which are drawn here. They are 5 across and 7 down, below an empty line.
//
//      They are as the chip's are seen on a screen, as games draw mazes and walls with them (documents/development/sources.md).
//

#include "common_module.h"
#include "arc_module.h"

#define DRAWN           (0x10)                                                      // The first that is
#define A_ROW           (8)                                                         // Characters in each row of the drawing,
#define APART           (6)                                                         // that start this far apart,
#define ACROSS          (A_ROW * APART - 1)                                         // and so this long
#define HIGH            (7)

static uint8_t shapes[OWN_SHAPES][8];

static const char drawing[] =
    //  0     1     2     3     4     5     6     7
    ".###. ..#.. .###. ##### ...#. ##### ..##. #####"
    "#...# .##.. #...# ....# ..##. #.... .#... ....#"
    "#..## ..#.. ....# ...#. .#.#. ####. #.... ...#."
    "#.#.# ..#.. ..##. ..##. #..#. ....# ####. ..#.."
    "##..# ..#.. .#... ....# ##### ....# #...# .#..."
    "#...# ..#.. #.... #...# ...#. #...# #...# .#..."
    ".###. .###. ##### .###. ...#. .###. .###. .#..."
    //  8     9     A     B     C     D     E     F
    ".###. .###. ..#.. ####. .###. ####. ##### #####"
    "#...# #...# .#.#. #...# #...# #...# #.... #...."
    "#...# #...# #...# #...# #.... #...# #.... #...."
    ".###. ##### #...# ####. #.... #...# ####. ####."
    "#...# ....# ##### #...# #.... #...# #.... #...."
    "#...# ...#. #...# #...# #...# #...# #.... #...."
    ".###. .##.. #...# ####. .###. ####. ##### #...."
    //  G     H     I     J     K     L     M     N
    ".#### #...# .###. ....# #...# #.... #...# #...#"
    "#.... #...# ..#.. ....# #..#. #.... ##.## #...#"
    "#.... #...# ..#.. ....# #.#.. #.... #.#.# ##..#"
    "#.... ##### ..#.. ....# ##... #.... #.#.# #.#.#"
    "#..## #...# ..#.. ....# #.#.. #.... #...# #..##"
    "#...# #...# ..#.. #...# #..#. #.... #...# #...#"
    ".#### #...# .###. .###. #...# ##### #...# #...#"
    //  O     P     Q     R     S     T     U     V
    ".###. ####. .###. ####. .###. ##### #...# #...#"
    "#...# #...# #...# #...# #...# ..#.. #...# #...#"
    "#...# #...# #...# #...# #.... ..#.. #...# #...#"
    "#...# ####. #...# ####. .###. ..#.. #...# #...#"
    "#...# #.... #.#.# #.#.. ....# ..#.. #...# #...#"
    "#...# #.... #..#. #..#. #...# ..#.. #...# .#.#."
    ".###. #.... .##.# #...# .###. ..#.. .###. ..#.."
    //  W     X     Y     Z     .     ,     +     $
    "#...# #...# #...# ##### ..... ..... ..... ..#.."
    "#...# #...# #...# ....# ..... ..... ..#.. .####"
    "#...# .#.#. .#.#. ...#. ..... ..... ..#.. #.#.."
    "#.#.# ..#.. ..#.. ..#.. ..... ..... ##### .###."
    "#.#.# .#.#. ..#.. .#... ..... ..#.. ..#.. ..#.#"
    "##.## #...# ..#.. #.... ..... ..#.. ..#.. ####."
    "#...# #...# ..#.. ##### ..#.. .#... ..... ..#..";

uint8_t KEEPINRAM(CHAShape)(int c,int l) { return shapes[c][l]; }

void CHAInitialise(void) {
    for (int l = 0;l < 8;l++) {
        const uint8_t up = 1 << l,down = 0x80 >> l,top = (l < 2) ? 0xFF : 0,bottom = (l >= 6) ? 0xFF : 0,left = 0xC0,right = 0x03;
        const uint8_t rising = 0xFF >> (7 - l),falling = 0xFF << (7 - l);           // Filled, below the line
        const uint8_t these[DRAWN] = { 0,up,down,0xFF,top,right,bottom,left,top | right,top | left,bottom | left,bottom | right,
                                       rising,falling,0xFF << l,0xFF >> l };
        for (int c = 0;c < DRAWN;c++) shapes[c][l] = these[c];
    }
    for (int c = DRAWN;c < OWN_SHAPES;c++) {
        const int n = c - DRAWN;
        for (int l = 0;l < HIGH;l++) {
            const char *from = drawing + (n / A_ROW * HIGH + l) * ACROSS + n % A_ROW * APART;
            uint8_t shape = 0;
            for (int x = 0;x < APART - 1;x++) if (from[x] == '#') shape |= 0x20 >> x;
            shapes[c][l + 1] = shape;
        }
    }
}
