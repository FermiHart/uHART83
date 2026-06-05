/* uHart83 · splash.c — Cartridge title screen and jingle.
 *
 *  Boot sequence: play jingle, show title, then drop to shell.
 *
 *  F E R M I ∞ H A R T <contact@fermihart.com>
 *  SPDX-License-Identifier: Unlicense
 */
#include "hart83.h"
#include "text40.h"
#include <gb/gb.h>
#include <stdio.h>

void splash_show(void)
{
    uint8_t i;

    /* Clear screen via text40 (owns VRAM now) */
    text40_clear();

    /* Play boot jingle: 3-tone ascending beep */
    for (i = 0; i < 3; i++) {
        beep_tone(30 + i * 10, 512 - i * 80);  /* freq rising */
    }

    /* Show title — each line a different rainbow palette (40-col centered) */
    text40_color(0); text40_gotoxy(0, 3);  text40_puts("          uHART83-jash v1.0");
    text40_color(4); text40_gotoxy(0, 5);  text40_puts("        Unix shell on Game Boy");
    text40_color(2); text40_gotoxy(0, 8);  text40_puts("          Type 'help' for cmds");
    text40_color(3); text40_gotoxy(0, 11); text40_puts("              (press A)");
    text40_refresh();

    /* Wait for input or timeout (for headless compat) */
    uint16_t timeout = 300;
    while (timeout-- && !((joypad() & 0x80))) {
        wait_vbl_done();
    }

    text40_clear();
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
