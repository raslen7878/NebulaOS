/*
 * anti_brick.h - Anti-Brick / Safe Mode Recovery System
 * 
 * Protects hwtbl firmware from boot failures
 * Auto-recovers after 3 consecutive failures
 * Essential for Dell 9010 and similar hardware
 */

#ifndef HWTBL_ANTI_BRICK_H
#define HWTBL_ANTI_BRICK_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define AB_MAGIC            0xAB51C0DE  /* "ABrick" signature */
#define AB_MAX_FAILURES     3           /* Failures before recovery */
#define AB_BOOT_TIMEOUT_MS  5000        /* 5 seconds boot timeout */
#define AB_NVRAM_ADDR       0xFFF00000  /* Top of 4GB for NVRAM storage */
#define AB_SAFE_MODE_FLAG   0x5AFE  /* Safe mode signature (16-bit) */

/* ===========================
 * Boot State Machine
 * =========================== */
typedef enum {
    BOOT_STATE_NORMAL = 0,      /* Normal boot */
    BOOT_STATE_FIRST_FAIL = 1,  /* First failure detected */
    BOOT_STATE_SECOND_FAIL = 2, /* Second failure */
    BOOT_STATE_CRITICAL = 3,    /* Third failure - trigger recovery */
    BOOT_STATE_SAFE_MODE = 4,   /* Running in safe mode */
    BOOT_STATE_RECOVERED = 5    /* Successfully recovered */
} boot_state_t;

/* ===========================
 * NVRAM Persistence Structure
 * =========================== */
typedef struct {
    uint32_t magic;                 /* Must be AB_MAGIC */
    uint8_t  consecutive_failures;  /* Counter of failed boots */
    uint8_t  boot_state;            /* Current boot state */
    uint16_t safe_mode_active;      /* 0x5AFE if safe mode is active */
    
    /* Timestamp tracking */
    uint32_t last_boot_time_ms;     /* Last boot attempt timestamp */
    uint32_t total_boot_attempts;   /* Total attempts (success + fail) */
    uint32_t total_failures;        /* Total failures ever */
    uint32_t total_successes;       /* Total successes ever */
    
    /* Safe mode settings backup */
    uint32_t saved_cpu_voltage;     /* Backup of last known good voltage */
    uint32_t saved_ram_freq;        /* Backup of RAM frequency */
    uint32_t saved_cpu_freq;        /* Backup of CPU frequency */
    uint8_t  saved_power_profile;   /* Backup of power profile */
    uint8_t  saved_tdp_limit;       /* Backup of TDP limit */
    uint8_t  saved_fan_profile;     /* Backup of fan profile */
    uint8_t  reserved_nv[13];       /* Padding to 64 bytes */
    
    uint32_t checksum;              /* CRC32 of the structure */
} __attribute__((packed)) nvram_boot_record_t;

/* ===========================
 * Safe Mode Defaults
 * =========================== */
typedef struct {
    /* Ultra-conservative settings */
    uint32_t cpu_freq_mhz;          /* Base CPU clock (no turbo) */
    uint32_t ram_freq_mhz;          /* JEDEC standard speed */
    uint16_t cpu_voltage_mv;        /* Stock voltage */
    uint16_t ram_voltage_mv;        /* Stock voltage */
    uint16_t pch_voltage_mv;        /* Stock PCH voltage */
    
    /* Power/Thermal */
    uint8_t  power_profile;         /* Always balanced */
    uint8_t  tdp_limit_w;           /* Conservative TDP */
    uint8_t  fan_speed_percent;     /* Fixed 60% fan speed */
    uint8_t  c_state_max;           /* Limit to C1 only */
    
    /* Hardware disable list */
    uint8_t  disable_turbo;         /* Disable CPU turbo */
    uint8_t  disable_ht;            /* Disable hyperthreading */
    uint8_t  disable_pcie_aspm;     /* Disable PCIe power saving */
    uint8_t  disable_xhci;          /* Disable USB 3.0 if problematic */
    uint8_t  disable_audio;         /* Disable audio if issues */
    uint8_t  disable_sata_ahci;     /* Use IDE mode */
    uint8_t  reserved_defaults[10];
} __attribute__((packed)) safe_mode_defaults_t;

/* ===========================
 * Boot Watchdog
 * =========================== */
typedef struct {
    uint32_t start_time_ms;
    uint32_t timeout_ms;
    bool     armed;
    bool     triggered;
} boot_watchdog_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize anti-brick system */
int anti_brick_init(void);

/* Mark boot as successful (call after OS loads) */
int anti_brick_boot_success(void);

/* Mark boot as failed (call before reset/recovery) */
int anti_brick_boot_failure(void);

/* Check if recovery is needed */
bool anti_brick_should_recover(void);

/* Get current boot state */
boot_state_t anti_brick_get_state(void);

/* Get failure count */
uint8_t anti_brick_get_failure_count(void);

/* Load safe mode defaults */
int anti_brick_load_safe_mode(safe_mode_defaults_t *defaults);

/* Apply safe mode settings to hardware */
int anti_brick_apply_safe_mode(void);

/* Watchdog functions */
int anti_brick_watchdog_start(uint32_t timeout_ms);
int anti_brick_watchdog_pet(void);
bool anti_brick_watchdog_expired(void);

/* NVRAM read/write helpers */
int anti_brick_nvram_read(nvram_boot_record_t *record);
int anti_brick_nvram_write(const nvram_boot_record_t *record);

/* Diagnostics */
const char* anti_brick_state_string(boot_state_t state);
void anti_brick_print_status(void);

/* Emergency recovery */
int anti_brick_emergency_reset(void);

/* Get safe mode defaults for Dell 9010 */
void anti_brick_get_dell9010_safe_defaults(safe_mode_defaults_t *defaults);

#endif /* HWTBL_ANTI_BRICK_H */
