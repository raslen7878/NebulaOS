/*
 * NebulaOS Multiboot v1 storage and accessors.
 *
 * GRUB passes EAX=magic and EBX=info pointer to _start. We keep those values
 * in initialized data so the BSS clear routine cannot overwrite them.
 */

#include "../include/multiboot.h"

uint32_t multiboot_magic(void)
{
    return multiboot_magic_value;
}

uint32_t multiboot_info_addr(void)
{
    return multiboot_info_ptr;
}

int multiboot_valid(void)
{
    return multiboot_magic_value == MULTIBOOT_BOOTLOADER_MAGIC;
}

const multiboot_info_t *multiboot_info(void)
{
    if (!multiboot_valid() || multiboot_info_ptr == 0) {
        return 0;
    }

    return (const multiboot_info_t *)multiboot_info_ptr;
}
