/* uHART83 · sound.c — Game Boy APU beep on channel 1.
 *
 *  Translate the uZ80 beep_tone(cycles, half) contract into a real square
 *  wave on the Game Boy's APU channel 1 (NR10-NR14 registers).
 *
 *  uZ80 API: beep_tone(cycles, half) where:
 *    - cycles = how long to sound (in... what unit?)
 *    - half = frequency divider / 2 (so higher = lower pitch)
 *
 *  Game Boy tone formula:
 *    f = 131072 / (2048 - X) Hz, where X = NR13/NR14 frequency value
 *    Volume: NR12 envelope (0-15)
 *
 *  We'll map:
 *    half → frequency (smaller half = higher pitch)
 *    cycles → duration in frames (~59.7 Hz, so cycles/60 ≈ seconds)
 *
 *  F E R M I ∞ H A R T <contact@fermihart.com>
 *  SPDX-License-Identifier: Unlicense
 */
#include "hart83.h"
#include <gb/gb.h>
#include <gb/hardware.h>

/* GB APU registers via GBDK */
#define NR10 0xFF10  /* sweep */
#define NR11 0xFF11  /* duty + length */
#define NR12 0xFF12  /* envelope */
#define NR13 0xFF13  /* frequency low */
#define NR14 0xFF14  /* frequency high + control */

void beep_tone(uint16_t cycles, uint16_t half)
{
    uint8_t  freq_val;
    uint16_t duration_frames;

    if (cycles == 0 || half == 0) return;

    /* Clamp half to a reasonable frequency. The Game Boy APU frequency
     * register (11 bits, 0-2047) maps to pitch. We use half as a simple
     * pitch parameter: smaller = higher pitch. Map to 0-2047 range. */
    freq_val = (uint8_t)((half > 2047) ? 0 : (2047 - half) & 0xFF);

    /* Duration: cycles → frames. Assume cycles is in "ticks" at ~3.6MHz.
     * The GB V-blank is ~59.7 Hz, so 1 frame ≈ 60000 cycles.
     * For simplicity, map cycles directly to a frame count with scaling. */
    duration_frames = (cycles / 100) + 1;  /* 100 ticks ≈ 1 frame */

    /* Program the APU:
     * NR12 (envelope): start at full volume (15), decay (envelope time = 0)
     * NR13 (frequency low): set low 8 bits
     * NR14 (frequency high + trigger): set high 3 bits, trigger + length */

    /* Set sweep to 0 (no sweep) */
    *((volatile uint8_t *)NR10) = 0x00;

    /* Set duty cycle (50%) and length (full) */
    *((volatile uint8_t *)NR11) = 0x80;  /* duty 50%, length = max */

    /* Set envelope: vol=15, decay rate=1 (smooth fade) */
    *((volatile uint8_t *)NR12) = 0xF1;  /* 0xFX = vol 15, X = envelope time */

    /* Set frequency */
    *((volatile uint8_t *)NR13) = freq_val;  /* low 8 bits of frequency */
    *((volatile uint8_t *)NR14) = 0x80;      /* trigger, length enabled */

    /* Wait for the tone to decay */
    for (uint16_t i = 0; i < duration_frames; i++) {
        wait_vbl_done();
    }

    /* Silence: stop the sound */
    *((volatile uint8_t *)NR12) = 0x00;
}
