/* uHart83 · splash.c — Cartridge title screen and jingle.
 *
 *  Boot sequence: play jingle, show title, then drop to shell.
 *
 *  F E R M I ∞ H A R T <contact@fermihart.com>
 *  SPDX-License-Identifier: Unlicense
 */
#include "hart83.h"
#include <gb/gb.h>
#include <stdio.h>

void splash_show(void)
{
    uint8_t i;

    /* Clear screen */
    cls();
    
    /* Play boot jingle: 3-tone ascending beep */
    for (i = 0; i < 3; i++) {
        beep_tone(30 + i * 10, 512 - i * 80);  /* freq rising */
    }

    /* Show title (centered via newlines) */
    tty_puts("\n\n");
    tty_puts("   uHart83-jash v1.0\n");
    tty_puts("\n");
    tty_puts("  Unix shell on GB\n");
    tty_puts("\n\n");
    tty_puts("     Type 'help'\n");
    tty_puts("   for commands\n");
    tty_puts("\n");
    tty_puts("     (press A)\n");

    /* Paint rainbow bands over the title (CGB only; no-op on DMG). */
    colors_paint_rainbow();

    /* Wait for input or timeout (for headless compat) */
    uint16_t timeout = 300;
    while (timeout-- && !((joypad() & 0x80))) {
        wait_vbl_done();
    }

    cls();
}

#define SRAM_CART_ADDR 0xA000
#define SRAM_MAGIC     0x5448  /* "TH" (Tag Hart) */

void sram_write_magic(void)
{
    ENABLE_RAM;
    *((volatile uint16_t *)SRAM_CART_ADDR) = SRAM_MAGIC;
    DISABLE_RAM;
}

uint8_t sram_has_magic(void)
{
    uint16_t val;
    ENABLE_RAM;
    val = *((volatile uint16_t *)SRAM_CART_ADDR);
    DISABLE_RAM;
    return val == SRAM_MAGIC;
}
