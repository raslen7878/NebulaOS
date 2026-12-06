/*
 * NebulaOS Null File Loader
 * Loads and decrypts .null executable files from network
 */

#ifndef NULL_LOADER_H
#define NULL_LOADER_H

#include <stdint.h>
#include <stddef.h>

// Null file header structure
typedef struct {
    uint32_t magic;        // 'NULL' magic number
    uint32_t version;      // Version
    uint32_t code_size;    // Size of code to load
    uint32_t code_offset;  // Offset in file
    uint8_t checksum[16];  // SHA-256 checksum
    char network_url[256]; // Network URL to fetch code from
} null_header_t;

// Function prototypes
int null_loader_init(void);
int null_load_file(const char* filename);
int null_decrypt_code(uint8_t* encrypted_code, size_t size, uint8_t* decrypted_code);
void* null_execute_code(uint8_t* code, size_t size);

#endif