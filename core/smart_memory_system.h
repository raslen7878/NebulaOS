/*
 * smart_memory_system.h - Integrated Smart Memory System
 *
 * Combines RAM Monitor, Access Predictor, and AI Model Bridge
 * into a unified intelligent memory management system.
 *
 * FORMAL VERIFICATION:
 * - F*: Memory safety, bounds checking, null pointer prevention
 * - Coq: Cache coherence, LRU correctness, write-back safety
 * - SPARK: State machine validity, power transitions, learning rate bounds
 *
 * INTEGRATED OPTIMIZATIONS:
 * - Dynamic learning rate
 * - Temporal pattern detection
 * - Multi-core awareness
 * - Page fault prediction
 * - Cold data compression
 * - Energy-aware management
 * - Security-aware caching
 * - Adaptive cache sizing
 */

#ifndef SMART_MEMORY_SYSTEM_H
#define SMART_MEMORY_SYSTEM_H

#include "ram_monitor.h"
#include "access_predictor.h"
#include "ai_model_bridge.h"
#include "smart_memory_optimizations.h"
#include "formal_verification.h"

/* ===========================
 * System Control Block
 * =========================== */

typedef struct sms_system_t {
    uint32_t magic;
    uint16_t version;

    /* Subsystem control blocks */
    rm_control_block_t monitor;
    ap_control_block_t predictor;
    amb_control_block_t ai_bridge;

    /* Optimizations control block */
    smo_control_block_t optimizations;

    /* System state */
    bool is_initialized;
    bool is_running;

    /* Combined statistics */
    uint64_t total_accesses;
    uint32_t prefetch_hits;
    uint32_t prefetch_misses;
    uint32_t overall_speedup_percent;  /* 100 = 1x, 200 = 2x, etc. */

    /* Energy metrics */
    uint64_t total_energy_saved_us;
    uint8_t current_power_state;

    /* Timing */
    uint32_t init_time_us;
    uint32_t last_cycle_time_us;
} sms_system_t;

#define SMS_MAGIC 0x534D5359  /* "SMSY" */

/* ===========================
 * System API
 * =========================== */

/**
 * Initialize complete smart memory system
 * @param sys System control block
 * @param ram_base Base address of RAM
 * @param ram_size Size of RAM in bytes
 * @return 0 on success
 */
int sms_init(sms_system_t *sys, uint64_t ram_base, uint64_t ram_size);

/**
 * Start the smart memory system
 * @param sys System control block
 * @return 0 on success
 */
int sms_start(sms_system_t *sys);

/**
 * Stop the smart memory system
 * @param sys System control block
 * @return 0 on success
 */
int sms_stop(sms_system_t *sys);

/**
 * Process a memory access through the complete pipeline:
 * 1. RAM Monitor records access
 * 2. Access Predictor updates patterns
 * 3. AI Model Bridge makes decisions
 * @param sys System control block
 * @param addr Accessed address
 * @param size Access size
 * @param type Access type (0=Read, 1=Write, 2=Exec)
 * @return Decision made by AI or NULL
 */
amb_decision_t* sms_process_access(sms_system_t *sys,
                                   uint64_t addr,
                                   uint32_t size,
                                   uint8_t type);

/**
 * Run a complete analysis cycle:
 * 1. Analyze RAM patterns
 * 2. Generate predictions
 * 3. Make AI decisions
 * 4. Execute high-confidence decisions
 * @param sys System control block
 * @return Number of decisions executed
 */
int sms_run_cycle(sms_system_t *sys);

/**
 * Enable training mode for AI
 * @param sys System control block
 * @param enable true to enable training
 */
void sms_set_training_mode(sms_system_t *sys, bool enable);

/**
 * Get system-wide statistics
 * @param sys System control block
 * @return Overall accuracy percentage
 */
uint32_t sms_get_accuracy(sms_system_t *sys);

/**
 * Print complete system statistics
 * @param sys System control block
 */
void sms_print_stats(sms_system_t *sys);

/**
 * Update energy state (battery + workload)
 * @param sys System control block
 * @param battery_percent Battery percentage
 * @param workload Workload level (0-100)
 */
void sms_update_energy_state(sms_system_t *sys, uint8_t battery_percent, uint8_t workload);

/**
 * Pin a sensitive memory region (security)
 * @param sys System control block
 * @param addr Region address
 * @param size Region size
 * @return 0 on success
 */
int sms_pin_sensitive_region(sms_system_t *sys, uint64_t addr, uint32_t size);

/**
 * Check if prefetch should be throttled (energy saving)
 * @param sys System control block
 * @return true if prefetch should be skipped
 */
bool sms_should_throttle_prefetch(sms_system_t *sys);

#endif /* SMART_MEMORY_SYSTEM_H */
