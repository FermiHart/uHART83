/* uHART83 · jash.c — the shell: Unix-like command parser for GB.
 *
 * Commands: pwd, ls, cd, mkdir, rm, cat, whoami, date, uptime, df
 *           motd (show MOTD), fortune (random phrase)
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <stdint.h>
#include <string.h>
#include "hart83.h"

/* Extern VFS */
extern vfs_entry_t *vfs_find(const char *path);
extern vfs_entry_t *vfs_find_by_idx(uint8_t idx);
extern vfs_entry_t *vfs_create(const char *path, uint8_t is_dir);
extern int8_t vfs_delete(const char *path);
extern void vfs_write(const char *path, const char *data);
extern const char *vfs_read(const char *path, uint16_t *size_out);
extern uint8_t vfs_is_dir(const char *path);
extern uint8_t vfs_count(void);
extern const char *vfs_get_fortune(void);

static char cwd[32] = "/root";

/* ─────────────────────────────────────────────────────────────────────── */
/* String utilities */

static int8_t str_eq_ci(const char *a, const char *b)
{
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

static void tty_puts_buf(const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    for (i = 0; i < len; i++) {
        tty_putc(buf[i]);
    }
}

/* ─────────────────────────────────────────────────────────────────────── */
/* Commands */

static void cmd_pwd(void)
{
    colors_set_info();
    tty_puts(cwd);
    tty_puts("\n");
}

static void cmd_ls(void)
{
    uint8_t i;
    uint8_t count = vfs_count();
    uint8_t found = 0;
    
    colors_set_success();
    for (i = 0; i < count; i++) {
        vfs_entry_t *e = vfs_find_by_idx(i);
        if (!e) continue;
        
        /* Filter: show entries in current dir */
        /* Simplified: just list all */
        tty_puts(e->path);
        if (e->is_dir) tty_puts("/");
        tty_puts(" ");
        found++;
        
        if (found > 0 && found % 3 == 0) tty_puts("\n");
    }
    if (found > 0) tty_puts("\n");
}

static void cmd_cd(char *arg)
{
    if (!arg || arg[0] == '\0') {
        strncpy(cwd, "/root", sizeof(cwd) - 1);
    } else {
        /* Simple: just change cwd, no validation */
        strncpy(cwd, arg, sizeof(cwd) - 1);
    }
    cwd[sizeof(cwd) - 1] = '\0';
}

static void cmd_mkdir(char *arg)
{
    if (!arg || arg[0] == '\0') {
        tty_puts("usage: mkdir <path>\n");
        return;
    }
    if (vfs_create(arg, 1)) {
        tty_puts("ok\n");
    } else {
        tty_puts("error\n");
    }
}

static void cmd_rm(char *arg)
{
    if (!arg || arg[0] == '\0') {
        tty_puts("usage: rm <path>\n");
        return;
    }
    if (vfs_delete(arg) == 0) {
        tty_puts("ok\n");
    } else {
        tty_puts("not found\n");
    }
}

static void cmd_cat(char *arg)
{
    if (!arg || arg[0] == '\0') {
        tty_puts("usage: cat <path>\n");
        return;
    }
    
    uint16_t size = 0;
    const char *data = vfs_read(arg, &size);
    if (data && size > 0) {
        tty_puts_buf((const uint8_t *)data, size);
        if (data[size - 1] != '\n') tty_puts("\n");
    } else {
        tty_puts("not found\n");
    }
}

static void cmd_whoami(void)
{
    tty_puts("root\n");
}

static void cmd_date(void)
{
    tty_puts("2026-06-05 00:00:00\n");
}

static void cmd_uptime(void)
{
    uint16_t frames = sys_frames();
    tty_puts("up ");
    tty_putu(frames / 60);
    tty_puts("s\n");
}

static void cmd_df(void)
{
    tty_puts("32K GB ROM (5 max files)\n");
}

static void cmd_motd(void)
{
    uint16_t size = 0;
    const char *data = vfs_read("/etc/motd", &size);
    if (data && size > 0) {
        tty_puts_buf((const uint8_t *)data, size);
        if (data[size - 1] != '\n') tty_puts("\n");
    }
}

static void cmd_fortune(void)
{
    const char *msg = vfs_get_fortune();
    tty_puts(msg);
    tty_puts("\n");
}

static void cmd_help(void)
{
    tty_puts("Commands:\n");
    tty_puts("pwd cat cd ls mkdir rm\n");
    tty_puts("whoami date uptime df\n");
    tty_puts("motd fortune help\n");
}

/* ─────────────────────────────────────────────────────────────────────── */
/* Dispatcher */

void jash_dispatch(char *line)
{
    if (!line || line[0] == '\0') return;
    
    /* Parse: command [arg] */
    char cmd[32], arg[32];
    uint8_t i = 0, j = 0;
    
    /* Extract command */
    while (line[i] && line[i] != ' ' && j < 31) {
        cmd[j++] = line[i++];
    }
    cmd[j] = '\0';
    
    /* Skip spaces */
    while (line[i] && line[i] == ' ') i++;
    
    /* Extract arg */
    j = 0;
    while (line[i] && j < 31) {
        arg[j++] = line[i++];
    }
    arg[j] = '\0';
    
    /* Dispatch (case-insensitive) */
    if (str_eq_ci(cmd, "pwd")) {
        cmd_pwd();
    } else if (str_eq_ci(cmd, "cd")) {
        cmd_cd(arg);
    } else if (str_eq_ci(cmd, "ls")) {
        cmd_ls();
    } else if (str_eq_ci(cmd, "mkdir")) {
        cmd_mkdir(arg);
    } else if (str_eq_ci(cmd, "rm")) {
        cmd_rm(arg);
    } else if (str_eq_ci(cmd, "cat")) {
        cmd_cat(arg);
    } else if (str_eq_ci(cmd, "whoami")) {
        cmd_whoami();
    } else if (str_eq_ci(cmd, "date")) {
        cmd_date();
    } else if (str_eq_ci(cmd, "uptime")) {
        cmd_uptime();
    } else if (str_eq_ci(cmd, "df")) {
        cmd_df();
    } else if (str_eq_ci(cmd, "motd")) {
        cmd_motd();
    } else if (str_eq_ci(cmd, "fortune")) {
        cmd_fortune();
    } else if (str_eq_ci(cmd, "help")) {
        cmd_help();
    } else {
        tty_puts("command not found\n");
    }
}
