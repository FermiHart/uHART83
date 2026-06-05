/* spike/text40_test.c — proof harness for the 40-column text engine.
 *
 * Exercises text40: multi-colour lines, full 40-char-wide rows, and >18 lines
 * of output to FORCE a scroll. Two checkpoints are exposed by toggling the
 * background: the PyBoy driver screenshots once at the "pre-scroll" tableau
 * and once after the scroll burst.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <gb/gb.h>
#include <stdint.h>
#include "text40.h"

void main(void)
{
    uint8_t i;
    char buf[8];

    text40_init();

    /* Header — palette 0 (red) */
    text40_color(0);
    text40_puts("uHART83-jash 40col engine ............ OK\n");

    /* A full 40-char ruler to prove the width (40 chars exactly). */
    text40_color(2); /* yellow */
    text40_puts("0123456789012345678901234567890123456789\n");

    /* A command list, each row a different palette. */
    text40_color(3); text40_puts("$ ls -la /bin  cat echo grep sed awk pwd\n");
    text40_color(4); text40_puts("$ ps aux | grep init   uptime   whoami\n");
    text40_color(5); text40_puts("$ make && ./run --verbose --color=auto\n");
    text40_color(6); text40_puts("drwxr-xr-x  root root  4096 jun  5 boot/\n");
    text40_color(7); text40_puts("-rw-r--r--  user user  1234 jun  5 a.txt\n");
    text40_color(1); text40_puts("hello, 40 columns of crisp half-width!!\n");

    /* Fill toward the bottom (rows 8..17) without scrolling yet. */
    text40_color(3);
    for (i = 8; i < 18; i++) {
        text40_puts("line ");
        buf[0] = '0' + (i / 10);
        buf[1] = '0' + (i % 10);
        buf[2] = 0;
        text40_puts(buf);
        text40_puts(": the quick brown fox jumps over!\n");
    }
    /* cursor is now at row 17 col 0 after the wrap of the last newline... the
     * grid is full; this is the PRE-SCROLL frame. */
    text40_refresh();

    /* Hold the pre-scroll image long enough for the driver to grab it. */
    for (i = 0; i < 60; i++) wait_vbl_done();

    /* Now FORCE several scrolls: each newline at the last row rolls up. */
    text40_color(4);
    text40_puts("SCROLL-1 >>> contents shifted up by one\n");
    text40_color(6);
    text40_puts("SCROLL-2 >>> bottom rows are fresh text\n");
    text40_color(2);
    text40_puts("SCROLL-3 >>> the header has scrolled off!\n");
    text40_refresh();

    while (1) wait_vbl_done();
}
