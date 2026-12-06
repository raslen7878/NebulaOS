/*
 * ram_monitor.h - RAM Resident Data Monitor
 *
 * Monitors all data in RAM (new & old), tracks access patterns,
 * and provides a complete view of memory state.
 */

#ifndef RAM_MONITOR_H
#define RAM_MONITOR_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Constants
 * =========================== */
#define RM_MAX_TRACKED_REGIONS     256
#define RM_MAX_HISTORY_ENTRIES     4096
#define RM_PAGE_SIZE               4096
#define RM_MAGIC                   0x524D4F4E  /* "RMON" */

/* ===========================
 * Data Structures
 * =========================== */

/* Tracked memory region */
typedef struct {
    uint64_t base_addr;          /* Region base address */
    uint32_t size_bytes;         /* Region size */
    uint32_t access_count;       /* Total accesses */
    uint64_t last_access_time;   /* TSC timestamp */
    uint64_t first_seen_time;    /* When first tracked */
    uint8_t  data_hash[32];      /* SHA-256 hash of region content */
    uint8_t  hot_score;          /* 0-255, how frequently accessed */
    bool     is_dirty;           /* Modified since last sync */
    bool     is_pinned;          /* Cannot be evicted */
} rm_tracked_region_t;

/* Access history entry */
typedef struct {
    uint64_t address;
    uint32_t size;
    uint64_t timestamp;
    uint8_t  access_type;        /* 0=Read, 1=Write, 2=Exec */
} rm_access_entry_t;

/* Monitor control block */
typedef struct {
    uint32_t magic;
    uint16_t version;

    /* Tracking state */
    rm_tracked_region_t regions[RM_MAX_TRACKED_REGIONS];
    uint32_t active_regions;
    uint64_t total_tracked_bytes;
    uint32_t cache_size_bytes;

    /* Access history (circular buffer) */
    rm_access_entry_t history[RM_MAX_HISTORY_ENTRIES];
    uint32_t history_head;
    uint32_t history_count;

    /* Statistics */
    uint64_t total_reads;
    uint64_t total_writes;
    uint64_t total_bytes_read;
    uint64_t total_bytes_written;
    uint32_t hot_regions;
    uint32_t cold_regions;

    /* Timing */
    uint32_t init_time_us;
    uint32_t last_scan_time_us;

    /* Memory map summary */
    uint64_t ram_base;
    uint64_t ram_size;
    uint64_t tracked_percentage;  /* 0-100 */
} rm_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/**
 * Initialize RAM monitor
 * @param ctrl Control block pointer
 * @param ram_base Base address of RAM
 * @param ram_size Size of RAM in bytes
 * @return 0 on success
 */
int ram_monitor_init(rm_control_block_t *ctrl, uint64_t ram_base, uint64_t ram_size);

/**
 * Start monitoring RAM
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int ram_monitor_start(rm_control_block_t *ctrl);

/**
 * Stop monitoring
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int ram_monitor_stop(rm_control_block_t *ctrl);

/**
 * Track a memory region
 * @param ctrl Control block pointer
 * @param addr Region base address
 * @param size Region size
 * @return 0 on success, -1 on failure
 */
int ram_monitor_track_region(rm_control_block_t *ctrl, uint64_t addr, uint32_t size);

/**
 * Record an access event
 * @param ctrl Control block pointer
 * @param addr Accessed address
 * @param size Access size
 * @param type Access type (0=Read, 1=Write, 2=Exec)
 */
void ram_monitor_record_access(rm_control_block_t *ctrl, uint64_t addr, uint32_t size, uint8_t type);

/**
 * Get hot regions (frequently accessed)
 * @param ctrl Control block pointer
 * @param out Array to store results
 * @param max_out Maximum entries to return
 * @return Number of hot regions found
 */
int ram_monitor_get_hot_regions(rm_control_block_t *ctrl, rm_tracked_region_t *out, uint32_t max_out);

/**
 * Get cold regions (rarely accessed)
 * @param ctrl Control block pointer
 * @param out Array to store results
 * @param max_out Maximum entries to return
 * @return Number of cold regions found
 */
int ram_monitor_get_cold_regions(rm_control_block_t *ctrl, rm_tracked_region_t *out, uint32_t max_out);

/**
 * Get access history
 * @param ctrl Control block pointer
 * @param out Array to store results
 * @param count Number of entries to retrieve
 * @return Number of entries retrieved
 */
int ram_monitor_get_history(rm_control_block_t *ctrl, rm_access_entry_t *out, uint32_t count);

/**
 * Calculate hot score for a region
 * @param region Region pointer
 * @return Updated hot score (0-255)
 */
uint8_t ram_monitor_calculate_hot_score(rm_tracked_region_t *region);

/**
 * Check if address is being tracked
 * @param ctrl Control block pointer
 * @param addr Address to check
 * @return true if tracked
 */
bool ram_monitor_is_tracked(rm_control_block_t *ctrl, uint64_t addr);

/**
 * Get tracked region for address
 * @param ctrl Control block pointer
 * @param addr Address to look up
 * @return Pointer to tracked region or NULL
 */
rm_tracked_region_t* ram_monitor_get_region(rm_control_block_t *ctrl, uint64_t addr);

/**
 * Print monitor statistics
 * @param ctrl Control block pointer
 */
void ram_monitor_print_stats(const rm_control_block_t *ctrl);

#endif /* RAM_MONITOR_H */
