/* uHART83 · vfs.c — Micro VFS for Game Boy (in-RAM, hierarchical).
 *
 * Filesystem hierarchy:
 *   /bin/       (symlinks: ls, pwd, cd, etc)
 *   /etc/       (config: motd, fortune)
 *   /home/      (user home)
 *   /root/      (root home)
 *   /tmp/       (temp files)
 *
 * Max 20 files/dirs, each max 256 bytes.
 *
 * F E R M I ∞ H A R T <contact@fermihart.com>
 * SPDX-License-Identifier: Unlicense
 */
#include <stdint.h>
#include <string.h>
#include "hart83.h"

#define VFS_MAX 20
#define VFS_NAMEMAX 32
#define VFS_DATAMAX 256

static vfs_entry_t vfs[VFS_MAX];
static uint8_t vfs_count_actual = 0;

/* ─────────────────────────────────────────────────────────────────────── */
/* Fortune messages (rotating inspiration) */

static const char *fortunes[] = {
    "Unix: where a % s a # b\nmeans: form b into a%.",
    "Do not seek to follow\nin the footsteps of\nthe wise.",
    "The only way out\nis through.",
    "There is no time\nlike the present.",
    "Recursion: n. see n.",
    "rm -rf /\n\n[kidding]",
    "In Unix we trust.",
    "Keep it simple, stupid.",
};
#define FORTUNE_COUNT 8

static uint8_t fortune_idx = 0;

static void vfs_add_file(const char *path, const char *data, uint8_t is_dir)
{
    if (vfs_count_actual >= VFS_MAX) return;
    
    vfs_entry_t *e = &vfs[vfs_count_actual];
    strncpy(e->path, path, VFS_NAMEMAX - 1);
    e->path[VFS_NAMEMAX - 1] = '\0';
    e->is_dir = is_dir;
    e->is_symlink = 0;
    
    if (data) {
        uint16_t len = strlen(data);
        if (len > VFS_DATAMAX) len = VFS_DATAMAX;
        memcpy(e->data, (uint8_t *)data, len);
        e->size = len;
    } else {
        e->size = 0;
    }
    
    vfs_count_actual++;
}

void vfs_init(void)
{
    char buf[256];
    
    memset(vfs, 0, sizeof(vfs));
    vfs_count_actual = 0;
    
    /* Directories */
    vfs_add_file("/", NULL, 1);
    vfs_add_file("/bin", NULL, 1);
    vfs_add_file("/etc", NULL, 1);
    vfs_add_file("/home", NULL, 1);
    vfs_add_file("/root", NULL, 1);
    vfs_add_file("/tmp", NULL, 1);
    
    /* /etc/motd — Message of the Day */
    strcpy(buf, "uHART83 v1.0\n");
    strcat(buf, "Unix shell on Game Boy\n");
    strcat(buf, "Type 'help' for cmds\n");
    vfs_add_file("/etc/motd", buf, 0);
    
    /* /etc/hostname */
    vfs_add_file("/etc/hostname", "uhart83\n", 0);
    
    /* /etc/os-release */
    strcpy(buf, "NAME=\"uHART83\"\n");
    strcat(buf, "VERSION=\"1.0\"\n");
    strcat(buf, "ID=uhart83\n");
    strcat(buf, "SHELL=jash\n");
    vfs_add_file("/etc/os-release", buf, 0);
    
    /* /root/profile — shell config stub */
    vfs_add_file("/root/.profile", "# user config\n", 0);
    
    /* /home/user */
    strcpy(buf, "welcome to ~\n");
    vfs_add_file("/home/user", buf, 0);
    
    /* /tmp/note — temp file example */
    vfs_add_file("/tmp/note", "temporary file\n", 0);
    
    /* /bin symlinks (conceptual, stored as files) */
    vfs_add_file("/bin/ls", "exec:ls\n", 0);
    vfs_add_file("/bin/pwd", "exec:pwd\n", 0);
    vfs_add_file("/bin/cd", "exec:cd\n", 0);
}

vfs_entry_t *vfs_find(const char *path)
{
    uint8_t i;
    for (i = 0; i < vfs_count_actual; i++) {
        if (strcmp(vfs[i].path, path) == 0) {
            return &vfs[i];
        }
    }
    return NULL;
}

vfs_entry_t *vfs_find_by_idx(uint8_t idx)
{
    if (idx >= vfs_count_actual) return NULL;
    return &vfs[idx];
}

vfs_entry_t *vfs_create(const char *path, uint8_t is_dir)
{
    if (vfs_count_actual >= VFS_MAX) return NULL;
    if (vfs_find(path)) return NULL;  /* Already exists */
    
    vfs_entry_t *e = &vfs[vfs_count_actual];
    strncpy(e->path, path, VFS_NAMEMAX - 1);
    e->path[VFS_NAMEMAX - 1] = '\0';
    e->is_dir = is_dir;
    e->is_symlink = 0;
    e->size = 0;
    vfs_count_actual++;
    
    return e;
}

int8_t vfs_delete(const char *path)
{
    uint8_t i;
    for (i = 0; i < vfs_count_actual; i++) {
        if (strcmp(vfs[i].path, path) == 0) {
            uint8_t j;
            for (j = i; j < vfs_count_actual - 1; j++) {
                memcpy(&vfs[j], &vfs[j + 1], sizeof(vfs_entry_t));
            }
            vfs_count_actual--;
            return 0;
        }
    }
    return -1;
}

void vfs_write(const char *path, const char *data)
{
    vfs_entry_t *e = vfs_find(path);
    if (!e) return;
    
    uint16_t len = strlen(data);
    if (len > VFS_DATAMAX) len = VFS_DATAMAX;
    
    memcpy(e->data, (uint8_t *)data, len);
    e->size = len;
}

const char *vfs_read(const char *path, uint16_t *size_out)
{
    vfs_entry_t *e = vfs_find(path);
    if (!e) return NULL;
    
    if (size_out) *size_out = e->size;
    return (const char *)e->data;
}

uint8_t vfs_is_dir(const char *path)
{
    vfs_entry_t *e = vfs_find(path);
    if (!e) return 0;
    return e->is_dir;
}

uint8_t vfs_count(void)
{
    return vfs_count_actual;
}

/* Get next fortune message */
const char *vfs_get_fortune(void)
{
    const char *msg = fortunes[fortune_idx % FORTUNE_COUNT];
    fortune_idx++;
    return msg;
}
