/*
 * NebulaOS Real Disk Filesystem Wrapper
 *
 * Thin compatibility layer for the ATA-backed FAT32 partition.
 */

#ifndef NEBULA_DISK_FS_H
#define NEBULA_DISK_FS_H

#include "types.h"

int disk_fs_init(void);
int disk_fs_read_file(const char *path, char *buffer, int max_size);
int disk_fs_list_root(char *buffer, int max_size);
int disk_fs_get_volume_label(char *label, int max_len);

#endif /* NEBULA_DISK_FS_H */
