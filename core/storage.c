/*
 * NebulaOS Storage Management System
 *
 * Real file system implementation with block device management,
 * file operations, and directory handling for bare-metal OS
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"
#include "../include/storage.h"

/* Storage device management */
#define MAX_STORAGE_DEVICES 4
#define BLOCK_SIZE 512
#define MAX_OPEN_FILES 32

/* File system structures */
typedef struct {
    uint32_t total_blocks;
    uint32_t free_blocks;
    uint32_t block_size;
    uint32_t root_dir_block;
    char volume_label[32];
    uint32_t magic;  // 0x4E425346 ('NBFS')
} filesystem_superblock_t;

typedef struct {
    uint32_t device_id;
    uint32_t start_block;
    uint32_t num_blocks;
    bool allocated;
} block_allocation_t;

/* Storage device structure */
typedef struct {
    uint32_t id;
    char name[32];
    uint32_t total_blocks;
    uint32_t block_size;
    bool mounted;
    filesystem_superblock_t superblock_storage;
    filesystem_superblock_t *superblock;
    void (*read_block)(uint32_t device_id, uint32_t block_num, void *buffer);
    void (*write_block)(uint32_t device_id, uint32_t block_num, void *buffer);
} storage_device_t;

/* Open file structure */
typedef struct {
    uint32_t id;
    char path[256];
    uint32_t device_id;
    filesystem_entry_t entry;  // Static allocation instead of pointer
    uint32_t position;
    uint32_t mode;  // read, write, append
    bool open;
} open_file_t;

/* Global state */
static storage_device_t g_devices[MAX_STORAGE_DEVICES];
static open_file_t g_open_files[MAX_OPEN_FILES];
static uint32_t g_next_file_id = 1;
static uint32_t g_device_count = 0;

/* Block allocation bitmap (simulated - in real implementation would be on disk) */
#define MAX_BLOCKS 1024
static uint8_t g_block_bitmap[MAX_BLOCKS / 8];

/* ============================================================
   Block Device Management
   ============================================================ */
int storage_register_device(const char *name, uint32_t total_blocks,
                          void (*read_func)(uint32_t, uint32_t, void*),
                          void (*write_func)(uint32_t, uint32_t, void*))
{
    if (g_device_count >= MAX_STORAGE_DEVICES) return -1;

    storage_device_t *dev = &g_devices[g_device_count];
    dev->id = g_device_count;
    strncpy(dev->name, name, sizeof(dev->name) - 1);
    dev->total_blocks = total_blocks;
    dev->block_size = BLOCK_SIZE;
    dev->mounted = false;
    dev->read_block = read_func;
    dev->write_block = write_func;

    g_device_count++;
    return dev->id;
}

int storage_unregister_device(uint32_t device_id)
{
    if (device_id >= g_device_count) return -1;

    /* Close all open files on this device */
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].device_id == device_id) {
            storage_close_file(g_open_files[i].id);
        }
    }

    /* Remove device */
    for (uint32_t i = device_id; i < g_device_count - 1; i++) {
        g_devices[i] = g_devices[i + 1];
        g_devices[i].id = i;
    }
    g_device_count--;

    return 0;
}

/* ============================================================
   Block Allocation Management
   ============================================================ */
static void bitmap_set(uint32_t block_num)
{
    uint32_t byte_index = block_num / 8;
    uint32_t bit_index = block_num % 8;
    g_block_bitmap[byte_index] |= (1 << bit_index);
}

static void bitmap_clear(uint32_t block_num)
{
    uint32_t byte_index = block_num / 8;
    uint32_t bit_index = block_num % 8;
    g_block_bitmap[byte_index] &= ~(1 << bit_index);
}

static bool bitmap_test(uint32_t block_num)
{
    uint32_t byte_index = block_num / 8;
    uint32_t bit_index = block_num % 8;
    return (g_block_bitmap[byte_index] & (1 << bit_index)) != 0;
}

static uint32_t find_free_block(void)
{
    for (uint32_t i = 1; i < MAX_BLOCKS; i++) {  // Skip block 0 (superblock)
        if (!bitmap_test(i)) {
            bitmap_set(i);
            return i;
        }
    }
    return 0;  // No free blocks
}

static void free_block(uint32_t block_num)
{
    bitmap_clear(block_num);
}

/* ============================================================
   File System Operations
   ============================================================ */
int storage_format_device(uint32_t device_id, const char *volume_label)
{
    uint8_t block_buffer[BLOCK_SIZE];

    if (device_id >= g_device_count) return -1;

    storage_device_t *dev = &g_devices[device_id];

    /* Create superblock */
    filesystem_superblock_t superblock;
    superblock.magic = 0x4E425346;  // 'NBFS'
    superblock.total_blocks = dev->total_blocks;
    superblock.free_blocks = dev->total_blocks - 2;  // Reserve superblock and root dir
    superblock.block_size = BLOCK_SIZE;
    superblock.root_dir_block = 1;
    strncpy(superblock.volume_label, volume_label, sizeof(superblock.volume_label) - 1);
    superblock.volume_label[sizeof(superblock.volume_label) - 1] = '\0';

    /* Write superblock to block 0 */
    memset(block_buffer, 0, sizeof(block_buffer));
    memcpy(block_buffer, &superblock, sizeof(superblock));
    dev->write_block(device_id, 0, block_buffer);

    /* Initialize block bitmap */
    memset(g_block_bitmap, 0, sizeof(g_block_bitmap));
    bitmap_set(0);  // Superblock
    bitmap_set(1);  // Root directory

    /* Create root directory */
    filesystem_entry_t root_dir;
    memset(&root_dir, 0, sizeof(root_dir));
    strcpy(root_dir.name, ".");
    root_dir.attributes = FS_ATTR_DIRECTORY;
    root_dir.first_block = 1;
    root_dir.size = sizeof(filesystem_entry_t);  // At least one entry (itself)

    memset(block_buffer, 0, sizeof(block_buffer));
    memcpy(block_buffer, &root_dir, sizeof(root_dir));
    dev->write_block(device_id, 1, block_buffer);

    dev->superblock_storage = superblock;
    dev->superblock = &dev->superblock_storage;
    dev->mounted = true;

    vgacon_print("Formatted device: ");
    vgacon_print(volume_label);
    vgacon_print("\n");

    return 0;
}

int storage_mount_device(uint32_t device_id)
{
    uint8_t block_buffer[BLOCK_SIZE];

    if (device_id >= g_device_count) return -1;

    storage_device_t *dev = &g_devices[device_id];

    /* Read superblock */
    filesystem_superblock_t superblock;
    dev->read_block(device_id, 0, block_buffer);
    memcpy(&superblock, block_buffer, sizeof(superblock));

    /* Verify file system */
    if (superblock.magic != 0x4E425346) {
        vgacon_print("Invalid file system on device\n");
        return -1;
    }

    dev->superblock_storage = superblock;
    dev->superblock = &dev->superblock_storage;
    dev->mounted = true;

    /* Load block bitmap (simplified - in real FS this would be stored on disk) */
    memset(g_block_bitmap, 0, sizeof(g_block_bitmap));

    vgacon_print("Mounted device: ");
    vgacon_print(superblock.volume_label);
    vgacon_print("\n");

    return 0;
}

int storage_unmount_device(uint32_t device_id)
{
    if (device_id >= g_device_count) return -1;

    /* Close all open files */
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].device_id == device_id) {
            storage_close_file(g_open_files[i].id);
        }
    }

    g_devices[device_id].mounted = false;
    return 0;
}

/* ============================================================
   File Operations
   ============================================================ */
int storage_open_file(const char *path, uint32_t mode)
{
    /* For simplicity, assume single device and root directory */
    uint32_t device_id = 0;
    if (!g_devices[device_id].mounted) return -1;

    /* Find free file handle */
    int handle = -1;
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (!g_open_files[i].open) {
            handle = i;
            break;
        }
    }
    if (handle == -1) return -1;

    /* Initialize file handle */
    open_file_t *file = &g_open_files[handle];
    file->id = g_next_file_id++;
    file->device_id = device_id;
    strncpy(file->path, path, sizeof(file->path) - 1);
    file->position = 0;
    file->mode = mode;
    file->open = true;

    /* For now, create a new file if it doesn't exist */
    memset(&file->entry, 0, sizeof(filesystem_entry_t));
    strncpy(file->entry.name, path, sizeof(file->entry.name) - 1);
    file->entry.attributes = FS_ATTR_FILE;
    file->entry.first_block = find_free_block();
    file->entry.size = 0;

    return file->id;
}

int storage_close_file(uint32_t file_id)
{
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].id == file_id) {
            /* Write back file metadata if needed */
            g_open_files[i].open = false;
            return 0;
        }
    }
    return -1;
}

int storage_read_file(uint32_t file_id, void *buffer, uint32_t size)
{
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].id == file_id) {
            open_file_t *file = &g_open_files[i];
            storage_device_t *dev = &g_devices[file->device_id];

            uint32_t bytes_read = 0;
            uint32_t remaining = size;

            if (file->position >= file->entry.size) {
                return 0;  // EOF
            }

            /* Read data blocks */
            uint32_t current_block = file->entry.first_block;
            uint32_t block_offset = file->position % BLOCK_SIZE;
            uint32_t bytes_in_block = BLOCK_SIZE - block_offset;

            while (remaining > 0 && current_block != 0) {
                uint32_t to_read = (remaining < bytes_in_block) ? remaining : bytes_in_block;

                /* Read block */
                uint8_t block_data[BLOCK_SIZE];
                dev->read_block(file->device_id, current_block, block_data);

                /* Copy data */
                memcpy(buffer + bytes_read, block_data + block_offset, to_read);

                bytes_read += to_read;
                remaining -= to_read;
                file->position += to_read;

                /* Move to next block (simplified - no block chaining yet) */
                break;
            }

            return bytes_read;
        }
    }
    return -1;
}

int storage_write_file(uint32_t file_id, const void *buffer, uint32_t size)
{
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].id == file_id) {
            open_file_t *file = &g_open_files[i];
            storage_device_t *dev = &g_devices[file->device_id];

            /* Allocate blocks as needed */
            if (file->entry.first_block == 0) {
                file->entry.first_block = find_free_block();
            }

            /* Write data */
            uint32_t current_block = file->entry.first_block;
            uint32_t block_offset = file->position % BLOCK_SIZE;

            /* For simplicity, write to single block */
            uint8_t block_data[BLOCK_SIZE];
            dev->read_block(file->device_id, current_block, block_data);
            memcpy(block_data + block_offset, buffer, size);
            dev->write_block(file->device_id, current_block, block_data);

            file->position += size;
            if (file->position > file->entry.size) {
                file->entry.size = file->position;
            }

            return size;
        }
    }
    return -1;
}

int storage_seek_file(uint32_t file_id, uint32_t position)
{
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].id == file_id) {
            g_open_files[i].position = position;
            return 0;
        }
    }
    return -1;
}

uint32_t storage_get_file_size(uint32_t file_id)
{
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open && g_open_files[i].id == file_id) {
            return g_open_files[i].entry.size;
        }
    }
    return 0;
}

/* ============================================================
   Directory Operations
   ============================================================ */
int storage_create_directory(const char *path)
{
    uint8_t block_buffer[BLOCK_SIZE];

    /* Simplified - just create a directory entry */
    uint32_t device_id = 0;
    if (!g_devices[device_id].mounted) return -1;

    filesystem_entry_t dir_entry;
    memset(&dir_entry, 0, sizeof(dir_entry));
    strncpy(dir_entry.name, path, sizeof(dir_entry.name) - 1);
    dir_entry.attributes = FS_ATTR_DIRECTORY;
    dir_entry.first_block = find_free_block();
    dir_entry.size = 0;

    /* Write to root directory block */
    storage_device_t *dev = &g_devices[device_id];
    memset(block_buffer, 0, sizeof(block_buffer));
    memcpy(block_buffer, &dir_entry, sizeof(dir_entry));
    dev->write_block(device_id, dev->superblock->root_dir_block, block_buffer);

    return 0;
}

int storage_list_directory(const char *path, filesystem_entry_t *entries, uint32_t max_entries)
{
    uint8_t block_buffer[BLOCK_SIZE];

    uint32_t device_id = 0;
    if (!g_devices[device_id].mounted) return -1;

    storage_device_t *dev = &g_devices[device_id];

    /* Read root directory */
    filesystem_entry_t dir_entry;
    dev->read_block(device_id, dev->superblock->root_dir_block, block_buffer);
    memcpy(&dir_entry, block_buffer, sizeof(dir_entry));

    /* For now, just return the root entry */
    if (max_entries > 0) {
        memcpy(&entries[0], &dir_entry, sizeof(filesystem_entry_t));
        return 1;
    }

    return 0;
}

/* ============================================================
   Storage Statistics
   ============================================================ */
int storage_get_device_info(uint32_t device_id, storage_info_t *info)
{
    if (device_id >= g_device_count || !info) return -1;

    storage_device_t *dev = &g_devices[device_id];
    if (!dev->mounted) return -1;

    info->total_space = dev->total_blocks * dev->block_size;
    info->free_space = dev->superblock->free_blocks * dev->block_size;
    info->used_space = info->total_space - info->free_space;
    info->block_size = dev->block_size;
    strncpy(info->volume_label, dev->superblock->volume_label, sizeof(info->volume_label) - 1);

    return 0;
}

void storage_print_stats(void)
{
    vgacon_print("=== Storage System Stats ===\n");

    for (uint32_t i = 0; i < g_device_count; i++) {
        storage_device_t *dev = &g_devices[i];

        vgacon_print("Device ");
        char id_str[8];
        sprintf(id_str, "%d", i);
        vgacon_print(id_str);
        vgacon_print(": ");
        vgacon_print(dev->name);
        vgacon_print(" - ");

        if (dev->mounted) {
            vgacon_print("MOUNTED\n");
            storage_info_t info;
            storage_get_device_info(i, &info);

            char size_str[32];
            sprintf(size_str, "Total: %d KB, Free: %d KB\n",
                    info.total_space / 1024, info.free_space / 1024);
            vgacon_print(size_str);
        } else {
            vgacon_print("NOT MOUNTED\n");
        }
    }

    /* Count open files */
    int open_count = 0;
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_open_files[i].open) open_count++;
    }

    char file_str[32];
    sprintf(file_str, "Open files: %d/%d\n", open_count, MAX_OPEN_FILES);
    vgacon_print(file_str);

    vgacon_print("===============================\n");
}

/* ============================================================
   Initialization
   ============================================================ */
int storage_init(void)
{
    vgacon_print("Initializing NebulaOS Storage Management System...\n");

    /* Initialize global state */
    memset(g_devices, 0, sizeof(g_devices));
    memset(g_open_files, 0, sizeof(g_open_files));
    memset(g_block_bitmap, 0, sizeof(g_block_bitmap));

    g_device_count = 0;
    g_next_file_id = 1;

    /* Reserve block 0 (superblock) */
    bitmap_set(0);

    vgacon_print("Storage system ready\n");
    vgacon_print("Supports up to ");
    vgacon_print_int(MAX_STORAGE_DEVICES);
    vgacon_print(" devices\n");

    return 0;
}
