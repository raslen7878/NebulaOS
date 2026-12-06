/*
 * NebulaOS RAM Disk Driver
 *
 * Simple RAM-based block device for testing the storage system
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"
#include "../include/ramdisk.h"
#include "../include/storage.h"

/* RAM disk configuration */
#define RAMDISK_SIZE_MB 4
#define RAMDISK_BLOCK_SIZE 512
#define RAMDISK_TOTAL_BLOCKS ((RAMDISK_SIZE_MB * 1024 * 1024) / RAMDISK_BLOCK_SIZE)

/* RAM disk storage */
static uint8_t g_ramdisk_data[RAMDISK_SIZE_MB * 1024 * 1024];
static bool g_ramdisk_initialized = false;

/* ============================================================
   RAM Disk Block Operations
   ============================================================ */
static void ramdisk_read_block(uint32_t device_id, uint32_t block_num, void *buffer)
{
    if (!g_ramdisk_initialized || block_num >= RAMDISK_TOTAL_BLOCKS) {
        memset(buffer, 0, RAMDISK_BLOCK_SIZE);
        return;
    }

    uint32_t offset = block_num * RAMDISK_BLOCK_SIZE;
    memcpy(buffer, g_ramdisk_data + offset, RAMDISK_BLOCK_SIZE);
}

static void ramdisk_write_block(uint32_t device_id, uint32_t block_num, void *buffer)
{
    if (!g_ramdisk_initialized || block_num >= RAMDISK_TOTAL_BLOCKS) {
        return;
    }

    uint32_t offset = block_num * RAMDISK_BLOCK_SIZE;
    memcpy(g_ramdisk_data + offset, buffer, RAMDISK_BLOCK_SIZE);
}

/* ============================================================
   RAM Disk Management
   ============================================================ */
int ramdisk_init(void)
{
    vgacon_print("Initializing RAM Disk (");
    vgacon_print_int(RAMDISK_SIZE_MB);
    vgacon_print("MB)...\n");

    /* Initialize RAM disk memory */
    memset(g_ramdisk_data, 0, sizeof(g_ramdisk_data));
    g_ramdisk_initialized = true;

    /* Register with storage system */
    int device_id = storage_register_device("ramdisk0", RAMDISK_TOTAL_BLOCKS,
                                          ramdisk_read_block, ramdisk_write_block);

    if (device_id >= 0) {
        vgacon_print("RAM Disk registered as device ");
        vgacon_print_int(device_id);
        vgacon_print("\n");

        /* Format the RAM disk */
        storage_format_device(device_id, "NebulaRAM");

        /* Mount it */
        storage_mount_device(device_id);

        return device_id;
    }

    vgacon_print("Failed to register RAM disk\n");
    return -1;
}

int ramdisk_format(void)
{
    if (!g_ramdisk_initialized) return -1;

    memset(g_ramdisk_data, 0, sizeof(g_ramdisk_data));

    /* Re-register and format */
    storage_unregister_device(0);  // Assuming device 0
    int device_id = storage_register_device("ramdisk0", RAMDISK_TOTAL_BLOCKS,
                                          ramdisk_read_block, ramdisk_write_block);

    if (device_id >= 0) {
        storage_format_device(device_id, "NebulaRAM");
        storage_mount_device(device_id);
    }

    return device_id;
}

uint32_t ramdisk_get_size(void)
{
    return RAMDISK_SIZE_MB * 1024 * 1024;
}

uint32_t ramdisk_get_block_size(void)
{
    return RAMDISK_BLOCK_SIZE;
}

uint32_t ramdisk_get_total_blocks(void)
{
    return RAMDISK_TOTAL_BLOCKS;
}

/* ============================================================
   RAM Disk Testing Functions
   ============================================================ */
int ramdisk_test_basic(void)
{
    vgacon_print("Testing RAM Disk basic operations...\n");

    /* Create a test file */
    int file_id = storage_open_file("test.txt", FS_MODE_WRITE | FS_MODE_CREATE);
    if (file_id < 0) {
        vgacon_print("Failed to create test file\n");
        return -1;
    }

    /* Write some data */
    const char *test_data = "Hello, NebulaOS Storage System!";
    int written = storage_write_file(file_id, test_data, strlen(test_data));
    if (written != (int)strlen(test_data)) {
        vgacon_print("Failed to write data\n");
        storage_close_file(file_id);
        return -1;
    }

    /* Close and reopen for reading */
    storage_close_file(file_id);
    file_id = storage_open_file("test.txt", FS_MODE_READ);
    if (file_id < 0) {
        vgacon_print("Failed to reopen test file\n");
        return -1;
    }

    /* Read data back */
    char read_buffer[64];
    memset(read_buffer, 0, sizeof(read_buffer));
    int read_bytes = storage_read_file(file_id, read_buffer, sizeof(read_buffer));

    if (read_bytes != (int)strlen(test_data) || strcmp(read_buffer, test_data) != 0) {
        vgacon_print("Data mismatch!\n");
        vgacon_print("Expected: ");
        vgacon_print(test_data);
        vgacon_print("\nGot: ");
        vgacon_print(read_buffer);
        vgacon_print("\n");
        storage_close_file(file_id);
        return -1;
    }

    storage_close_file(file_id);

    vgacon_print("RAM Disk test passed!\n");
    return 0;
}

int ramdisk_test_stress(void)
{
    vgacon_print("Testing RAM Disk stress operations...\n");

    /* Create multiple files */
    const int num_files = 10;
    int file_ids[num_files];
    char filename[32];

    for (int i = 0; i < num_files; i++) {
        sprintf(filename, "stress%d.dat", i);
        file_ids[i] = storage_open_file(filename, FS_MODE_WRITE | FS_MODE_CREATE);
        if (file_ids[i] < 0) {
            vgacon_print("Failed to create stress file ");
            vgacon_print_int(i);
            vgacon_print("\n");
            return -1;
        }

        /* Write some data */
        char data[100];
        memset(data, 'A' + i, sizeof(data));
        storage_write_file(file_ids[i], data, sizeof(data));
        storage_close_file(file_ids[i]);
    }

    /* Read them back */
    for (int i = 0; i < num_files; i++) {
        sprintf(filename, "stress%d.dat", i);
        int file_id = storage_open_file(filename, FS_MODE_READ);
        if (file_id < 0) {
            vgacon_print("Failed to open stress file for reading\n");
            return -1;
        }

        char data[100];
        storage_read_file(file_id, data, sizeof(data));
        storage_close_file(file_id);

        /* Verify data */
        for (int j = 0; j < sizeof(data); j++) {
            if (data[j] != (char)('A' + i)) {
                vgacon_print("Data corruption in stress test\n");
                return -1;
            }
        }
    }

    vgacon_print("RAM Disk stress test passed!\n");
    return 0;
}
