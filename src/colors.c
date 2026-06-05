/* uHART83-jash · colors.c — palette selectors over the text40 engine.
 *
 * Since the migration to the 40-column text40 engine, ALL colour is owned by
 * text40 (per-tile-cell CGB palette attributes, index0 = black paper, index3 =
 * vivid ink). This file is now a thin semantic layer: it maps the shell's
 * logical colours (info, success, error...) onto text40 palette indices so
 * command code reads intent, not magic numbers.
 *
 * Palette map (matches text40.c t40_pals[]):
 *   0 red · 1 orange · 2 yellow · 3 green · 4 cyan · 5 blue · 6 magenta · 7 violet
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <gb/gb.h>
#include <stdint.h>
#include "hart83.h"
#include "text40.h"

/* text40_init() already detects CGB and loads the 8 rainbow palettes, so
 * colors_init() is now a no-op kept for boot-sequence call-site stability. */
void colors_init(void) { }

/* Logical shell colours -> text40 palette indices. */
void colors_set_prompt(void)  { text40_color(4); }  /* cyan    */
void colors_set_output(void)  { text40_color(0); }  /* red     */
void colors_set_success(void) { text40_color(3); }  /* green   */
void colors_set_error(void)   { text40_color(6); }  /* magenta */
void colors_set_info(void)    { text40_color(4); }  /* cyan    */

/* The old attribute-band painters are obsolete: text40 paints colour per cell
 * as text is written. Kept as no-ops so existing call sites still link. */
void colors_paint_rainbow(void) { }
void colors_paint_row(uint8_t row, uint8_t pal) { (void)row; (void)pal; }

uint8_t colors_is_cgb(void)          { return (_cpu == CGB_TYPE); }
uint8_t colors_current_palette(void) { return 0; }
