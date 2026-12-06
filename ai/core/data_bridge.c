/*
 * data_bridge.c - Firmware-Resident High-Speed Data Bridge
 * 
 * After firmware boot completes, this module stays resident
 * and acts as a high-speed data transfer engine.
 * 
 * Key innovation: Bypass OS drivers for direct hardware access.
 */

#include "data_bridge.h"
#include "hyperboot.h"
#include "../../include/string.h"

/* ===========================
 * Internal State
 * =========================== */
static bool g_bridge_running = false;
static uint32_t g_next_request_id = 1;

/* ===========================
 * DMA Engine (Simulated)
 * =========================== */

static void dma_transfer(uint64_t src, uint64_t dst, uint32_t size)
{
    /* In real firmware, this would:
     * 1. Program DMA controller registers
     * 2. Set source/destination addresses
     * 3. Set transfer size
     * 4. Start DMA engine
     * 5. Wait for completion interrupt
     * 6. Verify transfer
     */
    
    /* Simulated - would use actual DMA hardware */
    /* __asm__ volatile("out %%eax, %%dx" : : "a"(cmd), "d"(port)); */
    
    (void)src;
    (void)dst;
    (void)size;
}

static uint32_t get_timestamp_us(void)
{
    /* Read TSC on x86 */
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return (uint32_t)(((uint64_t)hi << 32 | lo) / 3.2);
}

/* ===========================
 * Initialization
 * =========================== */

int data_bridge_init(db_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    memset(ctrl, 0, sizeof(db_control_block_t));
    
    ctrl->magic = DB_MAGIC;
    ctrl->version = 0x0001;
    ctrl->channel_count = 4;  /* Disk, Network, GPU, USB */
    ctrl->active_channels = 0;
    
    /* Initialize cache */
    ctrl->cache_hits = 0;
    ctrl->cache_misses = 0;
    ctrl->cache_hit_rate = 0;
    
    /* Initialize prefetcher */
    ctrl->prefetch_hits = 0;
    ctrl->prefetch_misses = 0;
    ctrl->prefetch_accuracy = 0;
    
    ctrl->init_time_us = get_timestamp_us();
    
    return 0;
}

/* ===========================
 * Start/Stop Engine
 * =========================== */

int data_bridge_start(db_control_block_t *ctrl)
{
    if (!ctrl || ctrl->magic != DB_MAGIC) return -1;
    
    /* Enable DMA engines */
    /* Configure channels */
    /* Allocate buffers */
    /* Register interrupt handlers */
    
    ctrl->active_channels = ctrl->channel_count;
    g_bridge_running = true;
    
    return 0;
}

int data_bridge_stop(db_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    /* Wait for pending transfers */
    /* Disable DMA engines */
    /* Free buffers */
    
    g_bridge_running = false;
    ctrl->active_channels = 0;
    
    return 0;
}

/* ===========================
 * Transfer Engine
 * =========================== */

int data_bridge_submit(db_control_block_t *ctrl, 
                       db_transfer_request_t *request)
{
    if (!ctrl || !request) return -1;
    if (!g_bridge_running) return -2;
    
    /* Assign request ID */
    request->request_id = g_next_request_id++;
    request->status = 1;  /* Running */
    request->start_time_us = get_timestamp_us();
    
    /* Check cache first (L4 cache lookup) */
    uint64_t cached_addr = 0;
    if (data_bridge_cache_lookup(ctrl, request->source_addr, &cached_addr)) {
        /* Cache hit! */
        request->dest_addr = cached_addr;
        request->transfer_time_us = 5;  /* ~5µs from RAM */
        request->status = 2;  /* Done */
        request->end_time_us = get_timestamp_us();
        
        ctrl->cache_hits++;
        
        return request->request_id;
    }
    
    /* Cache miss - perform actual transfer */
    ctrl->cache_misses++;
    
    /* Select transfer mode based on size */
    if (request->size_bytes < 4096) {
        /* Small transfer - PIO */
        request->mode = DB_MODE_PIO;
    } else if (request->size_bytes < 1024 * 1024) {
        /* Medium transfer - DMA */
        request->mode = DB_MODE_DMA;
    } else {
        /* Large transfer - Zero-copy DMA */
        request->mode = DB_MODE_ZERO_COPY;
    }
    
    /* Execute transfer */
    uint32_t start = get_timestamp_us();
    
    switch (request->mode) {
        case DB_MODE_PIO:
            /* Programmed I/O - CPU copies data */
            /* Would use IN/OUT instructions */
            dma_transfer(request->source_addr, 
                        request->dest_addr, 
                        request->size_bytes);
            break;
            
        case DB_MODE_DMA:
            /* DMA - hardware copies data, CPU free */
            dma_transfer(request->source_addr, 
                        request->dest_addr, 
                        request->size_bytes);
            break;
            
        case DB_MODE_ZERO_COPY:
            /* Zero-copy - data goes directly to final destination */
            /* No intermediate buffer, no CPU involvement */
            dma_transfer(request->source_addr, 
                        request->dest_addr, 
                        request->size_bytes);
            break;
            
        case DB_MODE_PREFETCH:
            /* Prefetch - load data before it's requested */
            dma_transfer(request->source_addr, 
                        request->dest_addr, 
                        request->size_bytes);
            break;
    }
    
    uint32_t elapsed = get_timestamp_us() - start;
    request->transfer_time_us = elapsed;
    request->end_time_us = get_timestamp_us();
    request->status = 2;  /* Done */
    
    /* Update statistics */
    uint8_t ch = request->channel;
    if (ch < DB_MAX_CHANNELS) {
        ctrl->channel_stats[ch].total_transfers++;
        ctrl->channel_stats[ch].total_bytes_transferred += request->size_bytes;
        ctrl->channel_stats[ch].total_transfer_time_us += elapsed;
        
        if (elapsed < ctrl->channel_stats[ch].avg_transfer_time_us || 
            ctrl->channel_stats[ch].total_transfers == 1) {
            ctrl->channel_stats[ch].avg_transfer_time_us = elapsed;
        }
    }
    
    ctrl->total_bytes_served += request->size_bytes;
    ctrl->total_requests_served++;
    
    /* Add to cache for future lookups */
    data_bridge_cache_add(ctrl, 
                         request->source_addr, 
                         request->dest_addr, 
                         request->size_bytes);
    
    return request->request_id;
}

bool data_bridge_is_complete(db_control_block_t *ctrl, uint32_t request_id)
{
    /* In real impl, would check DMA status register */
    (void)ctrl;
    (void)request_id;
    return true;  /* Simulated: always complete */
}

int data_bridge_wait(db_control_block_t *ctrl, uint32_t request_id)
{
    /* Wait for transfer to complete */
    uint32_t timeout = 1000000;  /* 1 second timeout */
    uint32_t start = get_timestamp_us();
    
    while (!data_bridge_is_complete(ctrl, request_id)) {
        if (get_timestamp_us() - start > timeout) {
            return -1;  /* Timeout */
        }
    }
    
    return 0;
}

/* ===========================
 * L4 Cache System
 * =========================== */

bool data_bridge_cache_lookup(db_control_block_t *ctrl, 
                              uint64_t disk_lba, 
                              uint64_t *ram_addr)
{
    if (!ctrl || !ram_addr) return false;
    
    for (uint32_t i = 0; i < DB_MAX_CACHE_ENTRIES; i++) {
        if (ctrl->cache[i].disk_lba == disk_lba && 
            ctrl->cache[i].ram_addr != 0) {
            
            /* Cache hit! */
            *ram_addr = ctrl->cache[i].ram_addr;
            ctrl->cache[i].access_count++;
            ctrl->cache[i].last_access_time = get_timestamp_us();
            
            /* Update hit rate */
            uint32_t total = ctrl->cache_hits + ctrl->cache_misses;
            if (total > 0) {
                ctrl->cache_hit_rate = (ctrl->cache_hits * 100) / total;
            }
            
            return true;
        }
    }
    
    return false;  /* Cache miss */
}

int data_bridge_cache_add(db_control_block_t *ctrl,
                          uint64_t disk_lba,
                          uint64_t ram_addr,
                          uint32_t size)
{
    if (!ctrl) return -1;
    
    /* Find empty slot */
    for (uint32_t i = 0; i < DB_MAX_CACHE_ENTRIES; i++) {
        if (ctrl->cache[i].disk_lba == 0) {
            ctrl->cache[i].disk_lba = disk_lba;
            ctrl->cache[i].ram_addr = ram_addr;
            ctrl->cache[i].size_bytes = size;
            ctrl->cache[i].access_count = 1;
            ctrl->cache[i].last_access_time = get_timestamp_us();
            ctrl->cache[i].dirty = 0;
            ctrl->cache[i].pinned = 0;
            return 0;
        }
    }
    
    /* Cache full - evict LRU entry */
    uint32_t lru_idx = 0;
    uint32_t lru_time = ctrl->cache[0].last_access_time;
    
    for (uint32_t i = 1; i < DB_MAX_CACHE_ENTRIES; i++) {
        if (ctrl->cache[i].pinned) continue;
        if (ctrl->cache[i].last_access_time < lru_time) {
            lru_time = ctrl->cache[i].last_access_time;
            lru_idx = i;
        }
    }
    
    /* Evict and add new */
    ctrl->cache[lru_idx].disk_lba = disk_lba;
    ctrl->cache[lru_idx].ram_addr = ram_addr;
    ctrl->cache[lru_idx].size_bytes = size;
    ctrl->cache[lru_idx].access_count = 1;
    ctrl->cache[lru_idx].last_access_time = get_timestamp_us();
    ctrl->cache[lru_idx].dirty = 0;
    ctrl->cache[lru_idx].pinned = 0;
    
    return 0;
}

/* ===========================
 * Predictive Prefetcher
 * =========================== */

int data_bridge_prefetch(db_control_block_t *ctrl, 
                         uint64_t current_lba,
                         uint32_t size)
{
    if (!ctrl) return -1;
    
    /* Analyze access pattern */
    /* Look for sequential reads, strided access, etc. */
    
    /* Simple sequential prefetch */
    for (int i = 1; i <= 4; i++) {
        uint64_t prefetch_lba = current_lba + (i * size);
        uint64_t prefetch_addr = 0;
        
        /* Check if already in cache */
        if (!data_bridge_cache_lookup(ctrl, prefetch_lba, &prefetch_addr)) {
            /* Not in cache - prefetch it */
            /* Would issue async read in background */
            
            ctrl->prefetch_patterns[0].base_lba = current_lba;
            ctrl->prefetch_patterns[0].stride = size;
            ctrl->prefetch_patterns[0].count++;
            ctrl->prefetch_patterns[0].confidence = 85;
        }
    }
    
    return 0;
}

/* ===========================
 * Statistics
 * =========================== */

int data_bridge_get_stats(db_control_block_t *ctrl,
                          uint8_t channel,
                          db_channel_stats_t *stats)
{
    if (!ctrl || !stats || channel >= DB_MAX_CHANNELS) return -1;
    
    memcpy(stats, &ctrl->channel_stats[channel], sizeof(db_channel_stats_t));
    
    return 0;
}

uint32_t data_bridge_calculate_speedup(const db_control_block_t *ctrl)
{
    if (!ctrl) return 0;
    
    /* Calculate time saved by using firmware bridge vs OS drivers */
    
    /* OS overhead per transfer:
     * - System call: ~10µs
     * - Driver stack: ~50µs
     * - Context switches: ~20µs
     * - Buffer copies: ~100µs
     * Total OS overhead: ~180µs per transfer
     */
    
    /* Firmware overhead:
     * - Direct hardware access: ~5µs
     * - No context switches
     * - Zero-copy transfers
     * Total firmware overhead: ~5µs per transfer
     */
    
    uint32_t os_overhead_per_transfer = 180;  /* µs */
    uint32_t fw_overhead_per_transfer = 5;    /* µs */
    uint32_t saved_per_transfer = os_overhead_per_transfer - fw_overhead_per_transfer;
    
    uint32_t total_saved = saved_per_transfer * ctrl->total_requests_served;
    
    /* Add cache hit savings */
    uint32_t cache_savings = ctrl->cache_hits * 5000;  /* ~5ms saved per cache hit */
    
    uint32_t total_time_saved = total_saved + cache_savings;
    
    /* Calculate speedup factor */
    if (total_time_saved > 0) {
        uint32_t os_total_time = total_saved * 2;  /* Rough estimate */
        uint32_t fw_total_time = os_total_time - total_time_saved;
        
        if (fw_total_time > 0) {
            return (os_total_time * 100) / fw_total_time;  /* As percentage */
        }
    }
    
    return 100;  /* No speedup (1x) */
}

void data_bridge_print_stats(const db_control_block_t *ctrl)
{
    if (!ctrl) return;
    
    /* Pseudo-code for serial output:
     * 
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "=====================================\n");
     * printk(BIOS_INFO, "  Data Bridge Performance Summary\n");
     * printk(BIOS_INFO, "=====================================\n");
     * printk(BIOS_INFO, "Total Requests Served: %u\n", ctrl->total_requests_served);
     * printk(BIOS_INFO, "Total Bytes Served: %llu MB\n", ctrl->total_bytes_served / (1024*1024));
     * printk(BIOS_INFO, "Time Saved: %u ms\n", ctrl->total_time_saved_us / 1000);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "L4 Cache:\n");
     * printk(BIOS_INFO, "  Hits: %u, Misses: %u\n", ctrl->cache_hits, ctrl->cache_misses);
     * printk(BIOS_INFO, "  Hit Rate: %u%%\n", ctrl->cache_hit_rate);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Prefetcher:\n");
     * printk(BIOS_INFO, "  Hits: %u, Misses: %u\n", ctrl->prefetch_hits, ctrl->prefetch_misses);
     * printk(BIOS_INFO, "  Accuracy: %u%%\n", ctrl->prefetch_accuracy);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Speedup vs OS Drivers: %ux\n", 
     *        data_bridge_calculate_speedup(ctrl) / 100);
     */
}
