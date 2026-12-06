/*
 * NebulaOS Storage Management System Header
 *
 * Real file system implementation for bare-metal OS
 */

#ifndef NEBULA_STORAGE_H
#define NEBULA_STORAGE_H

#include <types.h>

/* File attributes */
#define FS_ATTR_FILE       0x01
#define FS_ATTR_DIRECTORY  0x02
#define FS_ATTR_HIDDEN     0x04
#define FS_ATTR_SYSTEM     0x08
#define FS_ATTR_READONLY   0x10

/* File modes */
#define FS_MODE_READ       0x01
#define FS_MODE_WRITE      0x02
#define FS_MODE_APPEND     0x04
#define FS_MODE_CREATE     0x08

/* Storage device information */
typedef struct {
    uint32_t total_space;    /* Total space in bytes */
    uint32_t free_space;     /* Free space in bytes */
    uint32_t used_space;     /* Used space in bytes */
    uint32_t block_size;     /* Block size in bytes */
    char volume_label[32];   /* Volume label */
} storage_info_t;

/* File system entry (directory entry) */
typedef struct {
    char name[32];           /* File/directory name */
    uint32_t size;           /* Size in bytes */
    uint32_t first_block;    /* First data block */
    uint32_t attributes;     /* File attributes */
    uint32_t create_time;    /* Creation timestamp */
    uint32_t modify_time;    /* Modification timestamp */
    uint32_t access_time;    /* Access timestamp */
} filesystem_entry_t;

/* Main Functions */
int storage_init(void);
int storage_register_device(const char *name, uint32_t total_blocks,
                          void (*read_func)(uint32_t, uint32_t, void*),
                          void (*write_func)(uint32_t, uint32_t, void*));
int storage_unregister_device(uint32_t device_id);

/* File System Operations */
int storage_format_device(uint32_t device_id, const char *volume_label);
int storage_mount_device(uint32_t device_id);
int storage_unmount_device(uint32_t device_id);

/* File Operations */
int storage_open_file(const char *path, uint32_t mode);
int storage_close_file(uint32_t file_id);
int storage_read_file(uint32_t file_id, void *buffer, uint32_t size);
int storage_write_file(uint32_t file_id, const void *buffer, uint32_t size);
int storage_seek_file(uint32_t file_id, uint32_t position);
uint32_t storage_get_file_size(uint32_t file_id);

/* Directory Operations */
int storage_create_directory(const char *path);
int storage_list_directory(const char *path, filesystem_entry_t *entries, uint32_t max_entries);

/* Utilities */
int storage_get_device_info(uint32_t device_id, storage_info_t *info);
void storage_print_stats(void);

#endif /* NEBULA_STORAGE_H */