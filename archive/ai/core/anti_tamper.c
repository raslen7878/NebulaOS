/*
 * anti_tamper.c - Anti-Tamper & Memory Encryption Implementation
 * 
 * Physical tamper detection and memory encryption system
 */

#include "anti_tamper.h"
#include "../../include/string.h"

/* ===========================
 * Internal State
 * =========================== */
static bool g_at_initialized = false;

/* ===========================
 * Simple AES-like Encryption (Simplified)
 * =========================== */

static void aes_encrypt_block(const uint8_t *key, uint8_t *data, uint32_t size)
{
    /* Simplified XOR-based encryption
     * In production, use real AES-256 implementation */
    
    for (uint32_t i = 0; i < size; i++) {
        data[i] ^= key[i % AT_ENCRY_KEY_SIZE];
        data[i] = (data[i] << 4) | (data[i] >> 4);
        data[i] ^= key[(i + 7) % AT_ENCRY_KEY_SIZE];
    }
}

static void aes_decrypt_block(const uint8_t *key, uint8_t *data, uint32_t size)
{
    /* Decryption (symmetric for simplified version) */
    for (uint32_t i = 0; i < size; i++) {
        data[i] ^= key[(i + 7) % AT_ENCRY_KEY_SIZE];
        data[i] = (data[i] >> 4) | (data[i] << 4);
        data[i] ^= key[i % AT_ENCRY_KEY_SIZE];
    }
}

/* ===========================
 * Initialize
 * =========================== */

int anti_tamper_init(at_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    memset(ctrl, 0, sizeof(at_control_block_t));
    
    ctrl->magic = AT_MAGIC;
    ctrl->version = 0x0001;
    ctrl->sensor_count = 0;
    ctrl->tamper_detected = false;
    ctrl->voltage_ok = true;
    ctrl->clock_ok = true;
    
    /* Default voltage thresholds */
    ctrl->voltage_min_mv = 1000;
    ctrl->voltage_max_mv = 1300;
    ctrl->clock_freq_hz = 3200000000;  /* 3.2 GHz */
    
    /* Initialize encryption key (would be from hardware RNG) */
    for (int i = 0; i < AT_ENCRY_KEY_SIZE; i++) {
        ctrl->encryption.key[i] = (uint8_t)(i * 17 + 31);
    }
    
    g_at_initialized = true;
    
    return 0;
}

/* ===========================
 * Tamper Sensors
 * =========================== */

int anti_tamper_add_sensor(at_control_block_t *ctrl,
                            at_tamper_type_t type,
                            uint8_t sensitivity)
{
    if (!ctrl || ctrl->sensor_count >= AT_MAX_SENSORS) return -1;
    
    uint32_t idx = ctrl->sensor_count;
    
    ctrl->sensors[idx].type = type;
    ctrl->sensors[idx].active = true;
    ctrl->sensors[idx].sensitivity = sensitivity;
    ctrl->sensor_count++;
    
    return 0;
}

bool anti_tamper_check_all(at_control_block_t *ctrl)
{
    if (!ctrl) return false;
    
    bool all_ok = true;
    
    for (uint32_t i = 0; i < ctrl->sensor_count; i++) {
        if (!ctrl->sensors[i].active) continue;
        
        /* Simulate sensor check
         * In real impl, would read actual hardware sensors */
        
        ctrl->sensors[i].triggered = false;
    }
    
    ctrl->check_count++;
    
    return all_ok;
}

bool anti_tamper_check_voltage(at_control_block_t *ctrl)
{
    if (!ctrl) return false;
    
    /* In real impl, would read ADC and compare to thresholds */
    /* For now, assume OK */
    
    ctrl->voltage_ok = true;
    
    return ctrl->voltage_ok;
}

bool anti_tamper_check_clock(at_control_block_t *ctrl)
{
    if (!ctrl) return false;
    
    /* In real impl, would measure clock frequency */
    /* For now, assume OK */
    
    ctrl->clock_ok = true;
    
    return ctrl->clock_ok;
}

/* ===========================
 * Memory Encryption
 * =========================== */

int anti_tamper_init_encryption(at_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    /* Generate encryption key from hardware RNG */
    /* In real impl: read from TrueRNG or PUF */
    
    ctrl->encryption.encrypted_pages = 0;
    ctrl->encryption.decrypt_count = 0;
    ctrl->encryption.encrypt_count = 0;
    ctrl->encryption.total_bytes_encrypted = 0;
    
    return 0;
}

int anti_tamper_encrypt_page(at_control_block_t *ctrl,
                              uint32_t page_addr,
                              uint32_t size)
{
    if (!ctrl || page_addr == 0 || size == 0) return -1;
    
    /* Encrypt page in-place */
    aes_encrypt_block(ctrl->encryption.key, (uint8_t *)page_addr, size);
    
    ctrl->encryption.encrypted_pages++;
    ctrl->encryption.encrypt_count++;
    ctrl->encryption.total_bytes_encrypted += size;
    
    return 0;
}

int anti_tamper_decrypt_page(at_control_block_t *ctrl,
                              uint32_t page_addr,
                              uint32_t size)
{
    if (!ctrl || page_addr == 0 || size == 0) return -1;
    
    /* Decrypt page in-place */
    aes_decrypt_block(ctrl->encryption.key, (uint8_t *)page_addr, size);
    
    ctrl->encryption.decrypt_count++;
    
    return 0;
}

/* ===========================
 * Debug Lock
 * =========================== */

int anti_tamper_lock_debug(at_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    ctrl->debug_lock.jtag_locked = true;
    ctrl->debug_lock.swd_locked = true;
    ctrl->debug_lock.uart_restricted = true;
    ctrl->debug_lock.lock_timestamp_ms = 0;  /* Would use real timestamp */
    
    /* In real impl:
     * 1. Set DEBUG_AUTH register to disable JTAG/SWD
     * 2. Configure UART to only accept authenticated commands
     * 3. Write lock to one-time programmable fuses
     */
    
    return 0;
}

int anti_tamper_unlock_debug(at_control_block_t *ctrl,
                              const uint8_t *key,
                              uint32_t key_len)
{
    if (!ctrl || !key || key_len == 0) return -1;
    
    /* Verify unlock key
     * In real impl, would use HMAC-SHA256 */
    
    /* Simulated verification */
    bool key_valid = (key_len == 32);  /* Expect 32-byte key */
    
    if (key_valid) {
        ctrl->debug_lock.jtag_locked = false;
        ctrl->debug_lock.swd_locked = false;
        ctrl->debug_lock.uart_restricted = false;
    } else {
        ctrl->debug_lock.unlock_attempts++;
        
        /* Lock permanently after too many attempts */
        if (ctrl->debug_lock.unlock_attempts >= 3) {
            anti_tamper_lock_debug(ctrl);
            /* Also trigger tamper event */
            ctrl->tamper_detected = true;
            ctrl->last_tamper_type = AT_TAMPER_JTAG;
        }
    }
    
    return key_valid ? 0 : -1;
}

/* ===========================
 * Secure Wipe
 * =========================== */

int anti_tamper_trigger_wipe(at_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    ctrl->wipe_pending = true;
    ctrl->wipe_in_progress = false;
    
    return 0;
}

int anti_tamper_perform_wipe(at_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    ctrl->wipe_in_progress = true;
    ctrl->wipe_start_time_ms = 0;  /* Would use real timestamp */
    
    /* In real impl:
     * 1. Overwrite all sensitive memory with random data
     * 2. Overwrite encryption keys
     * 3. Clear all NVRAM
     * 4. Reset to factory state
     * 5. Require hardware reset to recover
     */
    
    /* Simulated wipe */
    ctrl->pages_wiped = ctrl->total_pages;
    ctrl->wipe_pending = false;
    ctrl->wipe_in_progress = false;
    
    return 0;
}

/* ===========================
 * Status Functions
 * =========================== */

bool anti_tamper_is_safe(const at_control_block_t *ctrl)
{
    if (!ctrl) return false;
    
    return !ctrl->tamper_detected && 
           !ctrl->wipe_in_progress &&
           ctrl->voltage_ok &&
           ctrl->clock_ok;
}

at_tamper_type_t anti_tamper_get_last_tamper(const at_control_block_t *ctrl)
{
    if (!ctrl) return AT_TAMPER_CASE_OPEN;
    
    return ctrl->last_tamper_type;
}

void anti_tamper_print_status(const at_control_block_t *ctrl)
{
    if (!ctrl) return;
    
    /* Pseudo-code for serial output:
     * 
     * printk(BIOS_INFO, "\n=== Anti-Tamper Status ===\n");
     * printk(BIOS_INFO, "System Safe: %s\n", anti_tamper_is_safe(ctrl) ? "YES" : "NO");
     * printk(BIOS_INFO, "Tamper Detected: %s\n", ctrl->tamper_detected ? "YES" : "NO");
     * printk(BIOS_INFO, "Sensors Active: %u/%u\n", ctrl->sensor_count, AT_MAX_SENSORS);
     * printk(BIOS_INFO, "Total Tamper Events: %u\n", ctrl->total_tamper_events);
     * printk(BIOS_INFO, "\nEncryption:\n");
     * printk(BIOS_INFO, "  Encrypted Pages: %u\n", ctrl->encryption.encrypted_pages);
     * printk(BIOS_INFO, "  Total Bytes Encrypted: %llu MB\n", 
     *        ctrl->encryption.total_bytes_encrypted / (1024*1024));
     * printk(BIOS_INFO, "\nDebug Lock:\n");
     * printk(BIOS_INFO, "  JTAG: %s\n", ctrl->debug_lock.jtag_locked ? "LOCKED" : "UNLOCKED");
     * printk(BIOS_INFO, "  SWD: %s\n", ctrl->debug_lock.swd_locked ? "LOCKED" : "UNLOCKED");
     * printk(BIOS_INFO, "  UART: %s\n", ctrl->debug_lock.uart_restricted ? "RESTRICTED" : "OPEN");
     * printk(BIOS_INFO, "\nVoltage/Clock:\n");
     * printk(BIOS_INFO, "  Voltage: %s\n", ctrl->voltage_ok ? "OK" : "ANOMALY");
     * printk(BIOS_INFO, "  Clock: %s\n", ctrl->clock_ok ? "OK" : "ANOMALY");
     */
}
