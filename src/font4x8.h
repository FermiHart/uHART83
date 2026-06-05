/* uHART83-jash · font4x8 — half-width 4x8 bitmap font.
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#ifndef FONT4X8_H
#define FONT4X8_H
#include <stdint.h>
#define FONT4X8_FIRST 0x20
#define FONT4X8_LAST  0x7E
/* 8 bytes por glifo, high nibble = pixels */
extern const uint8_t font4x8[(0x7E - 0x20 + 1) * 8];
#endif
