/* uHART83-jash · tty.c — GB-native terminal + on-screen keyboard.
 *
 *  Output: text now flows through the text40 engine — a 40-column half-width
 *  terminal (two 4px glyphs per 8x8 tile) replacing the stock 20-column GBDK
 *  console. Double the width means real shell output and a roomier on-screen
 *  keyboard. Input: tty_readline drives the on-screen keyboard (D-pad moves a
 *  cursor, A types) so the shell can read a typed line with the 8 GB buttons.
 *
 *  Screen budget (40 cols x 18 rows):
 *    rows  0..11  console output (scrolls)
 *    row   12     prompt line   "> <typed text>"
 *    row   13     selection readout  "sel:[X]"
 *    rows  14..16 keyboard grid (current layer)
 *    row   17     column cursor marker '^' + layer tag
 *
 *  Keyboard: D-pad moves the cursor, A types the selected glyph, B
 *  backspaces, SELECT toggles the letters/digits layer, START enters.
 *  Joypad is rising-edge detected (one press = one action).
 *
 *  The keyboard grid is laid out in the LEFT half of the 40-col screen with
 *  one blank half-column between glyphs (10 glyphs + 9 gaps = 19 half-cols),
 *  leaving the right half free for future status. text40 owns all VRAM, so
 *  there is no GBDK-console / text40 split to manage.
 *
 *  F E R M I ∞ H A R T <contact@fermihart.com>
 *  SPDX-License-Identifier: Unlicense
 */
#include "hart83.h"
#include "text40.h"
#include <gb/gb.h>

/* ── console output (text40-backed 40-col terminal) ─────────────────────── */
void tty_init(void)  { text40_init(); }
void tty_clear(void) { text40_clear(); }

void tty_putc(char c) { text40_putc(c); text40_refresh(); }
void tty_puts(const char *s) { text40_puts(s); text40_refresh(); }

void tty_putu(uint16_t n)
{
    char    buf[6];
    uint8_t i = 6;
    buf[--i] = 0;
    do { buf[--i] = (char)('0' + n % 10); n /= 10; } while (n && i);
    tty_puts(&buf[i]);
}

/* ── system services ────────────────────────────────────────────────────── */
/* uZ80 read a 50 Hz frame counter from RAM. The Game Boy equivalent is GBDK's
 * sys_time, bumped every V-blank (~59.7 Hz). date/uptime/fortune-seed use it. */
uint16_t sys_frames(void) { return sys_time; }

/* ── command history ────────────────────────────────────────────────────── */
#define HIST_LINE 20
static char    hist[HIST_DEPTH][HIST_LINE];
static uint8_t hist_n;
static uint8_t hist_head;

static void hist_push(const char *line)
{
    uint8_t i;
    if (!line[0]) return;
    for (i = 0; i < HIST_LINE - 1 && line[i]; i++) hist[hist_head][i] = line[i];
    hist[hist_head][i] = 0;
    hist_head = (uint8_t)((hist_head + 1) % HIST_DEPTH);
    if (hist_n < HIST_DEPTH) hist_n++;
}

uint8_t tty_hist_count(void) { return hist_n; }
const char *tty_hist_get(uint8_t back)
{
    if (back == 0 || back > hist_n) return "";
    return hist[(uint8_t)((hist_head + HIST_DEPTH - back) % HIST_DEPTH)];
}

/* ── on-screen keyboard ─────────────────────────────────────────────────── */
#define KB_ROWS   3
#define KB_COLS   10
#define KB_LAYERS 2
#define KB_TOP    14        /* grid occupies rows 14,15,16 */
#define ROW_PROMPT 12
#define ROW_SEL    13
#define ROW_MARK   17

/* Palette indices for the keyboard rows (rainbow look on CGB). */
#define PAL_PROMPT 4        /* cyan  */
#define PAL_SEL    6        /* magenta */
#define PAL_GRID0  0        /* red    */
#define PAL_GRID1  1        /* orange */
#define PAL_GRID2  2        /* yellow */
#define PAL_MARK   3        /* green  */

/* Two layers: letters, then digits/symbols (SELECT toggles). */
static const char KB[KB_LAYERS][KB_ROWS][KB_COLS + 1] = {
    { "ABCDEFGHIJ",
      "KLMNOPQRST",
      "UVWXYZ ._-" },
    { "0123456789",
      "+-*/<>=()@",
      ":;,.?!_  &" },
};

/* 40-col blank line (39 chars, leave last untouched as margin). */
static const char BLANK40[] = "                                       ";

static void kb_grid(uint8_t layer)
{
    uint8_t r, c;
    for (r = 0; r < KB_ROWS; r++) {
        /* row palette cycles red/orange/yellow per grid row */
        text40_color((uint8_t)(PAL_GRID0 + r));
        text40_gotoxy(0, (uint8_t)(KB_TOP + r));
        for (c = 0; c < KB_COLS; c++) {
            text40_putc(KB[layer][r][c]);
            /* one blank half-column between glyphs: 10 glyphs + 9 gaps = 19 */
            if (c + 1 < KB_COLS) text40_putc(' ');
        }
    }
}

static void kb_sel(uint8_t layer, uint8_t cx, uint8_t cy)
{
    text40_color(PAL_SEL);
    text40_gotoxy(0, ROW_SEL);
    text40_puts("sel:[");
    text40_putc(KB[layer][cy][cx]);
    text40_puts("] ");
    text40_puts(layer ? "#123" : "ABC ");
}

static void kb_mark(uint8_t cx)
{
    text40_color(PAL_MARK);
    text40_gotoxy(0, ROW_MARK);
    text40_puts(BLANK40);
    text40_gotoxy((uint8_t)(cx * 2), ROW_MARK);
    text40_putc('^');
}

static void prompt(const char *buf, uint8_t len)
{
    uint8_t i;
    text40_color(PAL_PROMPT);
    text40_gotoxy(0, ROW_PROMPT);
    text40_puts(BLANK40);
    text40_gotoxy(0, ROW_PROMPT);
    text40_putc('>'); text40_putc(' ');
    for (i = 0; i < len; i++) text40_putc(buf[i]);
}

void tty_readline(char *buf, uint8_t cap)
{
    uint8_t cx = 0, cy = 0, len = 0, layer = 0, prev = 0;

    buf[0] = 0;
    kb_grid(layer);
    kb_sel(layer, cx, cy);
    kb_mark(cx);
    prompt(buf, len);
    text40_refresh();

    for (;;) {
        uint8_t j = joypad();
        uint8_t p = (uint8_t)(j & ~prev);   /* rising edge */
        prev = j;

        if (p & J_RIGHT) { if (cx + 1 < KB_COLS) { cx++; kb_sel(layer, cx, cy); kb_mark(cx); } }
        if (p & J_LEFT)  { if (cx)               { cx--; kb_sel(layer, cx, cy); kb_mark(cx); } }
        if (p & J_DOWN)  { if (cy + 1 < KB_ROWS) { cy++; kb_sel(layer, cx, cy); } }
        if (p & J_UP)    { if (cy)               { cy--; kb_sel(layer, cx, cy); } }

        if (p & J_SELECT) { layer = (uint8_t)(layer ^ 1); kb_grid(layer); kb_sel(layer, cx, cy); }

        if (p & J_A) {
            char ch = KB[layer][cy][cx];
            if (len < cap - 1) { buf[len++] = ch; buf[len] = 0; prompt(buf, len); }
        }
        if (p & J_B) {
            if (len) { len--; buf[len] = 0; prompt(buf, len); }
        }
        if (p & J_START) {
            uint8_t r;
            buf[len] = 0;
            hist_push(buf);            /* record into command history */
            /* clear the keyboard region so console output flows cleanly */
            for (r = ROW_PROMPT; r < 18; r++) { text40_gotoxy(0, r); text40_puts(BLANK40); }
            text40_gotoxy(0, ROW_PROMPT);
            text40_refresh();
            return;
        }

        if (p) text40_refresh();       /* push any visual change to VRAM */
        wait_vbl_done();
    }
}
