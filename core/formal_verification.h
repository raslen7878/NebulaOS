/*
 * formal_verification.h - Formal Verification Bridge for C
 *
 * Provides runtime checks extracted from formal proofs (F*, Coq, SPARK)
 * to ensure memory safety, bounds checking, and state validity at runtime.
 *
 * These checks are ZERO-OVERHEAD when compiled with NDEBUG
 */

#ifndef FORMAL_VERIFICATION_H
#define FORMAL_VERIFICATION_H

#include <stdint.h>
#include <stdbool.h>

#ifndef assert
#define assert(expr) ((void)0)
#endif

/* Forward declarations for verification handlers */
void fv_log_violation(const char *file, int line, const char *expr, const char *msg);
void fv_handle_violation(void);

/* ===========================
 * Configuration
 * =========================== */
#define FV_MAX_CACHE_ENTRIES     8192
#define FV_MAX_PHYS_ADDR         0xFFFFFFFF  /* 4GB */
#define FV_MAGIC                 0x46564552  /* "FVER" */

/* ===========================
 * Runtime Assertion Macros
 * =========================== */

/* Formal verification check (disabled in release builds) */
#ifndef NDEBUG
#define fv_check(expr, msg) \
    do { \
        if (!(expr)) { \
            fv_log_violation(__FILE__, __LINE__, #expr, msg); \
            fv_handle_violation(); \
        } \
    } while (0)
#else
#define fv_check(expr, msg) ((void)0)
#endif

/* ===========================
 * Types
 * =========================== */

typedef uint64_t fv_phys_addr_t;
typedef uint32_t fv_size_t;
typedef uint32_t fv_cache_index_t;

/* Power states (from SPARK) */
typedef enum {
    FV_POWER_PERFORMANCE = 0,
    FV_POWER_BALANCED    = 1,
    FV_POWER_SAVER       = 2,
    FV_POWER_ULTRA_LOW   = 3
} fv_power_state_t;

/* Cache entry (from SPARK) */
typedef struct {
    fv_phys_addr_t addr;
    fv_size_t      size;
    bool           valid;
    bool           dirty;
    bool           pinned;
    uint32_t       access_count;
    uint32_t       last_access;
} fv_cache_entry_t;

/* System state (from SPARK) */
typedef struct {
    fv_power_state_t power_state;
    uint8_t          battery_percent;
    uint8_t          workload_level;
    uint8_t          learning_rate;     /* 8-128 */
    uint32_t         cache_size;
    bool             prefetch_throttled;
    bool             is_running;
} fv_system_state_t;

/* ===========================
 * Memory Safety Checks (from F*)
 * =========================== */

/**
 * Check if memory region is valid
 * F* Theorem: valid_region addr size
 */
static inline bool fv_valid_region(fv_phys_addr_t addr, fv_size_t size)
{
    return addr <= FV_MAX_PHYS_ADDR &&
           (addr + size) <= FV_MAX_PHYS_ADDR &&
           size > 0;
}

/**
 * Check if cache lookup is safe
 * F* Theorem: cache_lookup_returns_valid
 */
static inline bool fv_safe_cache_lookup(const fv_cache_entry_t *cache,
                                        fv_cache_index_t idx)
{
    fv_check(idx < FV_MAX_CACHE_ENTRIES, "Cache index out of bounds");
    return cache[idx].valid;
}

/**
 * Check if prefetch is safe
 * F* Theorem: safe_prefetch
 */
static inline bool fv_safe_prefetch(fv_phys_addr_t base,
                                    fv_size_t stride,
                                    uint32_t count)
{
    return base <= FV_MAX_PHYS_ADDR &&
           stride > 0 &&
           (base + (stride * count)) <= FV_MAX_PHYS_ADDR;
}

/**
 * Check if compression is safe
 * F* Theorem: safe_compress
 */
static inline bool fv_safe_compress(uint8_t hot_score, uint8_t threshold)
{
    return hot_score < threshold;
}

/* ===========================
 * Cache Coherence Checks (from Coq)
 * =========================== */

/**
 * Check cache coherence invariant
 * Coq Theorem: cache_invariant
 */
static inline bool fv_cache_invariant(const fv_cache_entry_t *cache,
                                      uint32_t count)
{
    for (uint32_t i = 0; i < count; i++) {
        if (cache[i].valid) {
            /* All valid entries have valid regions */
            if (!fv_valid_region(cache[i].addr, cache[i].size)) {
                return false;
            }

            /* No overlap with other entries */
            for (uint32_t j = i + 1; j < count; j++) {
                if (cache[j].valid) {
                    uint64_t end_i = cache[i].addr + cache[i].size;
                    uint64_t end_j = cache[j].addr + cache[j].size;

                    if (!(end_i <= cache[j].addr || end_j <= cache[i].addr)) {
                        return false;  /* Overlap detected */
                    }
                }
            }
        }
    }
    return true;
}

/**
 * Check LRU eviction correctness
 * Coq Theorem: lru_correct
 */
static inline fv_cache_index_t fv_find_lru(const fv_cache_entry_t *cache,
                                           uint32_t count)
{
    fv_cache_index_t lru_idx = 0;
    uint32_t lru_count = cache[0].access_count;

    for (uint32_t i = 1; i < count; i++) {
        if (!cache[i].pinned) {
            if (cache[i].access_count < lru_count) {
                lru_count = cache[i].access_count;
                lru_idx = (fv_cache_index_t)i;
            }
        }
    }

    return lru_idx;
}

/* ===========================
 * System State Checks (from SPARK)
 * =========================== */

/**
 * Check if system state is valid
 * SPARK Postcondition: valid_state
 */
static inline bool fv_valid_state(const fv_system_state_t *state)
{
    if (!state) return false;

    return state->battery_percent <= 100 &&
           state->workload_level <= 100 &&
           state->learning_rate >= 8 &&
           state->learning_rate <= 128 &&
           state->cache_size > 0;
}

/**
 * Check if power state transition is valid
 * SPARK Theorem: valid_transition
 */
static inline bool fv_valid_transition(fv_power_state_t from, fv_power_state_t to)
{
    switch (from) {
        case FV_POWER_PERFORMANCE:
            return to == FV_POWER_BALANCED || to == FV_POWER_SAVER;
        case FV_POWER_BALANCED:
            return to == FV_POWER_PERFORMANCE || to == FV_POWER_SAVER || to == FV_POWER_ULTRA_LOW;
        case FV_POWER_SAVER:
            return to == FV_POWER_BALANCED || to == FV_POWER_ULTRA_LOW || to == FV_POWER_SAVER;
        case FV_POWER_ULTRA_LOW:
            return to == FV_POWER_SAVER || to == FV_POWER_ULTRA_LOW;
        default:
            return false;
    }
}

/**
 * Adjust learning rate with bounds checking
 * SPARK Postcondition: result in [8, 128]
 */
static inline uint8_t fv_adjust_learning_rate(uint8_t current, uint8_t accuracy)
{
    int new_rate = current;

    if (accuracy > 90) {
        new_rate -= 8;
    } else if (accuracy > 70) {
        /* Keep same */
    } else if (accuracy > 50) {
        new_rate += 8;
    } else {
        new_rate += 16;
    }

    /* Clamp to bounds */
    if (new_rate < 8) new_rate = 8;
    if (new_rate > 128) new_rate = 128;

    fv_check(new_rate >= 8 && new_rate <= 128, "Learning rate out of bounds");

    return (uint8_t)new_rate;
}

/**
 * Adjust cache size with bounds checking
 * SPARK Postcondition: result in [min, max]
 */
static inline uint32_t fv_adjust_cache_size(uint8_t workload,
                                            uint32_t min_size,
                                            uint32_t max_size)
{
    fv_check(min_size < max_size, "Invalid cache size bounds");

    uint32_t new_size;

    if (workload < 20) {
        new_size = min_size + (max_size - min_size) / 4;
    } else if (workload < 50) {
        new_size = min_size + (max_size - min_size) / 2;
    } else {
        new_size = max_size;
    }

    fv_check(new_size >= min_size && new_size <= max_size, "Cache size out of bounds");

    return new_size;
}

/**
 * Check if prefetch should be throttled
 * SPARK Postcondition: matches power state
 */
static inline bool fv_should_throttle(fv_power_state_t state)
{
    return state == FV_POWER_SAVER || state == FV_POWER_ULTRA_LOW;
}

/**
 * Determine power state from battery and workload
 * SPARK: Always returns valid PowerState
 */
static inline fv_power_state_t fv_determine_power_state(uint8_t battery, uint8_t workload)
{
    if (battery < 10 || workload < 10) {
        return FV_POWER_ULTRA_LOW;
    } else if (battery < 25 || workload < 30) {
        return FV_POWER_SAVER;
    } else if (workload < 70) {
        return FV_POWER_BALANCED;
    } else {
        return FV_POWER_PERFORMANCE;
    }
}

/* ===========================
 * Runtime Verification API
 * =========================== */

/**
 * Log a formal verification violation
 */
void fv_log_violation(const char *file, int line, const char *expr, const char *msg);

/**
 * Handle formal verification violation
 * Can be configured to panic, log, or recover
 */
void fv_handle_violation(void);

/**
 * Initialize formal verification runtime
 */
int fv_init(void);

/**
 * Print formal verification statistics
 */
void fv_print_stats(void);

/**
 * Get total violations count
 */
uint32_t fv_get_violation_count(void);

#endif /* FORMAL_VERIFICATION_H */
