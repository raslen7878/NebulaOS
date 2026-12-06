/*
 * cpu_ram_bridge.h - CPU-RAM High-Speed Bridge
 * 
 * Revolutionary: Dedicated bridge between RAM and CPU
 * Acts as L4 cache, memory prefetcher, and data accelerator
 * 
 * Bypasses traditional memory controller overhead
 */

#ifndef HWTBL_CPU_RAM_BRIDGE_H
#define HWTBL_CPU_RAM_BRIDGE_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define CRB_MAGIC               0x43524D42  /* "CRMB" */
#define CRB_L4_CACHE_SIZE       (128 * 1024 * 1024)  /* 128MB L4 cache */
#define CRB_PREFETCH_PAGES      64      /* Prefetch 64 pages ahead */
#define CRB_MAX_STREAMS         16      /* Max concurrent streams */
#define CRB_CACHE_LINE_SIZE     64      /* CPU cache line size */

/* ===========================
 * Memory Access Patterns
 * =========================== */
typedef enum {
    CRB_PATTERN_SEQUENTIAL = 0,  /* Sequential reads/writes */
    CRB_PATTERN_STRIDED = 1,     /* Fixed stride access */
    CRB_PATTERN_RANDOM = 2,      /* Random access */
    CRB_PATTERN_CIRCULAR = 3,    /* Circular buffer */
    CRB_PATTERN_TREE = 4,        /* Tree/graph traversal */
    CRB_PATTERN_MATRIX = 5       /* Matrix multiplication */
} crb_access_pattern_t;

/* ===========================
 * Transfer Direction
 * =========================== */
typedef enum {
    CRB_DIR_RAM_TO_CPU = 0,     /* RAM → CPU (read) */
    CRB_DIR_CPU_TO_RAM = 1,     /* CPU → RAM (write) */
    CRB_DIR_BIDIRECTIONAL = 2   /* Both directions */
} crb_direction_t;

/* ===========================
 * Memory Region Descriptor
 * =========================== */
typedef struct {
    uint64_t base_addr;         /* Physical RAM address */
    uint64_t size_bytes;        /* Region size */
    uint32_t access_count;      /* How often accessed */
    uint32_t last_access_time;  /* Timestamp */
    uint8_t  hot;               /* Frequently accessed */
    uint8_t  pinned;            /* Locked in cache */
    uint8_t  dirty;             /* Modified, needs writeback */
    uint8_t  reserved;
} __attribute__((packed)) crb_region_t;

/* ===========================
 * L4 Cache Entry (Extended)
 * =========================== */
typedef struct {
    uint64_t ram_addr;          /* Source RAM address */
    uint64_t cache_addr;        /* Cache location in L4 */
    uint32_t size_bytes;
    uint32_t access_count;      /* LRU counter */
    uint32_t last_access_time;
    uint32_t prefetch_time;     /* When prefetched */
    uint8_t  valid;             /* Contains valid data */
    uint8_t  dirty;             /* Modified? */
    uint8_t  pinned;            /* Don't evict */
    uint8_t  state;             /* 0=empty, 1=loading, 2=ready */
} __attribute__((packed)) crb_cache_entry_t;

#define CRB_MAX_CACHE_ENTRIES  8192

/* ===========================
 * Prefetch Stream
 * =========================== */
typedef struct {
    uint64_t current_addr;      /* Current prefetch address */
    uint64_t end_addr;          /* End of stream */
    uint64_t stride;            /* Bytes between prefetches */
    uint32_t remaining;         /* Remaining prefetches */
    uint32_t total;             /* Total requested */
    uint8_t  pattern;           /* Access pattern */
    uint8_t  active;            /* Stream is active */
    uint8_t  direction;         /* Read or write */
    uint8_t  priority;          /* 0-255 */
    uint32_t hit_count;         /* Successful prefetches */
    uint32_t miss_count;        /* Missed predictions */
} __attribute__((packed)) crb_stream_t;

/* ===========================
 * Memory Statistics
 * =========================== */
typedef struct {
    uint64_t total_reads;
    uint64_t total_writes;
    uint64_t total_bytes_read;
    uint64_t total_bytes_written;
    uint32_t cache_hits;
    uint32_t cache_misses;
    uint32_t prefetch_hits;
    uint32_t prefetch_misses;
    uint32_t avg_read_latency_ns;
    uint32_t avg_write_latency_ns;
    uint32_t peak_bandwidth_mbps;
    uint32_t current_bandwidth_mbps;
} __attribute__((packed)) crb_stats_t;

/* ===========================
 * CPU-RAM Bridge Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* L4 Cache */
    crb_cache_entry_t cache[CRB_MAX_CACHE_ENTRIES];
    uint32_t cache_size_bytes;
    uint32_t cache_used_bytes;
    uint32_t cache_entries;
    
    /* Prefetch Streams */
    crb_stream_t streams[CRB_MAX_STREAMS];
    uint32_t active_streams;
    
    /* Hot Regions */
    crb_region_t hot_regions[32];
    uint32_t hot_region_count;
    
    /* Statistics */
    crb_stats_t stats;
    uint32_t cache_hit_rate;      /* 0-100% */
    uint32_t prefetch_accuracy;   /* 0-100% */
    
    /* Performance */
    uint32_t avg_memory_latency_ns;  /* Current avg latency */
    uint32_t baseline_latency_ns;    /* Without bridge */
    uint32_t speedup_factor;         /* X times faster */
    
    /* Timing */
    uint32_t init_time_us;
    uint32_t uptime_ms;
    
    uint32_t reserved[16];
} __attribute__((packed)) crb_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize CPU-RAM bridge */
int cpu_ram_bridge_init(crb_control_block_t *ctrl);

/* Start the engine */
int cpu_ram_bridge_start(crb_control_block_t *ctrl);

/* Stop the engine */
int cpu_ram_bridge_stop(crb_control_block_t *ctrl);

/* Read from RAM (with L4 cache) */
int cpu_ram_bridge_read(crb_control_block_t *ctrl,
                        uint64_t ram_addr,
                        void *dest,
                        uint32_t size);

/* Write to RAM (with write-back cache) */
int cpu_ram_bridge_write(crb_control_block_t *ctrl,
                         uint64_t ram_addr,
                         const void *src,
                         uint32_t size);

/* Prefetch data into L4 cache */
int cpu_ram_bridge_prefetch(crb_control_block_t *ctrl,
                            uint64_t addr,
                            uint32_t size,
                            crb_access_pattern_t pattern);

/* Create a prefetch stream */
int cpu_ram_bridge_stream_create(crb_control_block_t *ctrl,
                                 uint64_t start_addr,
                                 uint64_t end_addr,
                                 uint64_t stride,
                                 crb_access_pattern_t pattern);

/* Destroy a prefetch stream */
int cpu_ram_bridge_stream_destroy(crb_control_block_t *ctrl, uint32_t stream_id);

/* Pin a memory region in cache */
int cpu_ram_bridge_pin_region(crb_control_block_t *ctrl,
                              uint64_t addr,
                              uint32_t size);

/* Unpin a memory region */
int cpu_ram_bridge_unpin_region(crb_control_block_t *ctrl, uint64_t addr);

/* Detect access pattern automatically */
crb_access_pattern_t cpu_ram_bridge_detect_pattern(crb_control_block_t *ctrl,
                                                   uint64_t addr,
                                                   uint32_t access_count);

/* Flush dirty cache entries */
int cpu_ram_bridge_flush_cache(crb_control_block_t *ctrl);

/* Get statistics */
int cpu_ram_bridge_get_stats(const crb_control_block_t *ctrl,
                             crb_stats_t *stats);

/* Calculate speedup */
uint32_t cpu_ram_bridge_calculate_speedup(const crb_control_block_t *ctrl);

/* Print performance summary */
void cpu_ram_bridge_print_stats(const crb_control_block_t *ctrl);

#endif /* HWTBL_CPU_RAM_BRIDGE_H */
