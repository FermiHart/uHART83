/*
 * font_demo.c  --  SPIKE: 40-column half-width text on Game Boy (GBDK-2020)
 * =========================================================================
 *
 * GOAL
 *   Prove we can render 40 columns of text on a 160px-wide GB screen by
 *   packing TWO 4px-wide glyphs into a single 8x8 background tile.
 *   The stock GBDK text console is locked to 8x8 tiles = 20 columns.
 *   Half-width (4px) glyphs double that to 40 columns.
 *
 * HOW IT WORKS
 *   - Screen is 160x144 = 20x18 tiles of 8x8, i.e. 40x18 "half-columns" of 4px.
 *   - A GB tile is 2bpp: 16 bytes = 2 bytes (2 bitplanes) per row x 8 rows.
 *   - Each 4x8 glyph is stored as 8 nibbles (one nibble per row, 4 px wide).
 *   - To draw two glyphs side by side in one tile:
 *         left  glyph -> HIGH nibble of each row byte
 *         right glyph -> LOW  nibble of each row byte
 *     For monochrome text we write the SAME byte to both bitplanes (plane0
 *     and plane1) so the pixel maps to color index 3 (darkest). Could also
 *     write to a single plane for a lighter shade.
 *   - We pre-compose every needed (left,right) PAIR into its own tile and
 *     upload with set_bkg_data, then place them with set_bkg_tiles.
 *
 * WHAT WORKED
 *   - Composing pairs at runtime from a 4px glyph table is cheap and flexible.
 *   - 25 visible 4px glyphs fit on one line, > the 20-column stock console.
 *
 * PITFALLS / NOTES
 *   - CGB PALETTE (the big gotcha): under PyBoy(cgb=True) the default CGB
 *     background palette is ALL BLACK, so the first screenshot was a solid
 *     black screen. Fix: call set_bkg_palette(0,1,pal) with an explicit
 *     white->black BGR555 ramp before DISPLAY_ON. (On plain DMG the default
 *     BGP already maps index3=black, so this only bites in CGB mode.)
 *   - TILE BUDGET: the GB background can address 256 distinct tiles at once.
 *     Each unique (left,right) pair burns one tile. A full 40-col line of
 *     arbitrary text = 20 pair-tiles. Two lines = up to 40 tiles. Real text
 *     with many distinct adjacent-glyph combinations can blow the 256-tile
 *     budget fast -> a real driver must cache/recycle pair-tiles per frame.
 *   - NIBBLE ALIGNMENT: left glyph MUST go in bits 7..4, right in bits 3..0.
 *     Getting this backwards mirrors the columns. Verified visually.
 *   - No flicker observed: we compose into a RAM buffer then upload once,
 *     and we turn the display on after VRAM is ready.
 *   - 4px glyphs are tight; a 3px-wide design with 1px gap reads better, but
 *     4px full-cell still legible for caps. This demo uses 4px cells.
 *
 * BUILD (inside Lima):
 *   $HOME/gbdk/bin/lcc -Wa-l -Wl-m -Wm-yc -o font_demo.gb font_demo.c
 *   (-Wm-yc marks the ROM as CGB-compatible.)
 */

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

/* ---- 4x8 glyph table -------------------------------------------------
 * Each glyph = 8 rows, each row is a 4-bit pattern in the LOW nibble.
 * Bit3 = leftmost pixel of the 4px cell ... Bit0 = rightmost pixel.
 * We define enough glyphs to spell test strings.
 */

/* index helpers for our mini charset */
enum {
    G_SPACE, G_H, G_E, G_L, G_O, G_4, G_0, G_C, G_U, G_M, G_N, G_S,
    G_a, G_b, G_c, G_d, G_e, G_f, G_g, G_h,
    G_COUNT
};

/* 8 rows per glyph, low nibble = 4px pattern (bit3=left .. bit0=right) */
static const uint8_t glyphs[G_COUNT][8] = {
    /* SPACE */ {0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0},
    /* H */     {0x9,0x9,0x9,0xF,0x9,0x9,0x9,0x0},
    /* E */     {0xF,0x8,0x8,0xE,0x8,0x8,0xF,0x0},
    /* L */     {0x8,0x8,0x8,0x8,0x8,0x8,0xF,0x0},
    /* O */     {0x6,0x9,0x9,0x9,0x9,0x9,0x6,0x0},
    /* 4 */     {0x2,0x6,0xA,0xA,0xF,0x2,0x2,0x0},
    /* 0 */     {0x6,0x9,0xB,0xD,0x9,0x9,0x6,0x0},
    /* C */     {0x7,0x8,0x8,0x8,0x8,0x8,0x7,0x0},
    /* U */     {0x9,0x9,0x9,0x9,0x9,0x9,0x6,0x0},
    /* M */     {0x9,0xF,0xF,0x9,0x9,0x9,0x9,0x0},
    /* N */     {0x9,0xD,0xD,0xB,0xB,0x9,0x9,0x0},
    /* S */     {0x7,0x8,0x8,0x6,0x1,0x1,0xE,0x0},
    /* a */     {0x0,0x0,0x6,0x1,0x7,0x9,0x7,0x0},
    /* b */     {0x8,0x8,0xE,0x9,0x9,0x9,0xE,0x0},
    /* c */     {0x0,0x0,0x7,0x8,0x8,0x8,0x7,0x0},
    /* d */     {0x1,0x1,0x7,0x9,0x9,0x9,0x7,0x0},
    /* e */     {0x0,0x0,0x6,0x9,0xF,0x8,0x7,0x0},
    /* f */     {0x3,0x4,0xE,0x4,0x4,0x4,0x4,0x0},
    /* g */     {0x0,0x0,0x7,0x9,0x7,0x1,0x6,0x0},
    /* h */     {0x8,0x8,0xE,0x9,0x9,0x9,0x9,0x0},
};

/* Compose two 4px glyphs into one 8x8 2bpp tile (16 bytes).
 * left  -> high nibble, right -> low nibble.
 * Both bitplanes get the same byte -> color index 3 (darkest) for set pixels.
 */
static void compose_tile(uint8_t left, uint8_t right, uint8_t *out) {
    uint8_t row;
    for (row = 0; row < 8; row++) {
        uint8_t lo = glyphs[left][row]  & 0x0F;
        uint8_t hi = glyphs[right][row] & 0x0F;
        uint8_t b  = (uint8_t)((lo << 4) | hi);
        out[row * 2 + 0] = b;   /* bitplane 0 */
        out[row * 2 + 1] = b;   /* bitplane 1 -> index 3 */
    }
}

/* Build a row of pair-tiles from an array of glyph indices (must be even len).
 * Writes 'pairs' tiles starting at VRAM tile 'first_tile', and fills 'map'
 * with the tile indices for set_bkg_tiles.
 */
static uint8_t tilebuf[64 * 16];   /* up to 64 pair-tiles in RAM staging */

static void build_line(const uint8_t *glyph_indices, uint8_t glyph_count,
                       uint8_t first_tile, uint8_t *map_out) {
    uint8_t i;
    uint8_t pairs = (uint8_t)(glyph_count / 2);
    for (i = 0; i < pairs; i++) {
        uint8_t left  = glyph_indices[i * 2 + 0];
        uint8_t right = glyph_indices[i * 2 + 1];
        compose_tile(left, right, &tilebuf[i * 16]);
        map_out[i] = (uint8_t)(first_tile + i);
    }
    set_bkg_data(first_tile, pairs, tilebuf);
}

/* "HELLO 40 COLUMNS abcdefgh" padded -> 40 glyph cells (20 pair-tiles) */
static const uint8_t line1[40] = {
    G_H,G_E,G_L,G_L,G_O,G_SPACE,G_4,G_0,G_SPACE,G_C,G_O,G_L,G_U,G_M,G_N,G_S,
    G_SPACE,G_a,G_b,G_c,G_d,G_e,G_f,G_g,G_h,
    G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,
    G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE
};

/* second line: repeat to prove >20 cols of text fits */
static const uint8_t line2[40] = {
    G_4,G_0,G_SPACE,G_C,G_O,G_L,G_S,G_SPACE,G_H,G_E,G_L,G_L,G_O,G_SPACE,G_O,G_C,
    G_a,G_b,G_c,G_d,G_e,G_f,G_g,G_h,G_a,G_b,G_c,G_d,G_e,G_f,G_g,G_h,
    G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE,G_SPACE
};

void main(void) {
    uint8_t map1[20];
    uint8_t map2[20];

    /* CGB BG palette 0: white, light, dark, black */
    static const uint16_t cgb_pal[4] = { 0x7FFF, 0x56B5, 0x294A, 0x0000 };

    DISPLAY_OFF;

    /* CGB: default BG palette is all-black, so set palette 0 explicitly:
     * index0=white .. index3=black (BGR555). Needed for cgb=True. */
    set_bkg_palette(0, 1, cgb_pal);

    /* Build two lines of 40 half-columns = 20 pair-tiles each.
     * Line 1 tiles: VRAM 1..20.  Line 2 tiles: VRAM 21..40. */
    build_line(line1, 40, 1, map1);
    build_line(line2, 40, 21, map2);

    /* Place at top of the background map: 20 tiles wide, row 2 and row 4 */
    set_bkg_tiles(0, 2, 20, 1, map1);
    set_bkg_tiles(0, 4, 20, 1, map2);

    SHOW_BKG;
    DISPLAY_ON;

    while (1) {
        wait_vbl_done();
    }
}
