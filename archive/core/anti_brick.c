/*
 * anti_brick.c - Anti-Brick Recovery System Implementation
 * 
 * Dell 9010 Protection System
 * Prevents permanent boot failures by auto-recovery
 */

#include "anti_brick.h"
#include "hwtbl_ai.h"
#include <string.h>

/* ===========================
 * Internal State
 * =========================== */
static nvram_boot_record_t g_boot_record;
static boot_watchdog_t g_watchdog;
static bool g_initialized = false;

/* Simulated NVRAM storage (in real firmware, this would be CMOS/Flash) */
static nvram_boot_record_t simulated_nvram;

/* ===========================
 * CRC32 Implementation (Simple)
 * =========================== */
static uint32_t crc32_table[256];
static bool crc_table_initialized = false;

static void crc32_init_table(void)
{
    if (crc_table_initialized) return;
    
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t crc = i;
        for (int j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0);
        }
        crc32_table[i] = crc;
    }
    crc_table_initialized = true;
}

static uint32_t crc32_calculate(const void *data, int len)
{
    crc32_init_table();
    
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFF;
    
    for (int i = 0; i < len; i++) {
        crc = (crc >> 8) ^ crc32_table[(crc ^ p[i]) & 0xFF];
    }
    
    return crc ^ 0xFFFFFFFF;
}

/* ===========================
 * NVRAM Access (Simplified for Firmware)
 * =========================== */

int anti_brick_nvram_read(nvram_boot_record_t *record)
{
    if (!record) return -1;
    
    /* Use simulated NVRAM for testing */
    memcpy(record, &simulated_nvram, sizeof(nvram_boot_record_t));
    
    /* Validate magic */
    if (record->magic != AB_MAGIC) {
        return -1;  /* No valid record found */
    }
    
    /* Validate checksum */
    uint32_t stored_crc = record->checksum;
    record->checksum = 0;
    uint32_t calc_crc = crc32_calculate(record, sizeof(nvram_boot_record_t));
    
    if (stored_crc != calc_crc) {
        return -2;  /* Corrupted record */
    }
    
    return 0;
}

int anti_brick_nvram_write(const nvram_boot_record_t *record)
{
    if (!record) return -1;
    
    /* Create a copy to calculate checksum */
    nvram_boot_record_t write_record;
    memcpy(&write_record, record, sizeof(nvram_boot_record_t));
    write_record.checksum = 0;
    write_record.checksum = crc32_calculate(&write_record, sizeof(nvram_boot_record_t));
    
    /* Write to simulated NVRAM */
    memcpy(&simulated_nvram, &write_record, sizeof(nvram_boot_record_t));
    
    return 0;
}

/* ===========================
 * Initialization
 * =========================== */

int anti_brick_init(void)
{
    if (g_initialized) return 0;
    
    memset(&g_boot_record, 0, sizeof(nvram_boot_record_t));
    memset(&g_watchdog, 0, sizeof(boot_watchdog_t));
    
    /* Try to load existing record */
    int ret = anti_brick_nvram_read(&g_boot_record);
    
    if (ret != 0) {
        /* No valid record - create new one */
        g_boot_record.magic = AB_MAGIC;
        g_boot_record.consecutive_failures = 0;
        g_boot_record.boot_state = BOOT_STATE_NORMAL;
        g_boot_record.safe_mode_active = 0;
        g_boot_record.total_boot_attempts = 0;
        g_boot_record.total_failures = 0;
        g_boot_record.total_successes = 0;
        
        /* Save defaults */
        safe_mode_defaults_t defaults;
        anti_brick_get_dell9010_safe_defaults(&defaults);
        g_boot_record.saved_cpu_voltage = defaults.cpu_voltage_mv;
        g_boot_record.saved_ram_freq = defaults.ram_freq_mhz;
        g_boot_record.saved_cpu_freq = defaults.cpu_freq_mhz;
        g_boot_record.saved_power_profile = defaults.power_profile;
        g_boot_record.saved_tdp_limit = defaults.tdp_limit_w;
        g_boot_record.saved_fan_profile = defaults.fan_speed_percent;
        
        anti_brick_nvram_write(&g_boot_record);
    }
    
    g_boot_record.total_boot_attempts++;
    g_boot_record.last_boot_time_ms = 0;  /* Would read from RTC */
    
    /* Write updated record */
    anti_brick_nvram_write(&g_boot_record);
    
    g_initialized = true;
    
    return 0;
}

/* ===========================
 * Boot Success/Failure Tracking
 * =========================== */

int anti_brick_boot_success(void)
{
    if (!g_initialized) anti_brick_init();
    
    g_boot_record.total_successes++;
    g_boot_record.consecutive_failures = 0;  /* Reset counter */
    g_boot_record.boot_state = BOOT_STATE_RECOVERED;
    g_boot_record.safe_mode_active = 0;
    
    anti_brick_nvram_write(&g_boot_record);
    
    return 0;
}

int anti_brick_boot_failure(void)
{
    if (!g_initialized) anti_brick_init();
    
    g_boot_record.total_failures++;
    g_boot_record.consecutive_failures++;
    
    /* Update state based on failure count */
    if (g_boot_record.consecutive_failures >= AB_MAX_FAILURES) {
        g_boot_record.boot_state = BOOT_STATE_CRITICAL;
        g_boot_record.safe_mode_active = AB_SAFE_MODE_FLAG;
    } else if (g_boot_record.consecutive_failures == 2) {
        g_boot_record.boot_state = BOOT_STATE_SECOND_FAIL;
    } else if (g_boot_record.consecutive_failures == 1) {
        g_boot_record.boot_state = BOOT_STATE_FIRST_FAIL;
    }
    
    anti_brick_nvram_write(&g_boot_record);
    
    return 0;
}

/* ===========================
 * Recovery Decision
 * =========================== */

bool anti_brick_should_recover(void)
{
    if (!g_initialized) anti_brick_init();
    
    return (g_boot_record.consecutive_failures >= AB_MAX_FAILURES) ||
           (g_boot_record.safe_mode_active == AB_SAFE_MODE_FLAG);
}

boot_state_t anti_brick_get_state(void)
{
    if (!g_initialized) anti_brick_init();
    return (boot_state_t)g_boot_record.boot_state;
}

uint8_t anti_brick_get_failure_count(void)
{
    if (!g_initialized) anti_brick_init();
    return g_boot_record.consecutive_failures;
}

/* ===========================
 * Safe Mode Defaults for Dell 9010
 * =========================== */

void anti_brick_get_dell9010_safe_defaults(safe_mode_defaults_t *defaults)
{
    if (!defaults) return;
    
    memset(defaults, 0, sizeof(safe_mode_defaults_t));
    
    /* Dell OptiPlex 9010 - Ivy Bridge Q77
     * Conservative settings guaranteed to boot */
    
    /* CPU: Intel Core i5-3470 (example) */
    defaults->cpu_freq_mhz = 3200;      /* Base clock, no turbo */
    defaults->cpu_voltage_mv = 1100;    /* 1.1V stock */
    
    /* RAM: DDR3-1600 JEDEC */
    defaults->ram_freq_mhz = 1333;      /* Downclock to 1333 for safety */
    defaults->ram_voltage_mv = 1500;    /* 1.5V standard DDR3 */
    
    /* PCH: Intel Q77 */
    defaults->pch_voltage_mv = 1050;    /* 1.05V */
    
    /* Power/Thermal */
    defaults->power_profile = 0;        /* Balanced */
    defaults->tdp_limit_w = 77;         /* Stock TDP for i5-3470 */
    defaults->fan_speed_percent = 60;   /* Fixed 60% */
    defaults->c_state_max = 1;          /* C0/C1 only */
    
    /* Disable advanced features */
    defaults->disable_turbo = 1;        /* No turbo */
    defaults->disable_ht = 1;           /* No hyperthreading */
    defaults->disable_pcie_aspm = 1;    /* No ASPM */
    defaults->disable_xhci = 0;         /* Keep USB 3.0 */
    defaults->disable_audio = 0;        /* Keep audio */
    defaults->disable_sata_ahci = 0;    /* Keep AHCI */
}

int anti_brick_load_safe_mode(safe_mode_defaults_t *defaults)
{
    if (!defaults) return -1;
    
    anti_brick_get_dell9010_safe_defaults(defaults);
    
    return 0;
}

int anti_brick_apply_safe_mode(void)
{
    safe_mode_defaults_t defaults;
    anti_brick_load_safe_mode(&defaults);
    
    /* Update boot record */
    g_boot_record.safe_mode_active = AB_SAFE_MODE_FLAG;
    g_boot_record.boot_state = BOOT_STATE_SAFE_MODE;
    g_boot_record.saved_cpu_voltage = defaults.cpu_voltage_mv;
    g_boot_record.saved_ram_freq = defaults.ram_freq_mhz;
    g_boot_record.saved_cpu_freq = defaults.cpu_freq_mhz;
    g_boot_record.saved_power_profile = defaults.power_profile;
    g_boot_record.saved_tdp_limit = defaults.tdp_limit_w;
    g_boot_record.saved_fan_profile = defaults.fan_speed_percent;
    
    anti_brick_nvram_write(&g_boot_record);
    
    /* In real implementation, this would:
     * 1. Set CPU voltage/frequency via MSR
     * 2. Configure RAM timing via MCHBAR
     * 3. Set fan speed via EC/SIO
     * 4. Disable turbo/HT via MSR
     * 5. Disable ASPM via PCI config
     */
    
    return 0;
}

/* ===========================
 * Watchdog Functions
 * =========================== */

int anti_brick_watchdog_start(uint32_t timeout_ms)
{
    g_watchdog.timeout_ms = timeout_ms;
    g_watchdog.start_time_ms = 0;  /* Would read from RTC/TSC */
    g_watchdog.armed = true;
    g_watchdog.triggered = false;
    
    /* In real implementation, would set up hardware watchdog timer */
    /* For example, on x86, could use HPET or APIC timer */
    
    return 0;
}

int anti_brick_watchdog_pet(void)
{
    if (!g_watchdog.armed) return -1;
    
    /* Reset the watchdog timer */
    g_watchdog.start_time_ms = 0;  /* Would read current time */
    g_watchdog.triggered = false;
    
    /* In real implementation, would write to watchdog register */
    /* For example: outb(0x01, WATCHDOG_RESET_PORT); */
    
    return 0;
}

bool anti_brick_watchdog_expired(void)
{
    if (!g_watchdog.armed) return false;
    
    /* Check if timeout has elapsed */
    uint32_t current_ms = 0;  /* Would read from RTC/TSC */
    uint32_t elapsed = current_ms - g_watchdog.start_time_ms;
    
    if (elapsed >= g_watchdog.timeout_ms) {
        g_watchdog.triggered = true;
        
        /* Trigger recovery action */
        anti_brick_boot_failure();
        
        return true;
    }
    
    return false;
}

/* ===========================
 * Diagnostics
 * =========================== */

const char* anti_brick_state_string(boot_state_t state)
{
    switch (state) {
        case BOOT_STATE_NORMAL:      return "Normal";
        case BOOT_STATE_FIRST_FAIL:  return "First Failure";
        case BOOT_STATE_SECOND_FAIL: return "Second Failure";
        case BOOT_STATE_CRITICAL:    return "Critical - Recovery Needed";
        case BOOT_STATE_SAFE_MODE:   return "Safe Mode Active";
        case BOOT_STATE_RECOVERED:   return "Recovered";
        default:                     return "Unknown";
    }
}

void anti_brick_print_status(void)
{
    if (!g_initialized) anti_brick_init();
    
    /* In real firmware, this would print to serial/console */
    /* Pseudo-code for diagnostics:
     * 
     * printk(BIOS_INFO, "=== Anti-Brick Status ===\n");
     * printk(BIOS_INFO, "State: %s\n", anti_brick_state_string(g_boot_record.boot_state));
     * printk(BIOS_INFO, "Consecutive Failures: %d/%d\n", 
     *        g_boot_record.consecutive_failures, AB_MAX_FAILURES);
     * printk(BIOS_INFO, "Total Attempts: %u\n", g_boot_record.total_boot_attempts);
     * printk(BIOS_INFO, "Total Successes: %u\n", g_boot_record.total_successes);
     * printk(BIOS_INFO, "Total Failures: %u\n", g_boot_record.total_failures);
     * printk(BIOS_INFO, "Safe Mode: %s\n", 
     *        g_boot_record.safe_mode_active == AB_SAFE_MODE_FLAG ? "YES" : "NO");
     */
}

/* ===========================
 * Emergency Recovery
 * =========================== */

int anti_brick_emergency_reset(void)
{
    /* Clear all NVRAM data */
    g_boot_record.magic = 0;
    anti_brick_nvram_write(&g_boot_record);
    
    /* Force reboot with CMOS clear equivalent */
    /* In real implementation:
     * 1. Reset all MSRs to defaults
     * 2. Clear MCHBAR settings
     * 3. Reset PCI config
     * 4. Issue cold reset
     */
    
    /* Simulate emergency actions */
    g_boot_record.consecutive_failures = 0;
    g_boot_record.safe_mode_active = 0;
    g_boot_record.boot_state = BOOT_STATE_NORMAL;
    
    /* Clear encryption keys and sensitive data */
    memset(&g_boot_record.saved_cpu_voltage, 0, sizeof(safe_mode_defaults_t));
    
    anti_brick_nvram_write(&g_boot_record);
    
    /* In real firmware, this would trigger a hardware reset */
    /* For example: outb(0xFE, 0x64); // Keyboard controller reset */
    
    return 0;
}
