/*
 * anti_tamper.h - Anti-Tamper & Memory Encryption System
 * 
 * Revolutionary: Physical tamper detection and memory encryption
 * Prevents ALL physical attacks on the device
 * 
 * Features:
 * - Physical tamper detection (case open, probing, etc.)
 * - Automatic secure wipe on tamper detection
 * - RAM encryption (prevents cold boot attacks)
 * - Secure debug lock (JTAG/SWD disabled)
 * - Voltage/clock anomaly detection
 */

#ifndef HWTBL_ANTI_TAMPER_H
#define HWTBL_ANTI_TAMPER_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define AT_MAGIC                0x41544150  /* "ATAP" */
#define AT_MAX_SENSORS          16
#define AT_WIPE_PATTERN         0xDEADBEEF
#define AT_ENCRY_KEY_SIZE       32        /* AES-256 */
#define AT_ENCRY_BLOCK_SIZE     16        /* AES block */

/* ===========================
 * Tamper Detection Types
 * =========================== */
typedef enum {
    AT_TAMPER_CASE_OPEN = 0,    /* Case opened */
    AT_TAMPER_PROBE_DETECT = 1, /* Probe detected on PCB */
    AT_TAMPER_VOLTAGE = 2,      /* Voltage anomaly */
    AT_TAMPER_CLOCK = 3,        /* Clock glitching */
    AT_TAMPER_TEMP = 4,         /* Temperature anomaly */
    AT_TAMPER_JTAG = 5,         /* JTAG/SWD access attempt */
    AT_TAMPER_FLASH = 6,        /* Unauthorized flash access */
    AT_TAMPER_RAM = 7           /* RAM remanence attack */
} at_tamper_type_t;

/* ===========================
 * Tamper Sensor
 * =========================== */
typedef struct {
    uint8_t  type;              /* at_tamper_type_t */
    uint8_t  active;            /* Sensor is active */
    uint16_t sensitivity;       /* 0-100% */
    uint32_t trigger_count;
    uint32_t last_trigger_time_ms;
    bool     triggered;
} __attribute__((packed)) at_tamper_sensor_t;

/* ===========================
 * Encryption Context
 * =========================== */
typedef struct {
    uint8_t  key[AT_ENCRY_KEY_SIZE];
    uint8_t  iv[AT_ENCRY_BLOCK_SIZE];
    uint32_t encrypted_pages;
    uint32_t decrypt_count;
    uint32_t encrypt_count;
    uint64_t total_bytes_encrypted;
} __attribute__((packed)) at_encryption_ctx_t;

/* ===========================
 * Secure Debug Lock
 * =========================== */
typedef struct {
    bool     jtag_locked;
    bool     swd_locked;
    bool     uart_restricted;
    uint32_t lock_timestamp_ms;
    uint32_t unlock_attempts;
    uint8_t  unlock_key_hash[32];
} __attribute__((packed)) at_debug_lock_t;

/* ===========================
 * Anti-Tamper Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Tamper sensors */
    at_tamper_sensor_t sensors[AT_MAX_SENSORS];
    uint32_t sensor_count;
    uint32_t total_tamper_events;
    
    /* Encryption */
    at_encryption_ctx_t encryption;
    
    /* Debug lock */
    at_debug_lock_t debug_lock;
    
    /* Secure wipe */
    bool     wipe_pending;
    bool     wipe_in_progress;
    uint32_t wipe_start_time_ms;
    uint32_t pages_wiped;
    uint32_t total_pages;
    
    /* Status */
    bool     tamper_detected;
    at_tamper_type_t last_tamper_type;
    uint32_t last_tamper_time_ms;
    
    /* Voltage/Clock monitoring */
    uint16_t voltage_min_mv;
    uint16_t voltage_max_mv;
    uint32_t clock_freq_hz;
    bool     voltage_ok;
    bool     clock_ok;
    
    /* Statistics */
    uint32_t uptime_ms;
    uint32_t check_count;
    uint32_t false_positive_count;
    
    uint32_t reserved[16];
} __attribute__((packed)) at_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize anti-tamper system */
int anti_tamper_init(at_control_block_t *ctrl);

/* Add a tamper sensor */
int anti_tamper_add_sensor(at_control_block_t *ctrl,
                            at_tamper_type_t type,
                            uint8_t sensitivity);

/* Check all tamper sensors */
bool anti_tamper_check_all(at_control_block_t *ctrl);

/* Check voltage integrity */
bool anti_tamper_check_voltage(at_control_block_t *ctrl);

/* Check clock integrity */
bool anti_tamper_check_clock(at_control_block_t *ctrl);

/* Initialize RAM encryption */
int anti_tamper_init_encryption(at_control_block_t *ctrl);

/* Encrypt a memory page */
int anti_tamper_encrypt_page(at_control_block_t *ctrl,
                              uint32_t page_addr,
                              uint32_t size);

/* Decrypt a memory page */
int anti_tamper_decrypt_page(at_control_block_t *ctrl,
                              uint32_t page_addr,
                              uint32_t size);

/* Lock debug interfaces */
int anti_tamper_lock_debug(at_control_block_t *ctrl);

/* Attempt to unlock debug (requires authentication) */
int anti_tamper_unlock_debug(at_control_block_t *ctrl,
                              const uint8_t *key,
                              uint32_t key_len);

/* Trigger secure wipe */
int anti_tamper_trigger_wipe(at_control_block_t *ctrl);

/* Perform secure wipe (overwrite with random data) */
int anti_tamper_perform_wipe(at_control_block_t *ctrl);

/* Get tamper status */
bool anti_tamper_is_safe(const at_control_block_t *ctrl);

/* Get last tamper event */
at_tamper_type_t anti_tamper_get_last_tamper(const at_control_block_t *ctrl);

/* Print diagnostics */
void anti_tamper_print_status(const at_control_block_t *ctrl);

#endif /* HWTBL_ANTI_TAMPER_H */
