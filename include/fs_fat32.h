/*
 *  NebulaOS FAT32 Header
 */

#ifndef NEBULA_FAT32_H
#define NEBULA_FAT32_H

#include "types.h"

/* ============================================================
   Directory Entry (كامل - من FAT32 spec)
   ============================================================ */
typedef struct {
    uint8_t  name[8];
    uint8_t  ext[3];
    uint8_t  attributes;
    uint8_t  reserved;
    uint8_t  create_time_ms;
    uint16_t create_time;
    uint16_t create_date;
    uint16_t access_date;
    uint16_t cluster_high;
    uint16_t modify_time;
    uint16_t modify_date;
    uint16_t cluster_low;
    uint32_t file_size;
} __attribute__((packed)) fat32_direntry_t;

/* Attributes */
#define FAT32_ATTR_READONLY   0x01
#define FAT32_ATTR_HIDDEN      0x02
#define FAT32_ATTR_SYSTEM      0x04
#define FAT32_ATTR_VOLUME_ID   0x08
#define FAT32_ATTR_DIRECTORY   0x10
#define FAT32_ATTR_ARCHIVE     0x20

/* ============================================================
   API
   ============================================================ */

/* تهيئة FAT32 */
int fat32_init(void);

/* قراءة ملف */
int fat32_read_file(const char *path, char *buffer, int max_size);

/* قراءة محتويات مجلد */
int fat32_list_dir(const char *path, fat32_direntry_t *entries, int max_entries);

/* الحصول على اسم الـ volume */
int fat32_get_volume_label(char *label, int max_len);

#endif /* NEBULA_FAT32_H */
