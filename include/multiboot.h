/*
 * NebulaOS Multiboot v1 Boot Information API
 *
 * Only the fields required to preserve GRUB's boot info are declared here.
 */

#ifndef NEBULA_MULTIBOOT_H
#define NEBULA_MULTIBOOT_H

#include "types.h"

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002U

#define MULTIBOOT_INFO_FLAG_MEM     0x00000001U
#define MULTIBOOT_INFO_FLAG_DEVICE  0x00000002U
#define MULTIBOOT_INFO_FLAG_CMDLINE 0x00000004U
#define MULTIBOOT_INFO_FLAG_FRAMEBUFFER 0x00001000U

#define MULTIBOOT_FRAMEBUFFER_TYPE_INDEXED 0U
#define MULTIBOOT_FRAMEBUFFER_TYPE_RGB     1U
#define MULTIBOOT_FRAMEBUFFER_TYPE_EGA_TEXT 2U

typedef struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms1;
    uint32_t syms2;
    uint32_t syms3;
    uint32_t syms4;
    uint32_t mmap_length;
    uint32_t mmap_addr;
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint8_t framebuffer_bpp;
    uint8_t framebuffer_type;
    uint16_t reserved;
    uint8_t red_field_position;
    uint8_t red_mask_size;
    uint8_t green_field_position;
    uint8_t green_mask_size;
    uint8_t blue_field_position;
    uint8_t blue_mask_size;
} __attribute__((packed)) multiboot_info_t;

extern uint32_t multiboot_magic_value;
extern uint32_t multiboot_info_ptr;

uint32_t multiboot_magic(void);
uint32_t multiboot_info_addr(void);
int multiboot_valid(void);
const multiboot_info_t *multiboot_info(void);

#endif /* NEBULA_MULTIBOOT_H */
