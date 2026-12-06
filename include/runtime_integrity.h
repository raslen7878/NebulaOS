/*
 * runtime_integrity.h - Runtime Integrity Monitoring System
 * 
 * Revolutionary: Continuous verification of running code
 * Detects ANY modification to firmware in real-time
 * 
 * Features:
 * - Periodic code hash verification
 * - Memory page integrity checking
 * - Stack canary monitoring
 * - Control Flow Integrity (CFI)
 * - Self-healing on detection
 */

#ifndef HWTBL_RUNTIME_INTEGRITY_H
#define HWTBL_RUNTIME_INTEGRITY_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define RI_MAGIC                0x52494E54  /* "RINT" */
#define RI_MAX_REGIONS          32
#define RI_MAX_CODE_SECTIONS    64
#define RI_CHECK_INTERVAL_MS    1000      /* Check every second */
#define RI_HASH_SIZE            32        /* SHA-256 */

/* ===========================
 * Region Types
 * =========================== */
typedef enum {
    RI_REGION_CODE = 0,       /* Executable code */
    RI_REGION_DATA = 1,       /* Read-only data */
    RI_REGION_RODATA = 2,     /* Read-only sections */
    RI_REGION_VECTORS = 3,    /* Interrupt vectors */
    RI_REGION_TABLES = 4      /* Configuration tables */
} ri_region_type_t;

/* ===========================
 * Region Descriptor
 * =========================== */
typedef struct {
    uint32_t start_addr;
    uint32_t size_bytes;
    uint8_t  type;            /* ri_region_type_t */
    uint8_t  priority;        /* 0-255 (255 = critical) */
    uint16_t reserved;
    uint8_t  expected_hash[RI_HASH_SIZE];
    uint8_t  current_hash[RI_HASH_SIZE];
    uint32_t last_check_time_ms;
    uint32_t check_count;
    uint32_t fail_count;
    bool     verified;
} __attribute__((packed)) ri_region_t;

/* ===========================
 * Stack Canary
 * =========================== */
typedef struct {
    uint32_t canary_value;
    uint32_t* stack_top;
    uint32_t* stack_bottom;
    uint32_t corrupted_count;
    uint32_t last_check_time_ms;
} __attribute__((packed)) ri_stack_canary_t;

/* ===========================
 * Control Flow Integrity
 * =========================== */
#define RI_MAX_CFI_TARGETS      128

typedef struct {
    uint32_t target_addr;
    uint32_t expected_hash;
    uint32_t call_count;
    uint32_t violation_count;
    bool     valid;
} __attribute__((packed)) ri_cfi_target_t;

/* ===========================
 * Runtime Integrity Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Monitored regions */
    ri_region_t regions[RI_MAX_REGIONS];
    uint32_t region_count;
    
    /* Stack canaries */
    ri_stack_canary_t stack_canary;
    
    /* Control Flow Integrity */
    ri_cfi_target_t cfi_targets[RI_MAX_CFI_TARGETS];
    uint32_t cfi_count;
    uint32_t cfi_violations;
    
    /* Statistics */
    uint32_t total_checks;
    uint32_t total_failures;
    uint32_t last_check_time_ms;
    uint32_t uptime_ms;
    
    /* Status */
    bool     integrity_ok;
    bool     self_heal_triggered;
    uint32_t self_heal_count;
    
    /* Emergency response */
    uint32_t consecutive_failures;
    bool     lockdown_active;
    
    uint32_t reserved[16];
} __attribute__((packed)) ri_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize runtime integrity monitor */
int runtime_integrity_init(ri_control_block_t *ctrl);

/* Add a memory region to monitor */
int runtime_integrity_add_region(ri_control_block_t *ctrl,
                                  uint32_t addr,
                                  uint32_t size,
                                  ri_region_type_t type,
                                  uint8_t priority);

/* Compute hash of a region */
int runtime_integrity_hash_region(ri_control_block_t *ctrl, uint32_t region_idx);

/* Verify a single region */
bool runtime_integrity_verify_region(ri_control_block_t *ctrl, uint32_t region_idx);

/* Verify ALL regions */
bool runtime_integrity_verify_all(ri_control_block_t *ctrl);

/* Initialize stack canary */
int runtime_integrity_init_canary(ri_control_block_t *ctrl,
                                   uint32_t* stack_top,
                                   uint32_t* stack_bottom);

/* Check stack canary */
bool runtime_integrity_check_canary(ri_control_block_t *ctrl);

/* Add CFI target */
int runtime_integrity_add_cfi_target(ri_control_block_t *ctrl,
                                      uint32_t addr);

/* Verify CFI target */
bool runtime_integrity_verify_cfi(ri_control_block_t *ctrl, uint32_t target_idx);

/* Self-healing: restore corrupted region from backup */
int runtime_integrity_self_heal(ri_control_block_t *ctrl, uint32_t region_idx);

/* Emergency lockdown */
int runtime_integrity_lockdown(ri_control_block_t *ctrl);

/* Get integrity status */
bool runtime_integrity_is_ok(const ri_control_block_t *ctrl);

/* Print diagnostics */
void runtime_integrity_print_status(const ri_control_block_t *ctrl);

#endif /* HWTBL_RUNTIME_INTEGRITY_H */
