/*
 * self_healing.h - Ultimate Self-Healing Security Layer
 * 
 * Revolutionary: Monitors and REBUILDS all other security layers!
 * If ANY layer is compromised, this layer reconstructs it from scratch
 * Also randomizes real hardware addresses to prevent targeted attacks
 * 
 * Features:
 * - Continuous monitoring of all 9 security layers
 * - Automatic rebuild of compromised layers
 * - Address randomization for firmware components
 * - Hardware remapping (changes real addresses)
 * - Firmware checksum regeneration
 * - Layer isolation and quarantine
 */

#ifndef HWTBL_SELF_HEALING_H
#define HWTBL_SELF_HEALING_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define SH_MAGIC                0x53484541  /* "SHEA" */
#define SH_MAX_LAYERS           9
#define SH_MAX_REBUILD_ATTEMPTS 3
#define SH_ADDR_RANDOMIZE_SIZE  4096      /* Page size for randomization */

/* ===========================
 * Layer Status
 * =========================== */
typedef enum {
    SH_LAYER_HEALTHY = 0,       /* Layer is intact */
    SH_LAYER_SUSPECT = 1,       /* Layer might be compromised */
    SH_LAYER_COMPROMISED = 2,   /* Layer IS compromised */
    SH_LAYER_REBUILDING = 3,    /* Layer is being rebuilt */
    SH_LAYER_QUARANTINED = 4,   /* Layer is isolated */
    SH_LAYER_REBUILT = 5        /* Layer was rebuilt successfully */
} sh_layer_status_t;

/* ===========================
 * Security Layer Descriptor
 * =========================== */
typedef struct {
    uint8_t  layer_id;
    char     name[32];
    uint32_t original_hash;
    uint32_t current_hash;
    uint8_t  status;            /* sh_layer_status_t */
    uint32_t base_addr;
    uint32_t size_bytes;
    uint32_t random_offset;    /* Current random offset */
    uint32_t rebuild_count;
    uint32_t compromise_count;
    uint32_t last_check_time_ms;
    uint32_t last_rebuild_time_ms;
    bool     needs_rebuild;
    bool     is_quarantined;
} __attribute__((packed)) sh_layer_descriptor_t;

/* ===========================
 * Address Randomization Table
 * =========================== */
#define SH_MAX_MAPPED_REGIONS   32

typedef struct {
    uint32_t original_addr;
    uint32_t current_addr;
    uint32_t size_bytes;
    uint32_t page_table_entry;
    bool     active;
    uint8_t  reserved[3];
} __attribute__((packed)) sh_addr_mapping_t;

/* ===========================
 * Self-Healing Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Layer monitoring */
    sh_layer_descriptor_t layers[SH_MAX_LAYERS];
    uint32_t layer_count;
    uint32_t healthy_layers;
    uint32_t compromised_layers;
    
    /* Address randomization */
    sh_addr_mapping_t addr_mappings[SH_MAX_MAPPED_REGIONS];
    uint32_t mapping_count;
    uint32_t random_seed;
    uint32_t last_randomization_time_ms;
    
    /* Rebuild statistics */
    uint32_t total_rebuilds;
    uint32_t successful_rebuilds;
    uint32_t failed_rebuilds;
    uint32_t total_compromises_detected;
    
    /* Status */
    bool     healing_active;
    bool     randomization_active;
    uint32_t uptime_ms;
    uint32_t last_heal_time_ms;
    
    /* Quarantine area */
    uint32_t quarantine_base_addr;
    uint32_t quarantine_size;
    uint32_t quarantined_layers;
    
    uint32_t reserved[16];
} __attribute__((packed)) sh_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize self-healing system */
int self_healing_init(sh_control_block_t *ctrl);

/* Start monitoring all layers */
int self_healing_start_monitoring(sh_control_block_t *ctrl);

/* Check integrity of a specific layer */
sh_layer_status_t self_healing_check_layer(sh_control_block_t *ctrl, uint8_t layer_id);

/* Check integrity of ALL layers */
int self_healing_check_all_layers(sh_control_block_t *ctrl);

/* Rebuild a compromised layer */
int self_healing_rebuild_layer(sh_control_block_t *ctrl, uint8_t layer_id);

/* Rebuild ALL compromised layers */
int self_healing_rebuild_all(sh_control_block_t *ctrl);

/* Quarantine a layer (isolate it) */
int self_healing_quarantine_layer(sh_control_block_t *ctrl, uint8_t layer_id);

/* Restore a layer from quarantine */
int self_healing_restore_layer(sh_control_block_t *ctrl, uint8_t layer_id);

/* Randomize firmware addresses */
int self_healing_randomize_addresses(sh_control_block_t *ctrl);

/* Remap hardware addresses (changes real addresses) */
int self_healing_remap_hardware(sh_control_block_t *ctrl);

/* Get layer status */
sh_layer_status_t self_healing_get_layer_status(const sh_control_block_t *ctrl, 
                                                  uint8_t layer_id);

/* Get overall system health */
bool self_healing_is_system_healthy(const sh_control_block_t *ctrl);

/* Get statistics */
int self_healing_get_stats(const sh_control_block_t *ctrl,
                            uint32_t *total_rebuilds,
                            uint32_t *successful,
                            uint32_t *failed,
                            uint32_t *compromises);

/* Print diagnostics */
void self_healing_print_status(const sh_control_block_t *ctrl);

/* Emergency: Rebuild entire system from scratch */
int self_healing_emergency_rebuild_all(sh_control_block_t *ctrl);

#endif /* HWTBL_SELF_HEALING_H */
