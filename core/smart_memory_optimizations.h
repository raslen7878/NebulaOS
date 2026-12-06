/*
 * smart_memory_optimizations.h - Energy-Efficient Smart Memory Optimizations
 *
 * All optimizations are designed to be energy-conscious:
 * - Adaptive power scaling based on workload
 * - Battery-aware prefetch throttling
 * - Cold data compression to save memory bandwidth
 * - Security-aware caching to avoid leaking sensitive data
 */

#ifndef SMART_MEMORY_OPTIMIZATIONS_H
#define SMART_MEMORY_OPTIMIZATIONS_H

#include <stdint.h>
#include <stdbool.h>

/* Forward declaration for circular dependency with smart_memory_system.h */
typedef struct sms_system_t sms_system_t;

/* ===========================
 * Configuration
 * =========================== */
#define SMO_MAX_TEMPORAL_ENTRIES   128
#define SMO_MAX_CORE_PATTERNS      8
#define SMO_COMPRESS_THRESHOLD     50      /* Hot score below this = compress */
#define SMO_ENERGY_SAVE_THRESHOLD  20      /* Battery % to trigger savings */
#define SMO_MAGIC                  0x534D4F50  /* "SMOP" */

/* Power states */
#define SMO_POWER_PERFORMANCE      0
#define SMO_POWER_BALANCED         1
#define SMO_POWER_SAVER            2
#define SMO_POWER_ULTRA_LOW        3

/* ===========================
 * Data Structures
 * =========================== */

/* Temporal pattern entry (time-based access) */
typedef struct {
    uint64_t address;
    uint32_t interval_us;          /* Time between accesses */
    uint32_t variance_us;          /* Variance in timing */
    uint16_t hit_count;
    uint16_t miss_count;
    uint8_t  confidence;           /* 0-100 */
} smo_temporal_entry_t;

/* Per-core access pattern */
typedef struct {
    uint8_t  core_id;
    uint64_t last_access_addr;
    uint32_t access_count;
    uint32_t hot_addresses[16];    /* Most accessed addresses */
    uint8_t  hot_scores[16];       /* Hot score for each */
} smo_core_pattern_t;

/* Compression stats */
typedef struct {
    uint32_t regions_compressed;
    uint32_t bytes_saved;
    uint32_t compression_ratio;    /* 100 = 1x, 200 = 2x, etc. */
} smo_compression_stats_t;

/* Energy management */
typedef struct {
    uint8_t  power_state;          /* Current power state */
    uint8_t  battery_percent;      /* Current battery % */
    uint32_t power_budget_mw;      /* Current power budget */
    uint32_t energy_saved_mj;      /* Total energy saved */
    bool     prefetch_throttled;   /* Prefetch is throttled */
} smo_energy_stats_t;

/* Optimizations control block */
typedef struct {
    uint32_t magic;
    uint16_t version;

    /* Dynamic learning rate */
    uint8_t  current_learning_rate;
    uint8_t  min_learning_rate;
    uint8_t  max_learning_rate;
    uint32_t learning_adjustments;

    /* Temporal pattern detection */
    smo_temporal_entry_t temporal_patterns[SMO_MAX_TEMPORAL_ENTRIES];
    uint32_t temporal_count;
    uint32_t temporal_hits;
    uint32_t temporal_misses;

    /* Multi-core patterns */
    smo_core_pattern_t core_patterns[SMO_MAX_CORE_PATTERNS];
    uint32_t active_cores;

    /* Compression */
    smo_compression_stats_t compression;
    uint32_t cold_regions_compressed;
    uint32_t decompressions;

    /* Energy management */
    smo_energy_stats_t energy;
    uint32_t prefetch_throttle_count;
    uint32_t cache_resizes;

    /* Security */
    uint32_t sensitive_regions_pinned;
    uint32_t secure_evictions;

    /* Adaptive cache */
    uint32_t current_cache_size;
    uint32_t min_cache_size;
    uint32_t max_cache_size;
    uint32_t cache_resize_count;

    /* Statistics */
    uint32_t total_optimizations;
    uint64_t total_energy_saved_us;

    /* Timing */
    uint32_t init_time_us;
    uint32_t last_adjustment_time_us;
} smo_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/**
 * Initialize smart memory optimizations
 * @param ctrl Control block pointer
 * @param sms Smart memory system reference
 * @return 0 on success
 */
int smo_init(smo_control_block_t *ctrl, sms_system_t *sms);

/**
 * Start optimizations
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int smo_start(smo_control_block_t *ctrl);

/**
 * Stop optimizations
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int smo_stop(smo_control_block_t *ctrl);

/**
 * Adjust learning rate based on AI accuracy
 * Energy-efficient: only adjusts when needed
 * @param ctrl Control block pointer
 * @param accuracy Current AI accuracy (0-100)
 */
void smo_adjust_learning_rate(smo_control_block_t *ctrl, uint32_t accuracy);

/**
 * Record temporal access pattern
 * Energy-efficient: batch updates
 * @param ctrl Control block pointer
 * @param addr Accessed address
 * @param timestamp Access timestamp
 */
void smo_record_temporal(smo_control_block_t *ctrl, uint64_t addr, uint32_t timestamp);

/**
 * Predict next access based on temporal patterns
 * @param ctrl Control block pointer
 * @param current_time Current timestamp
 * @return Predicted address or 0
 */
uint64_t smo_predict_temporal(smo_control_block_t *ctrl, uint32_t current_time);

/**
 * Record per-core access pattern
 * Energy-efficient: only record hot accesses
 * @param ctrl Control block pointer
 * @param core_id CPU core ID
 * @param addr Accessed address
 */
void smo_record_core_access(smo_control_block_t *ctrl, uint8_t core_id, uint64_t addr);

/**
 * Get hot addresses for a core
 * @param ctrl Control block pointer
 * @param core_id CPU core ID
 * @param out Output array
 * @param max_out Maximum entries
 * @return Number of hot addresses
 */
int smo_get_core_hot_addresses(smo_control_block_t *ctrl, uint8_t core_id, uint64_t *out, uint32_t max_out);

/**
 * Compress cold data regions
 * Energy-efficient: only compress when it saves power
 * @param ctrl Control block pointer
 * @param addr Region address
 * @param size Region size
 * @return 0 on success
 */
int smo_compress_cold_region(smo_control_block_t *ctrl, uint64_t addr, uint32_t size);

/**
 * Decompress region on access
 * @param ctrl Control block pointer
 * @param addr Region address
 * @return 0 on success
 */
int smo_decompress_region(smo_control_block_t *ctrl, uint64_t addr);

/**
 * Check if region is compressed
 * @param ctrl Control block pointer
 * @param addr Region address
 * @return true if compressed
 */
bool smo_is_region_compressed(smo_control_block_t *ctrl, uint64_t addr);

/**
 * Update energy state and adjust power management
 * Energy-efficient: the core optimization
 * @param ctrl Control block pointer
 * @param battery_percent Current battery %
 * @param workload Current workload level (0-100)
 */
void smo_update_energy_state(smo_control_block_t *ctrl, uint8_t battery_percent, uint8_t workload);

/**
 * Check if prefetch should be throttled
 * @param ctrl Control block pointer
 * @return true if prefetch should be skipped
 */
bool smo_should_throttle_prefetch(smo_control_block_t *ctrl);

/**
 * Pin sensitive memory region (don't cache)
 * @param ctrl Control block pointer
 * @param addr Region address
 * @param size Region size
 * @return 0 on success
 */
int smo_pin_sensitive_region(smo_control_block_t *ctrl, uint64_t addr, uint32_t size);

/**
 * Securely evict cache entry (zero memory)
 * @param ctrl Control block pointer
 * @param addr Cache entry address
 * @return 0 on success
 */
int smo_secure_evict(smo_control_block_t *ctrl, uint64_t addr);

/**
 * Adjust cache size based on workload
 * Energy-efficient: shrink cache during light workloads
 * @param ctrl Control block pointer
 * @param workload Current workload level (0-100)
 * @return 0 on success
 */
int smo_adjust_cache_size(smo_control_block_t *ctrl, uint8_t workload);

/**
 * Get current power state
 * @param ctrl Control block pointer
 * @return Power state (0=performance, 1=balanced, 2=saver, 3=ultra-low)
 */
uint8_t smo_get_power_state(smo_control_block_t *ctrl);

/**
 * Calculate total energy savings
 * @param ctrl Control block pointer
 * @return Energy saved in microseconds equivalent
 */
uint64_t smo_get_energy_savings(smo_control_block_t *ctrl);

/**
 * Print optimization statistics
 * @param ctrl Control block pointer
 */
void smo_print_stats(const smo_control_block_t *ctrl);

#endif /* SMART_MEMORY_OPTIMIZATIONS_H */
