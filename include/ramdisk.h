/*
 * NebulaOS RAM Disk Driver Header
 *
 * RAM-based block device for storage system testing
 */

#ifndef NEBULA_RAMDISK_H
#define NEBULA_RAMDISK_H

#include <types.h>

/* RAM Disk Functions */
int ramdisk_init(void);
int ramdisk_format(void);
uint32_t ramdisk_get_size(void);
uint32_t ramdisk_get_block_size(void);
uint32_t ramdisk_get_total_blocks(void);

/* Testing Functions */
int ramdisk_test_basic(void);
int ramdisk_test_stress(void);

#endif /* NEBULA_RAMDISK_H */