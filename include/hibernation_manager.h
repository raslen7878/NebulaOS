#ifndef __HIBERNATION_MANAGER_H__
#define __HIBERNATION_MANAGER_H__

#include <types.h>

#define HIBERNATION_FILE "/hibernation.img"
#define MAX_HIBERNATION_SIZE (4 * 1024 * 1024)  /* 4 MB max for early boot */
#define HIBERNATION_MAGIC 0x48494245              /* "HIBE" */
#define HIBERNATION_VERSION 1

/* Hibernation image header */
typedef struct {
    uint32_t magic;                 /* Magic number for verification */
    uint32_t version;               /* Hibernation image version */
    uint32_t timestamp;             /* Creation timestamp */
    uint64_t image_size;            /* Total image size */
    uint32_t memory_pages;          /* Number of memory pages saved */
    uint32_t checksum;              /* CRC32 checksum */
    uint8_t compression;            /* Compression enabled */
    uint8_t encryption;             /* Encryption enabled */
    uint32_t reserved[6];           /* Reserved for future use */
} hibernation_header_t;

/* Hibernation state for power modes */
typedef struct {
    uint32_t cpu_frequency;
    uint32_t memory_frequency;
    uint32_t active_cores;
    uint64_t timestamp;
    uint32_t process_count;
    uint32_t cache_state;
} hibernation_state_t;

/* Function declarations */
int hibernation_init(void);
int hibernation_prepare(void);
int hibernation_suspend(void);
int hibernation_resume(void);

/* State management */
int hibernation_save_state(hibernation_state_t *state);
int hibernation_restore_state(hibernation_state_t *state);

/* Memory operations */
uint32_t hibernation_get_memory_pages(void);
int hibernation_compress_memory(uint8_t *buffer, uint32_t size);
int hibernation_decompress_memory(uint8_t *buffer, uint32_t size);

/* Encryption operations */
int hibernation_encrypt_image(void);
int hibernation_decrypt_image(void);

/* Verification */
int hibernation_verify_image(void);
uint32_t hibernation_calculate_checksum(void);
int hibernation_check_integrity(void);

/* File operations */
uint64_t hibernation_get_image_size(void);
int hibernation_image_exists(void);
int hibernation_cleanup_image(void);

/* Status and monitoring */
typedef struct {
    uint8_t hibernation_available;
    uint8_t image_valid;
    uint64_t image_size;
    uint32_t last_hibernation_time;
    uint32_t successful_resumes;
    uint32_t failed_resumes;
} hibernation_status_t;

hibernation_status_t hibernation_get_status(void);
void hibernation_dump_stats(void);

#endif /* __HIBERNATION_MANAGER_H__ */
