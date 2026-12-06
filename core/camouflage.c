/*
 * camouflage.c - Hardware Camouflage & Decoy System Implementation
 * 
 * Intercepts ALL hardware queries and returns fake but convincing data
 */

#include "camouflage.h"
#include <string.h>

/* ===========================
 * Internal State
 * =========================== */
static bool g_camo_initialized = false;

/* ===========================
 * Helper: Simple PRNG
 * =========================== */

static uint32_t camo_rand(uint32_t *seed)
{
    *seed = (*seed * 1103515245 + 12345) & 0x7fffffff;
    return *seed;
}

static uint32_t camo_rand_range(uint32_t *seed, uint32_t min, uint32_t max)
{
    return min + (camo_rand(seed) % (max - min + 1));
}

/* ===========================
 * Initialize
 * =========================== */

int camouflage_init(camo_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    memset(ctrl, 0, sizeof(camo_control_block_t));
    
    ctrl->magic = CAMO_MAGIC;
    ctrl->version = 0x0001;
    ctrl->current_profile_id = 0xFF;
    ctrl->camouflage_active = false;
    ctrl->real_info_blocked = false;
    ctrl->random_seed = 0x12345678;
    ctrl->dynamic_temperatures = 1;
    ctrl->dynamic_fan_speed = 1;
    ctrl->uptime_faked = 1;
    
    g_camo_initialized = true;
    
    return 0;
}

/* ===========================
 * Load Profile
 * =========================== */

int camouflage_load_profile(camo_control_block_t *ctrl,
                             camo_profile_type_t profile_type)
{
    if (!ctrl) return -1;
    
    switch (profile_type) {
        case CAMO_PROFILE_OLD_PC:
            memcpy(&ctrl->active_profile, &CAMO_PROFILE_OLD_OFFICE_PC,
                   sizeof(camo_decoy_profile_t));
            ctrl->current_profile_id = 0;
            break;
            
        case CAMO_PROFILE_LAPTOP:
            memcpy(&ctrl->active_profile, &CAMO_PROFILE_GENERIC_LAPTOP,
                   sizeof(camo_decoy_profile_t));
            ctrl->current_profile_id = 1;
            break;
            
        default:
            /* Default to old office PC */
            memcpy(&ctrl->active_profile, &CAMO_PROFILE_OLD_OFFICE_PC,
                   sizeof(camo_decoy_profile_t));
            ctrl->current_profile_id = 0;
            break;
    }
    
    return 0;
}

int camouflage_load_custom_profile(camo_control_block_t *ctrl,
                                    const camo_decoy_profile_t *profile)
{
    if (!ctrl || !profile) return -1;
    
    memcpy(&ctrl->active_profile, profile, sizeof(camo_decoy_profile_t));
    ctrl->current_profile_id = 7;  /* Custom */
    
    return 0;
}

/* ===========================
 * Activate/Deactivate
 * =========================== */

int camouflage_activate(camo_control_block_t *ctrl)
{
    if (!ctrl || ctrl->current_profile_id == 0xFF) return -1;
    
    ctrl->camouflage_active = true;
    ctrl->real_info_blocked = true;
    ctrl->activation_time_ms = 0;  /* Would use real timestamp */
    
    return 0;
}

int camouflage_deactivate(camo_control_block_t *ctrl)
{
    if (!ctrl) return -1;
    
    ctrl->camouflage_active = false;
    ctrl->real_info_blocked = false;
    
    return 0;
}

/* ===========================
 * Query Interception Functions
 * =========================== */

int camouflage_get_cpu_info(const camo_control_block_t *ctrl,
                            uint8_t *family, uint8_t *model,
                            uint8_t *stepping, uint8_t *cores)
{
    if (!ctrl || !ctrl->camouflage_active) return -1;
    
    ((camo_control_block_t *)ctrl)->total_queries_intercepted++;
    ((camo_control_block_t *)ctrl)->cpu_queries++;
    
    if (family) *family = ctrl->active_profile.cpu_family;
    if (model) *model = ctrl->active_profile.cpu_model;
    if (stepping) *stepping = ctrl->active_profile.cpu_stepping;
    if (cores) *cores = ctrl->active_profile.cpu_cores;
    
    return 0;
}

int camouflage_get_ram_info(const camo_control_block_t *ctrl,
                            uint32_t *size_mb, uint8_t *type)
{
    if (!ctrl || !ctrl->camouflage_active) return -1;
    
    ((camo_control_block_t *)ctrl)->total_queries_intercepted++;
    ((camo_control_block_t *)ctrl)->ram_queries++;
    
    if (size_mb) *size_mb = ctrl->active_profile.ram_size_mb;
    if (type) *type = ctrl->active_profile.ram_type;
    
    return 0;
}

int camouflage_get_mac_address(const camo_control_block_t *ctrl,
                                uint8_t *mac, uint32_t len)
{
    if (!ctrl || !ctrl->camouflage_active || !mac) return -1;
    if (len < CAMO_MAC_ADDR_LEN) return -2;
    
    ((camo_control_block_t *)ctrl)->total_queries_intercepted++;
    ((camo_control_block_t *)ctrl)->network_queries++;
    
    memcpy(mac, ctrl->active_profile.mac_address, CAMO_MAC_ADDR_LEN);
    
    return 0;
}

int camouflage_get_serial(const camo_control_block_t *ctrl,
                           char *buffer, uint32_t len)
{
    if (!ctrl || !ctrl->camouflage_active || !buffer) return -1;
    
    ((camo_control_block_t *)ctrl)->total_queries_intercepted++;
    
    strncpy(buffer, ctrl->active_profile.serial_number, len - 1);
    buffer[len - 1] = '\0';
    
    return 0;
}

int camouflage_get_temperature(const camo_control_block_t *ctrl,
                                uint8_t *cpu_temp, uint8_t *pch_temp)
{
    if (!ctrl || !ctrl->camouflage_active) return -1;
    
    ((camo_control_block_t *)ctrl)->total_queries_intercepted++;
    ((camo_control_block_t *)ctrl)->thermal_queries++;
    
    camo_control_block_t *mutable_ctrl = (camo_control_block_t *)ctrl;
    
    if (cpu_temp) {
        *cpu_temp = ctrl->active_profile.cpu_temp_c;
        
        /* Add slight random variation to look more realistic */
        if (ctrl->dynamic_temperatures) {
            int32_t variation = (int32_t)(camo_rand(&mutable_ctrl->random_seed) % 5) - 2;
            *cpu_temp = (uint8_t)((int32_t)*cpu_temp + variation);
        }
    }
    
    if (pch_temp) {
        *pch_temp = ctrl->active_profile.pch_temp_c;
        
        if (ctrl->dynamic_temperatures) {
            int32_t variation = (int32_t)(camo_rand(&mutable_ctrl->random_seed) % 5) - 2;
            *pch_temp = (uint8_t)((int32_t)*pch_temp + variation);
        }
    }
    
    return 0;
}

int camouflage_get_firmware_version(const camo_control_block_t *ctrl,
                                     uint16_t *major, uint16_t *minor)
{
    if (!ctrl || !ctrl->camouflage_active) return -1;
    
    ((camo_control_block_t *)ctrl)->total_queries_intercepted++;
    ((camo_control_block_t *)ctrl)->firmware_queries++;
    
    if (major) *major = ctrl->active_profile.firmware_version_major;
    if (minor) *minor = ctrl->active_profile.firmware_version_minor;
    
    return 0;
}

/* ===========================
 * Dynamic Randomization
 * =========================== */

int camouflage_randomize_dynamic(camo_control_block_t *ctrl)
{
    if (!ctrl || !ctrl->camouflage_active) return -1;
    
    /* Slightly vary fan speed */
    if (ctrl->dynamic_fan_speed) {
        int32_t variation = (int32_t)(camo_rand(&ctrl->random_seed) % 100) - 50;
        int32_t new_fan = (int32_t)ctrl->active_profile.fan_rpm + variation;
        
        /* Clamp to reasonable range */
        if (new_fan < 800) new_fan = 800;
        if (new_fan > 4000) new_fan = 4000;
        
        ctrl->active_profile.fan_rpm = (uint16_t)new_fan;
    }
    
    return 0;
}

/* ===========================
 * Status Functions
 * =========================== */

bool camouflage_is_active(const camo_control_block_t *ctrl)
{
    if (!ctrl) return false;
    return ctrl->camouflage_active;
}

int camouflage_get_stats(const camo_control_block_t *ctrl,
                          uint32_t *total, uint32_t *cpu,
                          uint32_t *ram, uint32_t *network)
{
    if (!ctrl) return -1;
    
    if (total) *total = ctrl->total_queries_intercepted;
    if (cpu) *cpu = ctrl->cpu_queries;
    if (ram) *ram = ctrl->ram_queries;
    if (network) *network = ctrl->network_queries;
    
    return 0;
}

void camouflage_print_profile(const camo_control_block_t *ctrl)
{
    if (!ctrl) return;
    
    /* Pseudo-code for serial output:
     * 
     * printk(BIOS_INFO, "\n=== Active Decoy Profile ===\n");
     * printk(BIOS_INFO, "Profile ID: %u\n", ctrl->current_profile_id);
     * printk(BIOS_INFO, "Camouflage Active: %s\n", 
     *        ctrl->camouflage_active ? "YES" : "NO");
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "CPU: %s\n", ctrl->active_profile.cpu_brand_string);
     * printk(BIOS_INFO, "  Family/Model/Stepping: %d/%d/%d\n",
     *        ctrl->active_profile.cpu_family,
     *        ctrl->active_profile.cpu_model,
     *        ctrl->active_profile.cpu_stepping);
     * printk(BIOS_INFO, "  Cores: %d\n", ctrl->active_profile.cpu_cores);
     * printk(BIOS_INFO, "  Base Freq: %u MHz\n", 
     *        ctrl->active_profile.cpu_base_frequency_mhz);
     * printk(BIOS_INFO, "  Max Freq: %u MHz\n",
     *        ctrl->active_profile.cpu_max_frequency_mhz);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "RAM: %u MB %s @ %u MHz\n",
     *        ctrl->active_profile.ram_size_mb,
     *        ctrl->active_profile.ram_type == 2 ? "DDR2" :
     *        ctrl->active_profile.ram_type == 3 ? "DDR3" : "DDR4",
     *        ctrl->active_profile.ram_frequency_mhz);
     * printk(BIOS_INFO, "  Channels: %d, DIMMs: %d\n",
     *        ctrl->active_profile.ram_channels,
     *        ctrl->active_profile.dimm_count);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Disk: %u GB %s (%s)\n",
     *        ctrl->active_profile.disk_size_gb,
     *        ctrl->active_profile.disk_type == 0 ? "HDD" : "SSD",
     *        ctrl->active_profile.disk_model);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
     *        ctrl->active_profile.mac_address[0],
     *        ctrl->active_profile.mac_address[1],
     *        ctrl->active_profile.mac_address[2],
     *        ctrl->active_profile.mac_address[3],
     *        ctrl->active_profile.mac_address[4],
     *        ctrl->active_profile.mac_address[5]);
     * printk(BIOS_INFO, "WiFi: %s, BT: %s, Ethernet: %s\n",
     *        ctrl->active_profile.has_wifi ? "YES" : "NO",
     *        ctrl->active_profile.has_bluetooth ? "YES" : "NO",
     *        ctrl->active_profile.has_ethernet ? "YES" : "NO");
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "GPU: %s\n", ctrl->active_profile.gpu_name);
     * printk(BIOS_INFO, "  Vendor/Device: 0x%04X/0x%04X\n",
     *        ctrl->active_profile.gpu_vendor_id,
     *        ctrl->active_profile.gpu_device_id);
     * printk(BIOS_INFO, "  VRAM: %u MB\n", ctrl->active_profile.gpu_memory_mb);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Serial: %s\n", ctrl->active_profile.serial_number);
     * printk(BIOS_INFO, "Motherboard: %s\n", ctrl->active_profile.motherboard_model);
     * printk(BIOS_INFO, "Firmware: %s %s v%d.%d\n",
     *        ctrl->active_profile.firmware_vendor,
     *        ctrl->active_profile.bios_version,
     *        ctrl->active_profile.firmware_version_major,
     *        ctrl->active_profile.firmware_version_minor);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Thermal:\n");
     * printk(BIOS_INFO, "  CPU Temp: %u°C\n", ctrl->active_profile.cpu_temp_c);
     * printk(BIOS_INFO, "  PCH Temp: %u°C\n", ctrl->active_profile.pch_temp_c);
     * printk(BIOS_INFO, "  Fan Speed: %u RPM\n", ctrl->active_profile.fan_rpm);
     * printk(BIOS_INFO, "  TDP: %u W\n", ctrl->active_profile.tdp_w);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Intercepted Queries: %u\n",
     *        ctrl->total_queries_intercepted);
     */
}
