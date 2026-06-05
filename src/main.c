/* uHART83-jash · main.c — Boot and shell loop.
 *
 * Screen is split into two fixed zones (40x18 grid):
 *   rows 0..11  command output — a scrolling window
 *   rows 12..17 on-screen keyboard — pinned, never scrolls
 * text40_set_scroll_region(0,11) keeps output above the keyboard so short
 * command output is no longer overwritten when the keyboard redraws.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <stdint.h>
#include "hart83.h"
#include "text40.h"

/* Extern modules */
extern void vfs_init(void);
extern void jash_dispatch(char *line);

#define OUT_TOP    0
#define OUT_BOTTOM 11        /* output scroll window: rows 0..11             */

void main(void)
{
    tty_init();                /* brings up the text40 40-column engine */
    vfs_init();

    /* Boot splash (uses full screen) */
    splash_show();

    /* Lock output to the upper window; keyboard owns rows 12..17. */
    text40_clear();
    text40_set_scroll_region(OUT_TOP, OUT_BOTTOM);

    /* Shell banner in the output window */
    text40_color(0);
    text40_gotoxy(0, OUT_BOTTOM); tty_puts("uHART83-jash shell"); text40_putc('\n');
    text40_color(2);
    text40_gotoxy(0, OUT_BOTTOM); tty_puts("type 'help' for commands"); text40_putc('\n');

    for (;;) {
        char buf[40];
        tty_readline(buf, sizeof(buf)); /* keyboard draws live in rows 12..17 */

        /* Echo the entered command into the output history */
        text40_color(4);
        text40_gotoxy(0, OUT_BOTTOM);
        tty_puts("$ "); tty_puts(buf); text40_putc('\n');

        /* Run it — output flows into the scroll window (rows 0..11) */
        text40_color(0);
        text40_gotoxy(0, OUT_BOTTOM);
        jash_dispatch(buf);
    }
}
