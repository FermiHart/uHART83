/* uHart83-jash · colors.c — CGB color palettes + DMG fallback.
 *
 * Auto-detects Game Boy Color (_cpu == CGB_TYPE). On CGB, loads 8 vivid
 * rainbow palettes; on DMG, falls back to elegant grayscale.
 *
 * The GBDK tile console renders font glyphs with color INDEX 3 as the ink
 * and INDEX 0 as the paper. So each palette is laid out:
 *     idx0 = white paper, idx1 = light tint, idx2 = mid tint, idx3 = vivid ink
 * The vivid color must live at index 3 or the text reads as near-black.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "hart83.h"

/* ── Detection & palette storage ────────────────────────────────────────── */
static uint8_t is_cgb = 0;
static uint8_t current_palette = 0;

/* 8 background palettes x 4 colors (RGB555 via RGB(r,g,b), channels 0..31).
 * UNIX TERMINAL look: paper(BLACK) -> dim -> mid -> INK(vivid bright).
 * The GBDK console renders glyphs with color INDEX 3 as ink over INDEX 0
 * paper, so index0 must be black and index3 the bright phosphor colour.   */
static const palette_color_t rainbow[8 * 4] = {
    /* 0 RED      */ RGB( 0, 0, 0), RGB(10, 0, 0), RGB(20, 4, 4), RGB(31, 6, 6),
    /* 1 ORANGE   */ RGB( 0, 0, 0), RGB(12, 6, 0), RGB(22,12, 2), RGB(31,18, 2),
    /* 2 YELLOW   */ RGB( 0, 0, 0), RGB(12,11, 0), RGB(24,22, 2), RGB(31,30, 6),
    /* 3 GREEN    */ RGB( 0, 0, 0), RGB( 0,12, 0), RGB( 4,22, 4), RGB(10,31,10),
    /* 4 CYAN     */ RGB( 0, 0, 0), RGB( 0,12,14), RGB( 2,22,26), RGB( 8,31,31),
    /* 5 BLUE     */ RGB( 0, 0, 0), RGB( 2, 4,14), RGB( 6,10,26), RGB(12,18,31),
    /* 6 MAGENTA  */ RGB( 0, 0, 0), RGB(12, 0,12), RGB(22, 4,22), RGB(31, 8,31),
    /* 7 VIOLET   */ RGB( 0, 0, 0), RGB( 8, 2,14), RGB(16, 6,24), RGB(24,12,31),
};

/* DMG grayscale fallback for each "logical" color (all map to black ink). */

void colors_init(void)
{
    is_cgb = (_cpu == CGB_TYPE);

    if (!is_cgb) {
        /* DMG: inverted terminal look — black paper, white ink.
         * BGP 0x1B maps: idx0=black, idx1=dark, idx2=light, idx3=white.
         * The console font draws ink at idx3 = white over idx0 = black. */
        BGP_REG  = 0x1B;
        OBP0_REG = 0x1B;
        OBP1_REG = 0x1B;
        return;
    }

    /* CGB: load all 8 rainbow background palettes at once. */
    set_bkg_palette(0, 8, rainbow);
    set_sprite_palette(0, 1, &rainbow[0]);      /* keyboard sprites = red   */
    set_sprite_palette(1, 1, &rainbow[3 * 4]);  /* alt sprites       = green */

    current_palette = 0;
}

/* ── Active palette selection (used by tty when painting attributes) ─────── */
void colors_set_prompt(void)  { current_palette = 0; }  /* red    */
void colors_set_output(void)  { current_palette = 0; }  /* red    */
void colors_set_success(void) { current_palette = 3; }  /* green  */
void colors_set_error(void)   { current_palette = 6; }  /* magenta*/
void colors_set_info(void)    { current_palette = 4; }  /* cyan   */

uint8_t colors_current_palette(void) { return current_palette; }
uint8_t colors_is_cgb(void)          { return is_cgb; }

/* ── Rainbow band painter ───────────────────────────────────────────────────
 * Paint the whole 20x18 background attribute map in horizontal rainbow bands,
 * cycling palettes 0..6 down the screen. Each tile's attribute byte selects
 * its CGB palette (low 3 bits). This colours ALL console text by screen row,
 * giving the bright rainbow look regardless of what the glyph says.          */
void colors_paint_rainbow(void)
{
    uint8_t row, col;
    uint8_t attr[20];

    if (!is_cgb) return;

    for (row = 0; row < 18; row++) {
        uint8_t pal = (uint8_t)(row % 7);   /* cycle palettes 0..6 down rows */
        for (col = 0; col < 20; col++) attr[col] = pal;
        set_bkg_attributes(0, row, 20, 1, attr);
    }
}

/* Paint a single row's attribute band with one palette (for live updates). */
void colors_paint_row(uint8_t row, uint8_t pal)
{
    uint8_t col;
    uint8_t attr[20];

    if (!is_cgb) return;

    for (col = 0; col < 20; col++) attr[col] = (uint8_t)(pal & 0x07);
    set_bkg_attributes(0, row, 20, 1, attr);
}
