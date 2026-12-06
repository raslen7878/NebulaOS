/*
 * camouflage.c - Hardware Camouflage & Decoy System Implementation
 * 
 * Intercepts ALL hardware queries and returns fake but convincing data
 */

#include "camouflage.h"
#include "../../include/string.h"
#include "../../include/serial.h"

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

    serial_write("\n=== Active Decoy Profile ===\n");
    serial_write("Profile ID: ");
    serial_write_dec(ctrl->current_profile_id);
    serial_putchar('\n');
    serial_write("Camouflage Active: ");
    serial_write(ctrl->camouflage_active ? "YES\n" : "NO\n");
    serial_write("\n");
    serial_write("CPU: ");
    serial_write(ctrl->active_profile.cpu_brand_string);
    serial_putchar('\n');
    serial_write("  Family/Model/Stepping: ");
    serial_write_dec(ctrl->active_profile.cpu_family);
    serial_putchar('/');
    serial_write_dec(ctrl->active_profile.cpu_model);
    serial_putchar('/');
    serial_write_dec(ctrl->active_profile.cpu_stepping);
    serial_putchar('\n');
    serial_write("  Cores: ");
    serial_write_dec(ctrl->active_profile.cpu_cores);
    serial_putchar('\n');
    serial_write("  Base Freq: ");
    serial_write_dec(ctrl->active_profile.cpu_base_frequency_mhz);
    serial_write(" MHz\n");
    serial_write("  Max Freq: ");
    serial_write_dec(ctrl->active_profile.cpu_max_frequency_mhz);
    serial_write(" MHz\n\n");

    serial_write("RAM: ");
    serial_write_dec(ctrl->active_profile.ram_size_mb);
    serial_write(" MB ");
    serial_write(ctrl->active_profile.ram_type == 2 ? "DDR2" :
                 ctrl->active_profile.ram_type == 3 ? "DDR3" : "DDR4");
    serial_write(" @ ");
    serial_write_dec(ctrl->active_profile.ram_frequency_mhz);
    serial_write(" MHz\n");
    serial_write("  Channels: ");
    serial_write_dec(ctrl->active_profile.ram_channels);
    serial_write(", DIMMs: ");
    serial_write_dec(ctrl->active_profile.dimm_count);
    serial_putchar('\n');
    serial_write("\n");

    serial_write("Disk: ");
    serial_write_dec(ctrl->active_profile.disk_size_gb);
    serial_write(" GB ");
    serial_write(ctrl->active_profile.disk_type == 0 ? "HDD" : "SSD");
    serial_write(" (");
    serial_write(ctrl->active_profile.disk_model);
    serial_write(")\n\n");

    serial_write("MAC: ");
    serial_write_hex(ctrl->active_profile.mac_address[0]);
    serial_write(":");
    serial_write_hex(ctrl->active_profile.mac_address[1]);
    serial_write(":");
    serial_write_hex(ctrl->active_profile.mac_address[2]);
    serial_write(":");
    serial_write_hex(ctrl->active_profile.mac_address[3]);
    serial_write(":");
    serial_write_hex(ctrl->active_profile.mac_address[4]);
    serial_write(":");
    serial_write_hex(ctrl->active_profile.mac_address[5]);
    serial_putchar('\n');
    serial_write("WiFi: ");
    serial_write(ctrl->active_profile.has_wifi ? "YES" : "NO");
    serial_write(", BT: ");
    serial_write(ctrl->active_profile.has_bluetooth ? "YES" : "NO");
    serial_write(", Ethernet: ");
    serial_write(ctrl->active_profile.has_ethernet ? "YES" : "NO");
    serial_putchar('\n');
    serial_write("\n");

    serial_write("GPU: ");
    serial_write(ctrl->active_profile.gpu_name);
    serial_putchar('\n');
    serial_write("  Vendor/Device: 0x");
    serial_write_hex(ctrl->active_profile.gpu_vendor_id);
    serial_write("/0x");
    serial_write_hex(ctrl->active_profile.gpu_device_id);
    serial_putchar('\n');
    serial_write("  VRAM: ");
    serial_write_dec(ctrl->active_profile.gpu_memory_mb);
    serial_write(" MB\n\n");

    serial_write("Serial: ");
    serial_write(ctrl->active_profile.serial_number);
    serial_putchar('\n');
    serial_write("Motherboard: ");
    serial_write(ctrl->active_profile.motherboard_model);
    serial_putchar('\n');
    serial_write("Firmware: ");
    serial_write(ctrl->active_profile.firmware_vendor);
    serial_write(" ");
    serial_write(ctrl->active_profile.bios_version);
    serial_write(" v");
    serial_write_dec(ctrl->active_profile.firmware_version_major);
    serial_putchar('.');
    serial_write_dec(ctrl->active_profile.firmware_version_minor);
    serial_putchar('\n');
    serial_write("\nThermal:\n");
    serial_write("  CPU Temp: ");
    serial_write_dec(ctrl->active_profile.cpu_temp_c);
    serial_write("C\n");
    serial_write("  PCH Temp: ");
    serial_write_dec(ctrl->active_profile.pch_temp_c);
    serial_write("C\n");
    serial_write("  Fan Speed: ");
    serial_write_dec(ctrl->active_profile.fan_rpm);
    serial_write(" RPM\n");
    serial_write("  TDP: ");
    serial_write_dec(ctrl->active_profile.tdp_w);
    serial_write(" W\n\n");
    serial_write("Intercepted Queries: ");
    serial_write_dec(ctrl->total_queries_intercepted);
    serial_putchar('\n');
}
