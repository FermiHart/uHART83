/* uHart83 — shared types and subsystem contracts.
 *
 * Sibling of uZ80: same soul (uForth, in-RAM fs, micro-kernel shell),
 * rebuilt native for the Game Boy's Sharp SM83. This header is the GB
 * analogue of uZ80's uz80.h — same tty contract so forth.c / fs.c / cmd.c
 * migrate unchanged; the implementations underneath are GB-native.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#ifndef HART83_H
#define HART83_H

#include <stdint.h>

/* ── geometry (Game Boy background: 20 visible cols, 18 rows) ───────────── */
#define COLS 20
#define ROWS 18

/* ── tty contract (tty.c, GB-native — same names as uZ80) ───────────────── */
void tty_init(void);
void tty_clear(void);
void tty_putc(char c);                 /* handles \n, scrolls automatically */
void tty_puts(const char *s);
void tty_putu(uint16_t n);             /* unsigned decimal                  */
void tty_readline(char *buf, uint8_t cap);  /* on-screen keyboard (spike 002) */

/* ── fs.c (in-RAM filesystem, migrated from uZ80) ───────────────────────── */
#define FS_NAMEMAX 12
#define FS_FILEMAX 16
#define FS_DATAMAX 256

typedef struct {
    char    name[FS_NAMEMAX];
    uint8_t size;
    uint8_t data[FS_DATAMAX];
} fs_file_t;

void          fs_init(void);
fs_file_t    *fs_find(const char *name);
fs_file_t    *fs_create(const char *name);
int8_t        fs_delete(const char *name);
fs_file_t    *fs_iter(uint8_t i);
void          fs_write(fs_file_t *f, const char *text);

/* ── forth.c (uForth, migrated from uZ80) ───────────────────────────────── */
void forth_repl(void);
void forth_eval(const char *script);

/* ── system services (GB-native, replace uZ80's UZ_FRAMES16 macro) ──────── */
uint16_t sys_frames(void);             /* V-blank tick count since boot      */

/* ── command history (tty.c) ────────────────────────────────────────────── */
#define HIST_DEPTH 8
uint8_t     tty_hist_count(void);
const char *tty_hist_get(uint8_t back);   /* 1 = most recent, "" if none     */

/* ── sound (kernel.c, Wave 5 — GB APU) ──────────────────────────────────── */
void beep_tone(uint16_t cycles, uint16_t half);

/* ── VFS (micro filesystem, hierarchical: /bin /etc /home /root /tmp) ──── */
/* RAM budget: the GB has only 8 KB WRAM, shared with the 40-col text40 engine
 * (grid 720B + cellpal 360B + pair cache 512B). VFS entries are therefore kept
 * small: path 24B + data 96B per entry. Real files here (motd, hostname,
 * os-release, .profile) are well under 96 bytes. */
typedef struct {
    char path[24];
    uint16_t size;
    uint8_t data[96];
    uint8_t is_dir;
    uint8_t is_symlink;
} vfs_entry_t;

void vfs_init(void);
vfs_entry_t *vfs_find(const char *path);
vfs_entry_t *vfs_find_by_idx(uint8_t idx);
vfs_entry_t *vfs_create(const char *path, uint8_t is_dir);
int8_t vfs_delete(const char *path);
void vfs_write(const char *path, const char *data);
const char *vfs_read(const char *path, uint16_t *size_out);
uint8_t vfs_is_dir(const char *path);
uint8_t vfs_count(void);
const char *vfs_get_fortune(void);

/* ── jash (Unix-like shell, ~12 commands) ────────────────────────────── */
void jash_dispatch(char *line);

/* ── splash (boot title, jingle, SRAM persistence) ──────────────────────── */
void splash_show(void);
uint8_t sram_has_magic(void);
void sram_write_magic(void);

/* ── colors (CGB rainbow + DMG grayscale auto-detect) ────────────────────── */
void colors_init(void);
void colors_set_prompt(void);
void colors_set_output(void);
void colors_set_success(void);
void colors_set_error(void);
void colors_set_info(void);
uint8_t colors_is_cgb(void);
uint8_t colors_current_palette(void);
void colors_paint_rainbow(void);
void colors_paint_row(uint8_t row, uint8_t pal);

#endif /* HART83_H */
