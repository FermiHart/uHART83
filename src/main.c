/* uHart83-jash · main.c — Boot and shell loop.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <stdint.h>
#include "hart83.h"

/* Extern modules */
extern void vfs_init(void);
extern void jash_dispatch(char *line);

void main(void)
{
    tty_init();
    vfs_init();
    
    /* Boot sequence */
    splash_show();
    
    /* Shell prompt loop */
    tty_puts("\nuHart83-jash shell\n");
    tty_puts("type 'help' for commands\n\n");
    
    for (;;) {
        char buf[40];
        tty_puts("$ ");
        tty_readline(buf, sizeof(buf));
        jash_dispatch(buf);
        tty_puts("\n");
    }
}
