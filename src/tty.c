/* uHart83 · tty.c — GB-native terminal + on-screen keyboard (Wave 2).
 *
 *  Output: text goes to the GBDK tile console (a real scrolling 20x18 tile
 *  terminal). Input: tty_readline drives an on-screen keyboard — the model
 *  validated in spike 002 — so the migrated shell / uForth REPL can read a
 *  typed line with nothing but the D-pad and A.
 *
 *  Screen budget (20 cols x 18 rows):
 *    rows  0..11  console output (scrolls)
 *    row   12     prompt line   "> <typed text>"
 *    row   13     selection readout  "sel:[X]"
 *    rows  14..16 keyboard grid (current layer)
 *    row   17     column cursor marker '^'  + layer tag
 *
 *  Keyboard: D-pad moves the cursor, A types the selected glyph, B
 *  backspaces, SELECT toggles the letters/digits layer, START enters.
 *  Joypad is rising-edge detected (one press = one action).
 *
 *  TECH DEBT: the fixed bottom region works because Wave 2 output stays
 *  above row 12. The clean long-term split is the Game Boy's hardware
 *  WINDOW layer (a fixed overlay while the BG scrolls underneath) — that
 *  lets the console scroll freely with the keyboard pinned. Slated as a
 *  refinement once the console fills past row 11.
 *
 *  F E R M I ∞ H A R T <contact@fermihart.com>
 *  SPDX-License-Identifier: Unlicense
 */
#include "hart83.h"
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>

/* ── console output (GBDK-backed tile terminal) ─────────────────────────── */
void tty_init(void)  { }
void tty_clear(void) { cls(); }

void tty_putc(char c) { putchar(c); }
void tty_puts(const char *s) { while (*s) putchar(*s++); }

void tty_putu(uint16_t n)
{
    char    buf[6];
    uint8_t i = 6;
    buf[--i] = 0;
    do { buf[--i] = (char)('0' + n % 10); n /= 10; } while (n && i);
    tty_puts(&buf[i]);
}

/* ── system services ────────────────────────────────────────────────────── */
/* uZ80 read a 50 Hz frame counter from RAM (UZ_FRAMES16). The Game Boy
 * equivalent is GBDK's sys_time, bumped every V-blank (~59.7 Hz). The
 * migrated shell's date/uptime/fortune-seed use it unchanged. */
uint16_t sys_frames(void) { return sys_time; }

/* ── command history (migrated from uZ80 tty.c) ─────────────────────────── */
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

/* Two layers: letters, then digits/symbols (SELECT toggles).  The digits
 * layer is what lets the user enter Forth numbers and the literal "83". */
static const char KB[KB_LAYERS][KB_ROWS][KB_COLS + 1] = {
    { "ABCDEFGHIJ",
      "KLMNOPQRST",
      "UVWXYZ ._-" },
    { "0123456789",
      "+-*/<>=()@",
      ":;,.?!_  &" },
};

static const char BLANK20[] = "                   ";    /* 19 cols — never touch col 20 (GBDK auto-wraps) */

static void kb_grid(uint8_t layer)
{
    uint8_t r, c;
    for (r = 0; r < KB_ROWS; r++) {
        gotoxy(0, (uint8_t)(KB_TOP + r));
        for (c = 0; c < KB_COLS; c++) {
            putchar(KB[layer][r][c]);
            /* trailing space between glyphs, but NOT after the last one:
             * 10 glyphs + 9 gaps = 19 cols, leaving col 20 untouched so the
             * GBDK console never auto-wraps and shoves the layout down. */
            if (c + 1 < KB_COLS) putchar(' ');
        }
    }
}

static void kb_sel(uint8_t layer, uint8_t cx, uint8_t cy)
{
    gotoxy(0, ROW_SEL);
    tty_puts("sel:[");
    putchar(KB[layer][cy][cx]);
    tty_puts("] ");
    tty_puts(layer ? "#123" : "ABC ");
}

static void kb_mark(uint8_t cx)
{
    gotoxy(0, ROW_MARK);
    tty_puts(BLANK20);
    gotoxy((uint8_t)(cx * 2), ROW_MARK);
    putchar('^');
}

static void prompt(const char *buf, uint8_t len)
{
    uint8_t i;
    gotoxy(0, ROW_PROMPT);
    tty_puts(BLANK20);
    gotoxy(0, ROW_PROMPT);
    putchar('>'); putchar(' ');
    for (i = 0; i < len; i++) putchar(buf[i]);
}

void tty_readline(char *buf, uint8_t cap)
{
    uint8_t cx = 0, cy = 0, len = 0, layer = 0, prev = 0;

    buf[0] = 0;
    kb_grid(layer);
    kb_sel(layer, cx, cy);
    kb_mark(cx);
    prompt(buf, len);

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
            for (r = ROW_PROMPT; r < 18; r++) { gotoxy(0, r); tty_puts(BLANK20); }
            gotoxy(0, ROW_PROMPT);
            return;
        }

        wait_vbl_done();
    }
}
