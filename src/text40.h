/* uHART83-jash · text40.h — 40-column half-width text engine (contract).
 *
 * Replaces the GBDK 8x8 console (20 col) with a 4px half-width engine: two
 * 4x8 glyphs (from font4x8) packed per 8x8 background tile -> 40 columns.
 *
 * SCREEN MODEL
 *   Logical grid: 40 columns (0..39) x 18 rows (0..17).
 *   Each background tile cell (20 wide x 18 tall) holds TWO adjacent glyphs:
 *     even column -> HIGH nibble, odd column -> LOW nibble of the tile.
 *
 * VRAM TILE BUDGET (the hard constraint)
 *   The GB background addresses 256 distinct tiles. A unique (left,right)
 *   glyph PAIR costs one tile. The engine keeps a pair cache and composes
 *   tiles on demand; the implementation MUST handle the budget honestly
 *   (dedup identical pairs on a render pass; degrade to blank if exhausted)
 *   and document the bound — never silently corrupt the screen.
 *
 * COLOR (CGB)
 *   Color is per TILE cell via the BG attribute map (palette 0..7, low 3
 *   bits). Because a tile holds two glyphs, both share the cell's palette.
 *   That matches the rainbow-by-row look. On DMG these calls are no-ops.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#ifndef TEXT40_H
#define TEXT40_H
#include <stdint.h>

#define T40_COLS 40
#define T40_ROWS 18

/* Initialize the engine: load font, clear shadow grid, reset cursor, set up
 * VRAM (blank tile 0). Call once at boot before any text output. */
void text40_init(void);

/* Clear the whole screen (shadow grid -> spaces) and repaint. */
void text40_clear(void);

/* Move the cursor. col 0..39, row 0..17 (clamped). */
void text40_gotoxy(uint8_t col, uint8_t row);

/* Write one character at the cursor and advance.
 *   '\n'  -> newline (scrolls when past the last row)
 *   other -> drawn via font4x8, cursor++ (wraps at column 40) */
void text40_putc(char c);

/* Write a NUL-terminated string (honors '\n'). */
void text40_puts(const char *s);

/* Set the active CGB palette (0..7) for SUBSEQUENT characters' tile cells.
 * No-op on DMG. */
void text40_color(uint8_t palette);

/* Flush any pending composed tiles / attributes to VRAM. putc/puts may defer
 * VRAM writes for speed; call this (or it is called internally on newline) to
 * guarantee the screen reflects the shadow grid. Safe to call every frame. */
void text40_refresh(void);

/* Cursor accessors (for the on-screen keyboard / prompt redraw). */
uint8_t text40_col(void);
uint8_t text40_row(void);

/* Limit vertical scrolling to rows [top..bottom] inclusive. Rows outside the
 * region never scroll — used to pin the on-screen keyboard at the bottom while
 * command output scrolls in the upper window. Default region is the full
 * screen (0..17). */
void text40_set_scroll_region(uint8_t top, uint8_t bottom);

#endif /* TEXT40_H */
