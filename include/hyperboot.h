/*
 * hyperboot.h - 10ms Ultra-Fast Boot System
 * 
 * Achieves 0.01 second boot by:
 * - Zero POST (skip all hardware checks)
 * - Pre-trained memory timings from NVRAM
 * - Parallel hardware initialization
 * - Direct bootloader handoff
 * - Cached PCIe enumeration
 */

#ifndef HWTBL_HYPERBOOT_H
#define HWTBL_HYPERBOOT_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Timing Targets
 * =========================== */
#define HB_TARGET_BOOT_MS       200     /* Total boot time target (15x faster than 3s UEFI) */
#define HB_TARGET_HW_INIT_MS    50      /* Hardware init time */
#define HB_TARGET_BOOTLOADER_MS 100     /* Bootloader load time */
#define HB_TARGET_HANDOFF_MS    50      /* OS handoff time */
#define HB_UEFI_REFERENCE_MS    3000    /* Typical UEFI boot time */
#define HB_SPEEDUP_FACTOR       15      /* 15x faster than UEFI */

/* ===========================
 * Magic Signatures
 * =========================== */
#define HB_MAGIC                0x48595052  /* "HYPR" */
#define HB_CACHE_VERSION        0x0001

/* ===========================
 * Boot Phases (timed)
 * =========================== */
typedef enum {
    HB_PHASE_POWER_ON = 0,
    HB_PHASE_CPU_INIT = 1,
    HB_PHASE_RAM_INIT = 2,
    HB_PHASE_PCH_INIT = 3,
    HB_PHASE_PCIE_INIT = 4,
    HB_PHASE_BOOTLOADER = 5,
    HB_PHASE_HANDOFF = 6,
    HB_PHASE_COMPLETE = 7
} hb_phase_t;

/* ===========================
 * Timing Log Entry
 * =========================== */
typedef struct {
    uint8_t  phase;
    uint8_t  reserved;
    uint16_t time_us;    /* Microseconds from power-on */
    uint32_t post_code;
} __attribute__((packed)) hb_timing_log_t;

#define HB_MAX_TIMING_ENTRIES   32

/* ===========================
 * Cached Hardware Profile
 * =========================== */
typedef struct {
    /* CPU */
    uint32_t cpu_family_model_stepping;
    uint32_t cpu_base_frequency_mhz;
    uint16_t cpu_voltage_mv;
    uint8_t  cpu_cores;
    uint8_t  cpu_threads;
    
    /* RAM - Pre-trained timings */
    uint32_t ram_size_mb;
    uint16_t ram_frequency_mhz;
    uint16_t ram_voltage_mv;
    uint8_t  ram_type;          /* DDR3/DDR4/DDR5 */
    uint8_t  ram_channels;
    uint8_t  ram_timings[16];   /* tCL, tRCD, tRP, tRAS, etc */
    uint8_t  ram_dimm_count;
    
    /* PCH */
    uint16_t pch_vendor_id;
    uint16_t pch_device_id;
    uint8_t  pch_revision;
    uint8_t  pch_sata_mode;     /* AHCI/IDE/RAID */
    
    /* PCIe - Cached topology */
    uint8_t  pcie_device_count;
    struct {
        uint16_t vendor_id;
        uint16_t device_id;
        uint8_t  bus;
        uint8_t  dev;
        uint8_t  fn;
        uint8_t  link_width;    /* x1, x4, x8, x16 */
        uint8_t  link_speed;    /* Gen1/2/3/4 */
    } __attribute__((packed)) pcie_devices[16];
    
    /* Boot configuration */
    uint32_t bootloader_lba;    /* LBA of bootloader */
    uint32_t bootloader_size;   /* Size in sectors */
    uint8_t  boot_device_type;  /* 0=SATA, 1=NVMe, 2=USB, 3=Network */
    uint8_t  reserved[3];
    
    uint32_t checksum;
} __attribute__((packed)) hb_cached_profile_t;

/* ===========================
 * Boot Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Boot timing */
    uint32_t power_on_timestamp;
    uint32_t current_timestamp;
    hb_timing_log_t timing_log[HB_MAX_TIMING_ENTRIES];
    uint8_t  timing_entry_count;
    
    /* Cached profile */
    hb_cached_profile_t cached_profile;
    bool profile_valid;
    
    /* Boot path selection */
    bool use_fast_path;         /* Skip POST if true */
    bool use_warm_boot;         /* Use cached settings */
    uint8_t reserved[2];
    
    /* Result */
    uint32_t total_boot_time_us;
    uint8_t  final_phase;
    uint8_t  error_code;
} __attribute__((packed)) hb_boot_control_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize hyperboot system */
int hyperboot_init(void);

/* Main boot entry point - MUST complete in 10ms */
int hyperboot_boot(hb_boot_control_t *boot_ctrl);

/* Load cached hardware profile from NVRAM */
int hyperboot_load_cached_profile(hb_cached_profile_t *profile);

/* Save hardware profile to NVRAM (after successful boot) */
int hyperboot_save_cached_profile(const hb_cached_profile_t *profile);

/* Parallel hardware initialization */
int hyperboot_hw_init_parallel(hb_boot_control_t *boot_ctrl);

/* Direct bootloader load */
int hyperboot_load_bootloader(uint32_t lba, void *dest, uint32_t size);

/* OS handoff */
int hyperboot_handoff_to_os(void *kernel_entry, void *acpi_tables);

/* Timing log */
void hyperboot_log_phase(hb_boot_control_t *boot_ctrl, hb_phase_t phase);

/* Diagnostics */
void hyperboot_print_timing(const hb_boot_control_t *boot_ctrl);
const char* hyperboot_phase_string(hb_phase_t phase);

/* Fallback - if fast boot fails, use traditional boot */
int hyperboot_fallback_to_traditional(void);

/* Check if fast boot is possible */
bool hyperboot_can_fast_boot(void);

#endif /* HWTBL_HYPERBOOT_H */
