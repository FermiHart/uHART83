/*
 * fontsheet.c -- SPIKE: render ALL 95 glyphs of font4x8 as an inspection sheet.
 * Each glyph occupies its own 8x8 tile: glyph 4px in the HIGH nibble, low
 * nibble blank. Both bitplanes get the same byte -> color index 3.
 * Grid: 16 glyphs per row, 6 rows, covering ASCII 0x20..0x7E.
 *
 * BUILD (Lima): $HOME/gbdk/bin/lcc -Wm-yc -o fontsheet.gb fontsheet.c ../src/font4x8.c
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "../src/font4x8.h"

#define NGLYPH 95
#define COLS   16

/* tile 0 = blank, tiles 1..95 = glyphs */
static uint8_t tiles[(NGLYPH + 1) * 16];
static uint8_t map[20 * 18];

void main(void) {
    static const uint16_t cgb_pal[4] = { 0x7FFF, 0x56B5, 0x294A, 0x0000 };
    uint16_t k;
    uint8_t i, row;

    DISPLAY_OFF;
    set_bkg_palette(0, 1, cgb_pal);
    SCX_REG = 0; SCY_REG = 0;

    /* tile 0 stays all-zero (blank). build glyph tiles 1..95 */
    for (k = 0; k < 16; k++) tiles[k] = 0;
    for (i = 0; i < NGLYPH; i++) {
        for (row = 0; row < 8; row++) {
            uint8_t b = font4x8[i * 8 + row]; /* pixels already in high nibble */
            tiles[(i + 1) * 16 + row * 2 + 0] = b;
            tiles[(i + 1) * 16 + row * 2 + 1] = b;
        }
    }
    set_bkg_data(0, NGLYPH + 1, tiles);

    /* whole map blank, then drop the 16x6 grid at tile (col 1,row 1) */
    for (k = 0; k < 20 * 18; k++) map[k] = 0;
    {
        uint8_t gr, gc;
        uint8_t idx = 0;
        for (gr = 0; gr < 6; gr++) {
            for (gc = 0; gc < COLS; gc++) {
                if (idx < NGLYPH) {
                    map[(gr + 1) * 20 + (gc + 1)] = (uint8_t)(idx + 1);
                    idx++;
                }
            }
        }
    }
    set_bkg_tiles(0, 0, 20, 18, map);

    SHOW_BKG;
    DISPLAY_ON;
    while (1) { wait_vbl_done(); }
}
