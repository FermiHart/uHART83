/* uHART83-jash · text40.c — 40-column half-width text engine.
 *
 * Implements the contract in text40.h: a 40x18 logical character grid rendered
 * onto the 20x18 8x8 background tile map by packing TWO 4px-wide glyphs (from
 * font4x8) into each tile — left glyph in the HIGH nibble, right in the LOW
 * nibble, the same byte written to both bitplanes so set pixels map to colour
 * index 3 (the vivid ink) over index 0 (black paper).
 *
 * SHADOW STATE (RAM)
 *   grid[18][40]     one ASCII byte per logical half-column.
 *   cellpal[18][20]  one CGB palette (0..7) per TILE cell (two glyphs share it,
 *                    matching the rainbow-by-row look).
 *
 * TILE BUDGET — THE HARD CONSTRAINT (handled honestly, never corrupts)
 *   The GB background addresses 256 distinct tiles. Each unique (left,right)
 *   glyph PAIR costs one tile. text40_refresh runs a fresh DEDUP pass over the
 *   360 visible cells:
 *       - tile 0 is permanently reserved for the (space,space) blank pair;
 *       - each newly-seen distinct pair is composed and assigned the next free
 *         index 1..255 and uploaded with set_bkg_data;
 *       - identical pairs reuse their already-assigned tile.
 *   WORST CASE: a frame containing more than 255 DISTINCT non-blank pairs
 *   (360 cells could in theory demand up to 360 distinct pairs). When the 255
 *   slots are exhausted, any further *new* pair DEGRADES GRACEFULLY to the
 *   blank tile 0 (rendered as black space) instead of overwriting an in-use
 *   tile — the screen stays readable and is never silently corrupted. Real
 *   shell text (lots of spaces, repeated words, repeated punctuation) collapses
 *   to far fewer than 255 distinct pairs, so degradation is not expected in
 *   practice; this is the safety floor, not the common path.
 *
 * COLOR
 *   CGB: per-cell palette written via set_bkg_attributes (low 3 bits). Eight
 *   fixed palettes are defined here (index0 = BLACK paper, index3 = vivid ink),
 *   mirroring the terminal scheme of src/colors.c — self-contained, no link
 *   dependency on colors.c.
 *   DMG: text40_color() and attribute writes are no-ops; BGP is set to 0x1B so
 *   index3 = white ink over index0 = black paper (inverted terminal look).
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "text40.h"
#include "font4x8.h"

/* ── Geometry ───────────────────────────────────────────────────────────── */
#define T40_TCOLS 20          /* tile cells across (each = 2 half-columns)   */
#define T40_TROWS 18          /* tile rows down                              */
#define MAX_TILES 256         /* GB background addressable tiles             */
#define BLANK_TILE 0          /* reserved: (space,space) pair                */

/* ── Shadow state ───────────────────────────────────────────────────────── */
static uint8_t grid[T40_ROWS][T40_COLS];     /* 18 x 40 chars               */
static uint8_t cellpal[T40_ROWS][T40_TCOLS]; /* 18 x 20 palette per tile    */
static uint8_t cur_col;                        /* 0..39                      */
static uint8_t cur_row;                        /* 0..17                      */
static uint8_t cur_pal;                        /* active palette 0..7        */
static uint8_t is_cgb;                         /* runtime CGB detection      */
static uint8_t scroll_top = 0;                 /* scroll region first row     */
static uint8_t scroll_bot = T40_ROWS - 1;      /* scroll region last row      */

/* ── Pair cache (PERSISTENT across refreshes; rebuilt only on overflow) ──── */
static uint16_t pairkey[MAX_TILES];            /* (left<<8)|right per tile   */
static uint16_t npairs;                         /* next free tile index       */
static uint8_t  dirty[T40_ROWS];                /* per-row "needs repaint"    */

/* 8 CGB background palettes, index0 = BLACK paper, index3 = vivid ink.
 * Mirrors the UNIX-terminal rainbow of src/colors.c (channels 0..31).        */
static const palette_color_t t40_pals[8 * 4] = {
    /* 0 RED     */ RGB( 0, 0, 0), RGB(10, 0, 0), RGB(20, 4, 4), RGB(31, 6, 6),
    /* 1 ORANGE  */ RGB( 0, 0, 0), RGB(12, 6, 0), RGB(22,12, 2), RGB(31,18, 2),
    /* 2 YELLOW  */ RGB( 0, 0, 0), RGB(12,11, 0), RGB(24,22, 2), RGB(31,30, 6),
    /* 3 GREEN   */ RGB( 0, 0, 0), RGB( 0,12, 0), RGB( 4,22, 4), RGB(10,31,10),
    /* 4 CYAN    */ RGB( 0, 0, 0), RGB( 0,12,14), RGB( 2,22,26), RGB( 8,31,31),
    /* 5 BLUE    */ RGB( 0, 0, 0), RGB( 2, 4,14), RGB( 6,10,26), RGB(12,18,31),
    /* 6 MAGENTA */ RGB( 0, 0, 0), RGB(12, 0,12), RGB(22, 4,22), RGB(31, 8,31),
    /* 7 VIOLET  */ RGB( 0, 0, 0), RGB( 8, 2,14), RGB(16, 6,24), RGB(24,12,31),
};

/* ── Glyph helpers ──────────────────────────────────────────────────────── */

/* 4px row pattern (low nibble) for ASCII char c at row r; space if out range. */
static uint8_t glyph_nibble(uint8_t c, uint8_t r)
{
    if (c < FONT4X8_FIRST || c > FONT4X8_LAST) return 0x00;
    /* font4x8 stores pixels in the HIGH nibble; bring them down to low 4. */
    return (uint8_t)((font4x8[(uint16_t)(c - FONT4X8_FIRST) * 8 + r] >> 4) & 0x0F);
}

/* Compose two 4px glyphs into one 8x8 2bpp tile (16 bytes).
 * left -> high nibble, right -> low nibble; same byte to both planes -> idx 3. */
static void compose_tile(uint8_t left, uint8_t right, uint8_t *out)
{
    uint8_t r;
    for (r = 0; r < 8; r++) {
        uint8_t hi = glyph_nibble(left, r);
        uint8_t lo = glyph_nibble(right, r);
        uint8_t b  = (uint8_t)((hi << 4) | lo);
        out[r * 2 + 0] = b;   /* bitplane 0 */
        out[r * 2 + 1] = b;   /* bitplane 1 -> colour index 3 */
    }
}

/* ── Scrolling ──────────────────────────────────────────────────────────── */

static void scroll_up(void)
{
    uint8_t r, c;
    /* roll char + palette grids up one row WITHIN the scroll region only */
    for (r = scroll_top; r < scroll_bot; r++) {
        memmove(&grid[r][0], &grid[r + 1][0], T40_COLS);
        memmove(&cellpal[r][0], &cellpal[r + 1][0], T40_TCOLS);
        dirty[r] = 1;                 /* contents moved -> repaint */
    }
    /* clear the freed bottom row of the region */
    for (c = 0; c < T40_COLS; c++)  grid[scroll_bot][c] = ' ';
    for (c = 0; c < T40_TCOLS; c++) cellpal[scroll_bot][c] = cur_pal;
    dirty[scroll_bot] = 1;
}

static void newline(void)
{
    cur_col = 0;
    if (cur_row + 1 > scroll_bot) {
        scroll_up();
        cur_row = scroll_bot;
        text40_refresh();         /* keep VRAM in step after a scroll */
    } else {
        cur_row++;
    }
}

/* ── Public API ─────────────────────────────────────────────────────────── */

void text40_init(void)
{
    uint8_t blank[16];

    is_cgb  = (_cpu == CGB_TYPE);
    cur_col = 0;
    cur_row = 0;
    cur_pal = 0;
    npairs  = 1;                   /* cache starts with only the blank pair */
    scroll_top = 0;
    scroll_bot = T40_ROWS - 1;

    DISPLAY_OFF;

    if (is_cgb) {
        set_bkg_palette(0, 8, t40_pals);
    } else {
        BGP_REG = 0x1B;           /* idx0=black .. idx3=white */
    }

    /* tile 0 = blank (space,space) */
    compose_tile(' ', ' ', blank);
    set_bkg_data(BLANK_TILE, 1, blank);

    text40_clear();               /* fills grid w/ spaces + repaints */

    SHOW_BKG;
    DISPLAY_ON;
}

void text40_clear(void)
{
    uint8_t r, c;
    for (r = 0; r < T40_ROWS; r++) {
        for (c = 0; c < T40_COLS; c++)  grid[r][c] = ' ';
        for (c = 0; c < T40_TCOLS; c++) cellpal[r][c] = cur_pal;
        dirty[r] = 1;                 /* all rows need repaint */
    }
    /* reset the persistent pair cache: only the blank pair remains */
    pairkey[BLANK_TILE] = ((uint16_t)' ' << 8) | (uint16_t)' ';
    npairs = 1;
    cur_col = 0;
    cur_row = 0;
    text40_refresh();
}

void text40_gotoxy(uint8_t col, uint8_t row)
{
    if (col >= T40_COLS) col = T40_COLS - 1;
    if (row >= T40_ROWS) row = T40_ROWS - 1;
    cur_col = col;
    cur_row = row;
}

void text40_putc(char c)
{
    if (c == '\n') {
        newline();
        return;
    }
    grid[cur_row][cur_col] = (uint8_t)c;
    cellpal[cur_row][cur_col >> 1] = cur_pal;   /* tile cell = col / 2 */
    dirty[cur_row] = 1;                          /* mark row for repaint */

    if (++cur_col >= T40_COLS) {                 /* wrap at column 40 */
        newline();
    }
}

void text40_puts(const char *s)
{
    while (*s) text40_putc(*s++);
}

void text40_color(uint8_t palette)
{
    cur_pal = (uint8_t)(palette & 0x07);
}

/* Find or allocate a tile for the (left,right) pair in the PERSISTENT cache.
 * Returns a tile index 0..255. When the cache is full:
 *   - if 'allow_overflow' is set, returns 0xFFFF so the caller can trigger ONE
 *     full rebuild (reclaims pairs no longer on screen);
 *   - otherwise (already inside a rebuild) degrades to the blank tile so VRAM
 *     is never corrupted. */
static uint16_t pair_tile(uint8_t left, uint8_t right, uint8_t allow_overflow)
{
    uint8_t  tilebuf[16];
    uint16_t key = ((uint16_t)left << 8) | (uint16_t)right;
    uint16_t idx;

    for (idx = 0; idx < npairs; idx++) {
        if (pairkey[idx] == key) return idx;
    }
    if (npairs >= MAX_TILES) {
        return allow_overflow ? 0xFFFF : BLANK_TILE;
    }

    compose_tile(left, right, tilebuf);
    set_bkg_data((uint8_t)npairs, 1, tilebuf);
    pairkey[npairs] = key;
    return npairs++;
}

/* Paint one tile row from the shadow grid into VRAM (tiles + CGB attrs).
 * 'allow_overflow' forwards to pair_tile; returns 0 on overflow signal. */
static uint8_t render_row(uint8_t r, uint8_t allow_overflow)
{
    uint8_t  map[T40_TCOLS];
    uint8_t  attr[T40_TCOLS];
    uint8_t  c;

    for (c = 0; c < T40_TCOLS; c++) {
        uint16_t t = pair_tile(grid[r][c * 2 + 0], grid[r][c * 2 + 1], allow_overflow);
        if (t == 0xFFFF) return 0;                /* overflow signalled */
        map[c]  = (uint8_t)t;
        attr[c] = cellpal[r][c];
    }
    set_bkg_tiles(0, r, T40_TCOLS, 1, map);
    if (is_cgb) set_bkg_attributes(0, r, T40_TCOLS, 1, attr);
    return 1;
}

/* Incremental repaint: only rows flagged dirty are re-rendered, reusing the
 * persistent pair cache. This makes the common case (a few changed rows) cheap
 * — a handful of tile uploads instead of recomposing all 360 cells every call,
 * which is what previously stalled the firmware's per-frame input polling.
 *
 * TILE BUDGET: the cache persists across calls and grows as new glyph pairs
 * appear. If it ever fills (>255 distinct live pairs — only with a full screen
 * of highly varied text), render_row signals overflow and we do ONE full
 * rebuild: reset the cache and repaint all 18 rows, reclaiming pairs no longer
 * on screen. During the rebuild, any residual overflow degrades to the blank
 * tile (allow_overflow=0) so VRAM is never corrupted. Honest worst case. */
void text40_refresh(void)
{
    uint8_t r;

    for (r = 0; r < T40_ROWS; r++) {
        if (!dirty[r]) continue;
        if (!render_row(r, 1)) {
            uint8_t rr;
            pairkey[BLANK_TILE] = ((uint16_t)' ' << 8) | (uint16_t)' ';
            npairs = 1;
            for (rr = 0; rr < T40_ROWS; rr++) {
                render_row(rr, 0);    /* no overflow signal: degrade to blank */
                dirty[rr] = 0;
            }
            return;
        }
        dirty[r] = 0;
    }
}

uint8_t text40_col(void) { return cur_col; }
uint8_t text40_row(void) { return cur_row; }

/* Limit vertical scrolling to rows [top..bottom] (inclusive). Output above
 * 'top' and below 'bottom' stays put — used to pin the on-screen keyboard at
 * the bottom while command output scrolls in the upper window. */
void text40_set_scroll_region(uint8_t top, uint8_t bottom)
{
    if (top > T40_ROWS - 1)    top = T40_ROWS - 1;
    if (bottom > T40_ROWS - 1) bottom = T40_ROWS - 1;
    if (top > bottom)          top = bottom;
    scroll_top = top;
    scroll_bot = bottom;
}
