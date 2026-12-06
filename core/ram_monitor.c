/*
 * ram_monitor.c - RAM Resident Data Monitor Implementation
 *
 * Monitors all data in RAM (new & old), tracks access patterns,
 * and provides a complete view of memory state.
 */

#include "ram_monitor.h"
#include <string.h>

/* ===========================
 * Internal State
 * =========================== */
static bool g_monitor_running = false;

/* ===========================
 * Timing Functions
 * =========================== */

static uint32_t get_timestamp_us(void)
{
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return (uint32_t)(((uint64_t)hi << 32 | lo) / 3.2);
}

/* ===========================
 * Initialization
 * =========================== */

int ram_monitor_init(rm_control_block_t *ctrl, uint64_t ram_base, uint64_t ram_size)
{
    if (!ctrl) return -1;

    memset(ctrl, 0, sizeof(rm_control_block_t));

    ctrl->magic = RM_MAGIC;
    ctrl->version = 0x0001;

    ctrl->ram_base = ram_base;
    ctrl->ram_size = ram_size;
    ctrl->tracked_percentage = 0;

    ctrl->active_regions = 0;
    ctrl->total_tracked_bytes = 0;

    ctrl->history_head = 0;
    ctrl->history_count = 0;

    ctrl->init_time_us = get_timestamp_us();

    return 0;
}

int ram_monitor_start(rm_control_block_t *ctrl)
{
    if (!ctrl || ctrl->magic != RM_MAGIC) return -1;

    g_monitor_running = true;

    return 0;
}

int ram_monitor_stop(rm_control_block_t *ctrl)
{
    if (!ctrl) return -1;

    g_monitor_running = false;

    return 0;
}

/* ===========================
 * Region Tracking
 * =========================== */

int ram_monitor_track_region(rm_control_block_t *ctrl, uint64_t addr, uint32_t size)
{
    if (!ctrl) return -1;
    if (ctrl->active_regions >= RM_MAX_TRACKED_REGIONS) return -2;

    /* Check if already tracked */
    for (uint32_t i = 0; i < ctrl->active_regions; i++) {
        if (ctrl->regions[i].base_addr == addr) {
            return 0;  /* Already tracked */
        }
    }

    uint32_t idx = ctrl->active_regions;

    ctrl->regions[idx].base_addr = addr;
    ctrl->regions[idx].size_bytes = size;
    ctrl->regions[idx].access_count = 0;
    ctrl->regions[idx].last_access_time = get_timestamp_us();
    ctrl->regions[idx].first_seen_time = get_timestamp_us();
    ctrl->regions[idx].hot_score = 128;  /* Neutral start */
    ctrl->regions[idx].is_dirty = false;
    ctrl->regions[idx].is_pinned = false;
    memset(ctrl->regions[idx].data_hash, 0, 32);

    ctrl->active_regions++;
    ctrl->total_tracked_bytes += size;

    /* Update percentage */
    if (ctrl->ram_size > 0) {
        ctrl->tracked_percentage = (ctrl->total_tracked_bytes * 100) / ctrl->ram_size;
    }

    return 0;
}

/* ===========================
 * Access Recording
 * =========================== */

void ram_monitor_record_access(rm_control_block_t *ctrl, uint64_t addr, uint32_t size, uint8_t type)
{
    if (!ctrl || !g_monitor_running) return;

    /* Update history (circular buffer) */
    uint32_t idx = ctrl->history_head;

    ctrl->history[idx].address = addr;
    ctrl->history[idx].size = size;
    ctrl->history[idx].timestamp = get_timestamp_us();
    ctrl->history[idx].access_type = type;

    ctrl->history_head = (idx + 1) % RM_MAX_HISTORY_ENTRIES;
    if (ctrl->history_count < RM_MAX_HISTORY_ENTRIES) {
        ctrl->history_count++;
    }

    /* Update statistics */
    if (type == 0) {  /* Read */
        ctrl->total_reads++;
        ctrl->total_bytes_read += size;
    } else if (type == 1) {  /* Write */
        ctrl->total_writes++;
        ctrl->total_bytes_written += size;
    }

    /* Update tracked region */
    for (uint32_t i = 0; i < ctrl->active_regions; i++) {
        if (addr >= ctrl->regions[i].base_addr &&
            addr < ctrl->regions[i].base_addr + ctrl->regions[i].size_bytes) {

            ctrl->regions[i].access_count++;
            ctrl->regions[i].last_access_time = get_timestamp_us();

            if (type == 1) {
                ctrl->regions[i].is_dirty = true;
            }

            /* Recalculate hot score */
            ram_monitor_calculate_hot_score(&ctrl->regions[i]);
            break;
        }
    }
}

/* ===========================
 * Hot Score Calculation
 * =========================== */

uint8_t ram_monitor_calculate_hot_score(rm_tracked_region_t *region)
{
    if (!region) return 0;

    uint32_t now = get_timestamp_us();
    uint32_t age = now - region->last_access_time;

    /* Hot score based on access frequency and recency */
    uint32_t freq_score = (region->access_count > 1000) ? 100 : (region->access_count / 10);
    uint32_t recency_score = (age < 1000) ? 100 : (age < 10000) ? 50 : (age < 100000) ? 25 : 10;

    region->hot_score = (uint8_t)((freq_score + recency_score) / 2);
    if (region->hot_score > 255) region->hot_score = 255;

    return region->hot_score;
}

/* ===========================
 * Region Queries
 * =========================== */

int ram_monitor_get_hot_regions(rm_control_block_t *ctrl, rm_tracked_region_t *out, uint32_t max_out)
{
    if (!ctrl || !out) return -1;

    int count = 0;

    for (uint32_t i = 0; i < ctrl->active_regions && count < max_out; i++) {
        if (ctrl->regions[i].hot_score >= 200) {  /* Hot threshold */
            memcpy(&out[count], &ctrl->regions[i], sizeof(rm_tracked_region_t));
            count++;
        }
    }

    ctrl->hot_regions = count;
    return count;
}

int ram_monitor_get_cold_regions(rm_control_block_t *ctrl, rm_tracked_region_t *out, uint32_t max_out)
{
    if (!ctrl || !out) return -1;

    int count = 0;

    for (uint32_t i = 0; i < ctrl->active_regions && count < max_out; i++) {
        if (ctrl->regions[i].hot_score < 50) {  /* Cold threshold */
            memcpy(&out[count], &ctrl->regions[i], sizeof(rm_tracked_region_t));
            count++;
        }
    }

    ctrl->cold_regions = count;
    return count;
}

int ram_monitor_get_history(rm_control_block_t *ctrl, rm_access_entry_t *out, uint32_t count)
{
    if (!ctrl || !out) return -1;

    if (count > ctrl->history_count) {
        count = ctrl->history_count;
    }

    uint32_t start = (ctrl->history_head >= count) ? (ctrl->history_head - count) : (RM_MAX_HISTORY_ENTRIES - (count - ctrl->history_head));

    for (uint32_t i = 0; i < count; i++) {
        uint32_t idx = (start + i) % RM_MAX_HISTORY_ENTRIES;
        memcpy(&out[i], &ctrl->history[idx], sizeof(rm_access_entry_t));
    }

    return count;
}

bool ram_monitor_is_tracked(rm_control_block_t *ctrl, uint64_t addr)
{
    if (!ctrl) return false;

    return (ram_monitor_get_region(ctrl, addr) != NULL);
}

rm_tracked_region_t* ram_monitor_get_region(rm_control_block_t *ctrl, uint64_t addr)
{
    if (!ctrl) return NULL;

    for (uint32_t i = 0; i < ctrl->active_regions; i++) {
        if (addr >= ctrl->regions[i].base_addr &&
            addr < ctrl->regions[i].base_addr + ctrl->regions[i].size_bytes) {
            return &ctrl->regions[i];
        }
    }

    return NULL;
}

/* ===========================
 * Statistics
 * =========================== */

void ram_monitor_print_stats(const rm_control_block_t *ctrl)
{
    if (!ctrl) return;

    /* Pseudo-code for serial output:
     *
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "=== RAM Monitor Statistics ===\n");
     * printk(BIOS_INFO, "RAM: %llu MB, Tracked: %llu MB (%u%%)\n",
     *        ctrl->ram_size / (1024*1024),
     *        ctrl->total_tracked_bytes / (1024*1024),
     *        ctrl->tracked_percentage);
     * printk(BIOS_INFO, "Active Regions: %u\n", ctrl->active_regions);
     * printk(BIOS_INFO, "Hot Regions: %u, Cold Regions: %u\n",
     *        ctrl->hot_regions, ctrl->cold_regions);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Reads: %llu, Writes: %llu\n",
     *        ctrl->total_reads, ctrl->total_writes);
     * printk(BIOS_INFO, "Bytes Read: %llu MB, Written: %llu MB\n",
     *        ctrl->total_bytes_read / (1024*1024),
     *        ctrl->total_bytes_written / (1024*1024));
     * printk(BIOS_INFO, "History Entries: %u\n", ctrl->history_count);
     */
}
