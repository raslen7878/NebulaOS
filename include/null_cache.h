/*
 * Null File Cache System
 */

#ifndef NULL_CACHE_H
#define NULL_CACHE_H

#include <stdint.h>
#include <stddef.h>

#define NULL_CACHE_ENTRIES 16
#define NULL_CACHE_SIZE (4 * 1024 * 1024)  // 4MB cache

// Cache entry
typedef struct {
    char url[256];
    uint8_t* data;
    size_t size;
    uint32_t timestamp;
    uint32_t hits;
} cache_entry_t;

// Function prototypes
int null_cache_init(void);
cache_entry_t* null_cache_lookup(const char* url);
int null_cache_store(const char* url, uint8_t* data, size_t size);
void null_cache_clear(void);
void null_cache_cleanup(void);

#endif