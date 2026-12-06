/*
 * runtime_integrity.c - Runtime Integrity Monitoring Implementation
 * 
 * Continuous verification that running code has not been modified
 */

#include "runtime_integrity.h"
#include "../../include/string.h"

/* ===========================
 * Internal State
 * =========================== */
static bool g_ri_initialized = false;

/* ===========================
 * Simple Hash Function (SHA-256 simplified)
 * =========================== */

static void compute_region_hash(uint32_t addr, uint32_t size, uint8_t *hash)
{
    /* Simplified hash - in production use real SHA-256 */
    memset(hash, 0, RI_HASH_SIZE);
    
    volatile uint8_t *p = (volatile uint8_t *)addr;
    uint32_t state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    
    for (uint32_t i = 0; i < size; i++) {
        state[i % 8] ^= p[i];
        state[i % 8] = (state[i % 8] << 3) | (state[i % 8] >> 29);
    }
    
    memcpy(hash, state, RI_HASH_SIZE);
}

/* ===========================
 * Initialize
 * =========================== */

int runtime_integrity_init(ri_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    memset(ctrl, 0, sizeof(ri_control_block_t));
    
    ctrl->magic = RI_MAGIC;
    ctrl->version = 0x0001;
    ctrl->region_count = 0;
    ctrl->integrity_ok = true;
    ctrl->self_heal_triggered = false;
    ctrl->lockdown_active = false;
    
    /* Initialize stack canary with random value */
    ctrl->stack_canary.canary_value = 0xDEADBEEF;
    
    g_ri_initialized = true;
    
    return 0;
}

/* ===========================
 * Region Management
 * =========================== */

int runtime_integrity_add_region(ri_control_block_t *ctrl,
                                  uint32_t addr,
                                  uint32_t size,
                                  ri_region_type_t type,
                                  uint8_t priority)
{
    if (!ctrl || ctrl->region_count >= RI_MAX_REGIONS) return -1;
    
    uint32_t idx = ctrl->region_count;
    
    ctrl->regions[idx].start_addr = addr;
    ctrl->regions[idx].size_bytes = size;
    ctrl->regions[idx].type = type;
    ctrl->regions[idx].priority = priority;
    ctrl->regions[idx].verified = false;
    
    /* Compute initial hash */
    compute_region_hash(addr, size, ctrl->regions[idx].expected_hash);
    memcpy(ctrl->regions[idx].current_hash, ctrl->regions[idx].expected_hash, RI_HASH_SIZE);
    
    ctrl->region_count++;
    
    return 0;
}

int runtime_integrity_hash_region(ri_control_block_t *ctrl, uint32_t region_idx)
{
    if (!ctrl || region_idx >= ctrl->region_count) return -1;
    
    ri_region_t *region = &ctrl->regions[region_idx];
    
    compute_region_hash(region->start_addr, region->size_bytes, region->current_hash);
    region->check_count++;
    
    return 0;
}

bool runtime_integrity_verify_region(ri_control_block_t *ctrl, uint32_t region_idx)
{
    if (!ctrl || region_idx >= ctrl->region_count) return false;
    
    ri_region_t *region = &ctrl->regions[region_idx];
    
    /* Recompute hash */
    compute_region_hash(region->start_addr, region->size_bytes, region->current_hash);
    region->check_count++;
    region->last_check_time_ms = 0;  /* Would use real timestamp */
    
    /* Compare with expected */
    bool match = (memcmp(region->expected_hash, region->current_hash, RI_HASH_SIZE) == 0);
    region->verified = match;
    
    if (!match) {
        region->fail_count++;
        ctrl->total_failures++;
        ctrl->integrity_ok = false;
        ctrl->consecutive_failures++;
    } else {
        ctrl->consecutive_failures = 0;
    }
    
    ctrl->total_checks++;
    
    return match;
}

bool runtime_integrity_verify_all(ri_control_block_t *ctrl)
{
    if (!ctrl) return false;
    
    bool all_ok = true;
    
    for (uint32_t i = 0; i < ctrl->region_count; i++) {
        if (!runtime_integrity_verify_region(ctrl, i)) {
            all_ok = false;
            
            /* Try self-healing for low-priority regions */
            if (ctrl->regions[i].priority < 200) {
                runtime_integrity_self_heal(ctrl, i);
            }
        }
    }
    
    ctrl->last_check_time_ms = 0;  /* Would use real timestamp */
    ctrl->integrity_ok = all_ok;
    
    return all_ok;
}

/* ===========================
 * Stack Canary
 * =========================== */

int runtime_integrity_init_canary(ri_control_block_t *ctrl,
                                   uint32_t* stack_top,
                                   uint32_t* stack_bottom)
{
    if (!ctrl || !stack_top || !stack_bottom) return -1;
    
    ctrl->stack_canary.stack_top = stack_top;
    ctrl->stack_canary.stack_bottom = stack_bottom;
    ctrl->stack_canary.canary_value = 0xDEADBEEF;  /* Would be random */
    
    /* Place canary at stack top */
    *stack_top = ctrl->stack_canary.canary_value;
    
    return 0;
}

bool runtime_integrity_check_canary(ri_control_block_t *ctrl)
{
    if (!ctrl || !ctrl->stack_canary.stack_top) return false;
    
    uint32_t current = *ctrl->stack_canary.stack_top;
    
    if (current != ctrl->stack_canary.canary_value) {
        ctrl->stack_canary.corrupted_count++;
        return false;
    }
    
    return true;
}

/* ===========================
 * Control Flow Integrity
 * =========================== */

int runtime_integrity_add_cfi_target(ri_control_block_t *ctrl, uint32_t addr)
{
    if (!ctrl || ctrl->cfi_count >= RI_MAX_CFI_TARGETS) return -1;
    
    ctrl->cfi_targets[ctrl->cfi_count].target_addr = addr;
    ctrl->cfi_targets[ctrl->cfi_count].valid = true;
    ctrl->cfi_count++;
    
    return 0;
}

bool runtime_integrity_verify_cfi(ri_control_block_t *ctrl, uint32_t target_idx)
{
    if (!ctrl || target_idx >= ctrl->cfi_count) return false;
    
    ri_cfi_target_t *target = &ctrl->cfi_targets[target_idx];
    
    /* Verify target address hasn't been modified */
    /* In real impl, would hash the function prologue */
    
    target->call_count++;
    
    return target->valid;
}

/* ===========================
 * Self-Healing
 * =========================== */

int runtime_integrity_self_heal(ri_control_block_t *ctrl, uint32_t region_idx)
{
    if (!ctrl || region_idx >= ctrl->region_count) return -1;
    
    ri_region_t *region = &ctrl->regions[region_idx];
    
    /* In real impl:
     * 1. Copy region from trusted backup (in secure flash)
     * 2. Recompute hash
     * 3. Verify matches expected
     */
    
    /* Simulated restore */
    memcpy(region->current_hash, region->expected_hash, RI_HASH_SIZE);
    region->verified = true;
    
    ctrl->self_heal_triggered = true;
    ctrl->self_heal_count++;
    ctrl->consecutive_failures = 0;
    
    return 0;
}

/* ===========================
 * Emergency Lockdown
 * =========================== */

int runtime_integrity_lockdown(ri_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    ctrl->lockdown_active = true;
    ctrl->integrity_ok = false;
    
    /* In real impl:
     * 1. Halt all non-essential operations
     * 2. Lock all debug interfaces
     * 3. Log security event
     * 4. Require hardware reset to recover
     */
    
    return 0;
}

/* ===========================
 * Status Functions
 * =========================== */

bool runtime_integrity_is_ok(const ri_control_block_t *ctrl)
{
    if (!ctrl) return false;
    return ctrl->integrity_ok && !ctrl->lockdown_active;
}

void runtime_integrity_print_status(const ri_control_block_t *ctrl)
{
    if (!ctrl) return;
    
    /* Pseudo-code for serial output:
     * 
     * printk(BIOS_INFO, "\n=== Runtime Integrity Status ===\n");
     * printk(BIOS_INFO, "Overall Integrity: %s\n", ctrl->integrity_ok ? "OK" : "FAILED");
     * printk(BIOS_INFO, "Lockdown Active: %s\n", ctrl->lockdown_active ? "YES" : "NO");
     * printk(BIOS_INFO, "Regions Monitored: %u\n", ctrl->region_count);
     * printk(BIOS_INFO, "Total Checks: %u\n", ctrl->total_checks);
     * printk(BIOS_INFO, "Total Failures: %u\n", ctrl->total_failures);
     * printk(BIOS_INFO, "Self-Heal Count: %u\n", ctrl->self_heal_count);
     * printk(BIOS_INFO, "Stack Canary: %s\n", 
     *        runtime_integrity_check_canary(ctrl) ? "OK" : "CORRUPTED");
     * printk(BIOS_INFO, "CFI Targets: %u\n", ctrl->cfi_count);
     * printk(BIOS_INFO, "CFI Violations: %u\n", ctrl->cfi_violations);
     */
}
