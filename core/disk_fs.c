/*
 * NebulaOS Real Disk Filesystem Wrapper
 *
 * This module exposes the ATA-backed FAT32 filesystem in a simpler,
 * project-friendly API for the kernel and desktop tools.
 */

#include "../include/disk_fs.h"
#include "../include/fs_fat32.h"
#include "../include/string.h"

static int g_disk_fs_ready = 0;

int disk_fs_init(void)
{
    int ret = fat32_init();
    if (ret == 0) {
        g_disk_fs_ready = 1;
    }
    return ret;
}

int disk_fs_read_file(const char *path, char *buffer, int max_size)
{
    if (!g_disk_fs_ready || !path || !buffer || max_size <= 0) {
        return -1;
    }
    return fat32_read_file(path, buffer, max_size);
}

int disk_fs_list_root(char *buffer, int max_size)
{
    fat32_direntry_t entries[16];
    int count;
    int written = 0;
    int i;

    if (!g_disk_fs_ready || !buffer || max_size <= 0) {
        return -1;
    }

    count = fat32_list_dir("/", entries, 16);
    if (count <= 0) {
        return 0;
    }

    buffer[0] = '\0';
    for (i = 0; i < count && written < max_size - 1; i++) {
        char name[16];
        int pos = 0;
        int j;

        for (j = 0; j < 8 && entries[i].name[j] != ' ' && pos < (int)sizeof(name) - 1; j++) {
            name[pos++] = entries[i].name[j];
        }
        if (entries[i].ext[0] != ' ') {
            if (pos < (int)sizeof(name) - 1) {
                name[pos++] = '.';
            }
            for (j = 0; j < 3 && entries[i].ext[j] != ' ' && pos < (int)sizeof(name) - 1; j++) {
                name[pos++] = entries[i].ext[j];
            }
        }
        name[pos] = '\0';

        if (written > 0) {
            if (written + 1 < max_size) {
                buffer[written++] = ' ';
                buffer[written] = '\0';
            }
        }

        if (written + pos + 1 < max_size) {
            strcpy(buffer + written, name);
            written += pos;
            buffer[written] = '\0';
        }
    }

    return written;
}

int disk_fs_get_volume_label(char *label, int max_len)
{
    if (!g_disk_fs_ready || !label || max_len <= 0) {
        return -1;
    }
    return fat32_get_volume_label(label, max_len);
}
