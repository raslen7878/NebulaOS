/*
 * camouflage.h - Hardware Camouflage & Decoy System
 * 
 * Revolutionary: Provides FAKE but convincing hardware information
 * to ANY external query (OS, servers, attackers, diagnostics)
 * 
 * The REAL hardware is completely hidden behind a decoy facade
 * 
 * Features:
 * - Fake CPU model/family/stepping
 * - Fake RAM size and configuration
 * - Fake serial numbers and UUIDs
 * - Fake MAC addresses
 * - Fake firmware versions
 * - Fake TPM measurements
 * - Fake thermal/power data
 * - Multiple decoy profiles (old PC, server, etc.)
 */

#ifndef HWTBL_CAMOUFLAGE_H
#define HWTBL_CAMOUFLAGE_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define CAMO_MAGIC              0x43414D4F  /* "CAMO" */
#define CAMO_MAX_PROFILES       8
#define CAMO_MAX_STRING_LEN     64
#define CAMO_MAC_ADDR_LEN       6
#define CAMO_UUID_LEN           16
#define CAMO_SERIAL_LEN         32

/* ===========================
 * Decoy Profile Types
 * =========================== */
typedef enum {
    CAMO_PROFILE_OLD_PC = 0,      /* Pentium 4 era */
    CAMO_PROFILE_OFFICE_PC = 1,   /* Basic office PC */
    CAMO_PROFILE_SERVER = 2,      /* Old server */
    CAMO_PROFILE_LAPTOP = 3,      /* Generic laptop */
    CAMO_PROFILE_CUSTOM = 7       /* User-defined */
} camo_profile_type_t;

/* ===========================
 * Decoy Hardware Profile
 * =========================== */
typedef struct {
    /* CPU Decoy */
    uint8_t  cpu_family;
    uint8_t  cpu_model;
    uint8_t  cpu_stepping;
    uint8_t  cpu_cores;
    uint32_t cpu_base_frequency_mhz;
    uint32_t cpu_max_frequency_mhz;
    char     cpu_brand_string[CAMO_MAX_STRING_LEN];
    
    /* RAM Decoy */
    uint32_t ram_size_mb;
    uint8_t  ram_type;          /* DDR2/DDR3/DDR4 */
    uint8_t  ram_channels;
    uint8_t  dimm_count;
    uint32_t ram_frequency_mhz;
    
    /* Storage Decoy */
    uint32_t disk_size_gb;
    uint8_t  disk_type;         /* HDD/SSD */
    char     disk_model[CAMO_MAX_STRING_LEN];
    
    /* Network Decoy */
    uint8_t  mac_address[CAMO_MAC_ADDR_LEN];
    uint8_t  has_wifi;
    uint8_t  has_ethernet;
    uint8_t  has_bluetooth;
    
    /* GPU Decoy */
    uint16_t gpu_vendor_id;
    uint16_t gpu_device_id;
    char     gpu_name[CAMO_MAX_STRING_LEN];
    uint32_t gpu_memory_mb;
    
    /* Identifiers */
    char     serial_number[CAMO_SERIAL_LEN];
    char     uuid[CAMO_UUID_LEN];
    char     motherboard_model[CAMO_MAX_STRING_LEN];
    
    /* Firmware Decoy */
    uint16_t firmware_version_major;
    uint16_t firmware_version_minor;
    char     firmware_vendor[CAMO_MAX_STRING_LEN];
    char     bios_version[CAMO_MAX_STRING_LEN];
    
    /* Thermal/Power Decoy */
    uint8_t  cpu_temp_c;
    uint8_t  pch_temp_c;
    uint16_t cpu_voltage_mv;
    uint16_t tdp_w;
    uint16_t fan_rpm;
    
    /* TPM/Security Decoy */
    uint8_t  tpm_version;
    uint8_t  secure_boot_enabled;
    uint8_t  reserved[14];
} __attribute__((packed)) camo_decoy_profile_t;

/* ===========================
 * Pre-defined Profiles
 * =========================== */

/* Profile 1: Old Office PC (2008 era) */
static const camo_decoy_profile_t CAMO_PROFILE_OLD_OFFICE_PC = {
    .cpu_family = 6,
    .cpu_model = 15,
    .cpu_stepping = 13,
    .cpu_cores = 2,
    .cpu_base_frequency_mhz = 2400,
    .cpu_max_frequency_mhz = 2400,
    .cpu_brand_string = "Intel Core 2 Duo E7200 @ 2.53GHz",
    
    .ram_size_mb = 2048,
    .ram_type = 2,  /* DDR2 */
    .ram_channels = 2,
    .dimm_count = 2,
    .ram_frequency_mhz = 800,
    
    .disk_size_gb = 160,
    .disk_type = 0,  /* HDD */
    .disk_model = "ST3160815AS",
    
    .mac_address = {0x00, 0x1A, 0x4B, 0x12, 0x34, 0x56},
    .has_wifi = 0,
    .has_ethernet = 1,
    .has_bluetooth = 0,
    
    .gpu_vendor_id = 0x8086,
    .gpu_device_id = 0x29C2,
    .gpu_name = "Intel G33 Integrated Graphics",
    .gpu_memory_mb = 256,
    
    .serial_number = "MXL8350G7K",
    .uuid = {0},
    .motherboard_model = "HP Compaq dc7800",
    
    .firmware_version_major = 1,
    .firmware_version_minor = 25,
    .firmware_vendor = "Hewlett-Packard",
    .bios_version = "786G2 v1.25",
    
    .cpu_temp_c = 42,
    .pch_temp_c = 38,
    .cpu_voltage_mv = 1150,
    .tdp_w = 65,
    .fan_rpm = 1800,
    
    .tpm_version = 0,  /* No TPM */
    .secure_boot_enabled = 0,
};

/* Profile 2: Generic Laptop (2015 era) */
static const camo_decoy_profile_t CAMO_PROFILE_GENERIC_LAPTOP = {
    .cpu_family = 6,
    .cpu_model = 69,
    .cpu_stepping = 1,
    .cpu_cores = 4,
    .cpu_base_frequency_mhz = 1600,
    .cpu_max_frequency_mhz = 2600,
    .cpu_brand_string = "Intel Core i5-4200U @ 1.60GHz",
    
    .ram_size_mb = 8192,
    .ram_type = 3,  /* DDR3 */
    .ram_channels = 2,
    .dimm_count = 2,
    .ram_frequency_mhz = 1600,
    
    .disk_size_gb = 256,
    .disk_type = 1,  /* SSD */
    .disk_model = "Samsung SSD 850 EVO 256GB",
    
    .mac_address = {0x3C, 0x97, 0x0E, 0xAA, 0xBB, 0xCC},
    .has_wifi = 1,
    .has_ethernet = 1,
    .has_bluetooth = 1,
    
    .gpu_vendor_id = 0x8086,
    .gpu_device_id = 0x0A16,
    .gpu_name = "Intel HD Graphics 4400",
    .gpu_memory_mb = 1024,
    
    .serial_number = "5CD450F2XY",
    .uuid = {0},
    .motherboard_model = "HP ProBook 450 G1",
    
    .firmware_version_major = 1,
    .firmware_version_minor = 12,
    .firmware_vendor = "Hewlett-Packard",
    .bios_version = "L71 Ver. 01.12",
    
    .cpu_temp_c = 55,
    .pch_temp_c = 48,
    .cpu_voltage_mv = 950,
    .tdp_w = 15,
    .fan_rpm = 2400,
    
    .tpm_version = 1,  /* TPM 1.2 */
    .secure_boot_enabled = 1,
};

/* ===========================
 * Camouflage Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Active profile */
    camo_decoy_profile_t active_profile;
    uint8_t  current_profile_id;
    uint8_t  profile_locked;
    
    /* Query statistics */
    uint32_t total_queries_intercepted;
    uint32_t cpu_queries;
    uint32_t ram_queries;
    uint32_t disk_queries;
    uint32_t network_queries;
    uint32_t thermal_queries;
    uint32_t firmware_queries;
    
    /* Randomization */
    uint32_t random_seed;
    uint8_t  dynamic_temperatures;  /* Vary temps slightly */
    uint8_t  dynamic_fan_speed;     /* Vary fan speed */
    uint8_t  uptime_faked;          /* Fake system uptime */
    uint8_t  reserved;
    
    /* Status */
    bool     camouflage_active;
    bool     real_info_blocked;
    uint32_t activation_time_ms;
    uint32_t uptime_ms;
    
    uint32_t reserved2[16];
} __attribute__((packed)) camo_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize camouflage system */
int camouflage_init(camo_control_block_t *ctrl);

/* Load a decoy profile */
int camouflage_load_profile(camo_control_block_t *ctrl,
                             camo_profile_type_t profile_type);

/* Load custom decoy profile */
int camouflage_load_custom_profile(camo_control_block_t *ctrl,
                                    const camo_decoy_profile_t *profile);

/* Activate camouflage (intercept all queries) */
int camouflage_activate(camo_control_block_t *ctrl);

/* Deactivate camouflage (show real info) */
int camouflage_deactivate(camo_control_block_t *ctrl);

/* Get decoy CPU info (instead of real) */
int camouflage_get_cpu_info(const camo_control_block_t *ctrl,
                            uint8_t *family, uint8_t *model,
                            uint8_t *stepping, uint8_t *cores);

/* Get decoy RAM info (instead of real) */
int camouflage_get_ram_info(const camo_control_block_t *ctrl,
                            uint32_t *size_mb, uint8_t *type);

/* Get decoy MAC address (instead of real) */
int camouflage_get_mac_address(const camo_control_block_t *ctrl,
                                uint8_t *mac, uint32_t len);

/* Get decoy serial number (instead of real) */
int camouflage_get_serial(const camo_control_block_t *ctrl,
                           char *buffer, uint32_t len);

/* Get decoy temperature (instead of real) */
int camouflage_get_temperature(const camo_control_block_t *ctrl,
                                uint8_t *cpu_temp, uint8_t *pch_temp);

/* Get decoy firmware version (instead of real) */
int camouflage_get_firmware_version(const camo_control_block_t *ctrl,
                                     uint16_t *major, uint16_t *minor);

/* Randomize decoy values slightly (make it look more real) */
int camouflage_randomize_dynamic(camo_control_block_t *ctrl);

/* Print decoy profile (for debugging) */
void camouflage_print_profile(const camo_control_block_t *ctrl);

/* Get query statistics */
int camouflage_get_stats(const camo_control_block_t *ctrl,
                          uint32_t *total, uint32_t *cpu,
                          uint32_t *ram, uint32_t *network);

/* Check if camouflage is active */
bool camouflage_is_active(const camo_control_block_t *ctrl);

#endif /* HWTBL_CAMOUFLAGE_H */
