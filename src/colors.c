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
 * Layout per palette: paper(white) -> light -> mid -> INK(vivid).  */
static const palette_color_t rainbow[8 * 4] = {
    /* 0 RED      */ RGB(31,31,31), RGB(31,20,20), RGB(31,10,10), RGB(31, 0, 0),
    /* 1 ORANGE   */ RGB(31,31,31), RGB(31,24,12), RGB(31,18, 4), RGB(31,14, 0),
    /* 2 YELLOW   */ RGB(31,31,31), RGB(31,31,14), RGB(28,28, 4), RGB(26,24, 0),
    /* 3 GREEN    */ RGB(31,31,31), RGB(16,31,16), RGB( 6,26, 6), RGB( 0,22, 0),
    /* 4 CYAN     */ RGB(31,31,31), RGB(14,31,31), RGB( 2,24,28), RGB( 0,18,24),
    /* 5 BLUE     */ RGB(31,31,31), RGB(14,16,31), RGB( 4, 8,28), RGB( 2, 4,31),
    /* 6 MAGENTA  */ RGB(31,31,31), RGB(31,14,31), RGB(28, 4,26), RGB(28, 0,24),
    /* 7 VIOLET   */ RGB(31,31,31), RGB(22,14,31), RGB(16, 4,28), RGB(12, 0,28),
};

/* DMG grayscale fallback for each "logical" color (all map to black ink). */

void colors_init(void)
{
    is_cgb = (_cpu == CGB_TYPE);

    if (!is_cgb) {
        /* DMG: classic crisp grayscale (white paper, black ink). */
        BGP_REG  = 0xE4;
        OBP0_REG = 0xE4;
        OBP1_REG = 0xE4;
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
