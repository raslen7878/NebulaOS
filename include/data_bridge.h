/*
 * data_bridge.h - Firmware-Resident High-Speed Data Bridge
 * 
 * Revolutionary idea: After boot, firmware stays resident and acts
 * as a high-speed data transfer engine between disk and CPU.
 * 
 * Bypasses OS drivers for direct hardware-accelerated transfers.
 */

#ifndef HWTBL_DATA_BRIDGE_H
#define HWTBL_DATA_BRIDGE_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define DB_MAGIC                0x44415442  /* "DATB" */
#define DB_MAX_CHANNELS         8
#define DB_MAX_BUFFER_SIZE      (4 * 1024 * 1024)  /* 4MB per channel */
#define DB_PREFETCH_WINDOW      (16 * 1024 * 1024) /* 16MB prefetch window */
#define DB_CACHE_SIZE           (64 * 1024 * 1024) /* 64MB L4 cache */

/* ===========================
 * Transfer Modes
 * =========================== */
typedef enum {
    DB_MODE_PIO = 0,          /* Programmed I/O (slow) */
    DB_MODE_DMA = 1,          /* Direct Memory Access */
    DB_MODE_ZERO_COPY = 2,    /* Zero-copy DMA */
    DB_MODE_PREFETCH = 3      /* Predictive prefetch */
} db_transfer_mode_t;

/* ===========================
 * Channel Types
 * =========================== */
typedef enum {
    DB_CHANNEL_DISK = 0,      /* Disk to RAM */
    DB_CHANNEL_NETWORK = 1,   /* Network to RAM */
    DB_CHANNEL_GPU = 2,       /* GPU to RAM */
    DB_CHANNEL_USB = 3,       /* USB to RAM */
    DB_CHANNEL_CUSTOM = 7     /* Custom channel */
} db_channel_type_t;

/* ===========================
 * Transfer Request
 * =========================== */
typedef struct {
    uint32_t magic;
    uint32_t request_id;
    
    /* Source/Destination */
    uint64_t source_addr;      /* Physical address or LBA */
    uint64_t dest_addr;        /* Physical RAM address */
    uint32_t size_bytes;
    
    /* Configuration */
    uint8_t  channel;
    uint8_t  mode;             /* db_transfer_mode_t */
    uint8_t  priority;         /* 0-255 (255 = highest) */
    uint8_t  flags;
    
    /* Callback (in real impl, would be function pointer) */
    uint32_t callback_addr;    /* Physical address of callback */
    
    /* Status */
    uint8_t  status;           /* 0=pending, 1=running, 2=done, 3=error */
    uint8_t  error_code;
    uint16_t reserved_status;
    
    /* Timing */
    uint32_t start_time_us;
    uint32_t end_time_us;
    uint32_t transfer_time_us;
    
    uint32_t reserved[4];
} __attribute__((packed)) db_transfer_request_t;

/* ===========================
 * L4 Cache Entry
 * =========================== */
typedef struct {
    uint64_t disk_lba;         /* Which LBA is cached */
    uint64_t ram_addr;         /* Where in RAM */
    uint32_t size_bytes;
    uint32_t access_count;     /* How often accessed (hot data) */
    uint32_t last_access_time; /* LRU tracking */
    uint8_t  dirty;            /* Modified? needs writeback */
    uint8_t  pinned;           /* Don't evict */
    uint16_t reserved;
} __attribute__((packed)) db_cache_entry_t;

#define DB_MAX_CACHE_ENTRIES  4096

/* ===========================
 * Prefetch Pattern
 * =========================== */
typedef struct {
    uint64_t base_lba;         /* Base LBA of pattern */
    uint32_t stride;           /* Stride between reads */
    uint32_t count;            /* How many blocks */
    uint32_t confidence;       /* 0-100% confidence in pattern */
    uint32_t hit_count;        /* How many times pattern matched */
    uint32_t miss_count;       /* How many times it didn't match */
} __attribute__((packed)) db_prefetch_pattern_t;

#define DB_MAX_PREFETCH_PATTERNS  64

/* ===========================
 * Channel Statistics
 * =========================== */
typedef struct {
    uint32_t total_transfers;
    uint32_t total_bytes_transferred;
    uint32_t total_transfer_time_us;
    uint32_t avg_transfer_time_us;
    uint32_t peak_bandwidth_mbps;
    uint32_t current_bandwidth_mbps;
    uint8_t  active;
    uint8_t  error_count;
    uint16_t reserved;
} __attribute__((packed)) db_channel_stats_t;

/* ===========================
 * Data Bridge Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Channels */
    uint8_t  channel_count;
    uint8_t  active_channels;
    uint16_t reserved_channels;
    
    /* Transfer queues */
    db_transfer_request_t pending_queue[32];
    uint8_t  pending_count;
    uint8_t  running_count;
    
    /* L4 Cache */
    db_cache_entry_t cache[DB_MAX_CACHE_ENTRIES];
    uint32_t cache_hits;
    uint32_t cache_misses;
    uint32_t cache_hit_rate;  /* 0-100% */
    
    /* Prefetcher */
    db_prefetch_pattern_t prefetch_patterns[DB_MAX_PREFETCH_PATTERNS];
    uint32_t prefetch_hits;
    uint32_t prefetch_misses;
    uint32_t prefetch_accuracy;  /* 0-100% */
    
    /* Channel statistics */
    db_channel_stats_t channel_stats[DB_MAX_CHANNELS];
    
    /* Overall statistics */
    uint64_t total_bytes_served;
    uint32_t total_requests_served;
    uint32_t total_time_saved_us;  /* Time saved by bypassing OS */
    
    /* Timestamp */
    uint32_t init_time_us;
    uint32_t uptime_ms;
    
    uint32_t reserved[8];
} __attribute__((packed)) db_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize data bridge engine */
int data_bridge_init(db_control_block_t *ctrl);

/* Start the engine (after boot) */
int data_bridge_start(db_control_block_t *ctrl);

/* Stop the engine */
int data_bridge_stop(db_control_block_t *ctrl);

/* Submit a transfer request */
int data_bridge_submit(db_control_block_t *ctrl, 
                       db_transfer_request_t *request);

/* Check if transfer is complete */
bool data_bridge_is_complete(db_control_block_t *ctrl, uint32_t request_id);

/* Wait for transfer completion */
int data_bridge_wait(db_control_block_t *ctrl, uint32_t request_id);

/* Check L4 cache for data */
bool data_bridge_cache_lookup(db_control_block_t *ctrl, 
                              uint64_t disk_lba, 
                              uint64_t *ram_addr);

/* Add data to L4 cache */
int data_bridge_cache_add(db_control_block_t *ctrl,
                          uint64_t disk_lba,
                          uint64_t ram_addr,
                          uint32_t size);

/* Predictive prefetch */
int data_bridge_prefetch(db_control_block_t *ctrl, 
                         uint64_t current_lba,
                         uint32_t size);

/* Get channel statistics */
int data_bridge_get_stats(db_control_block_t *ctrl,
                          uint8_t channel,
                          db_channel_stats_t *stats);

/* Print performance summary */
void data_bridge_print_stats(const db_control_block_t *ctrl);

/* Calculate performance improvement */
uint32_t data_bridge_calculate_speedup(const db_control_block_t *ctrl);

#endif /* HWTBL_DATA_BRIDGE_H */
