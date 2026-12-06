#ifndef __ACPI_DRIVER_H__
#define __ACPI_DRIVER_H__

#include <types.h>

#define ACPI_TABLE_SIGNATURE_RSDP 0x20445352  /* "RSD " */
#define ACPI_TABLE_SIGNATURE_FADT 0x54414446  /* "FADT" */
#define ACPI_TABLE_SIGNATURE_DSDT 0x54445344  /* "DSDT" */
#define ACPI_MAX_DEVICES 128

/* ACPI C-State (CPU idle states) */
typedef struct {
    uint8_t cstate;                 /* C0, C1, C2, C3, C4, C5, C6 */
    uint32_t latency_us;            /* Exit latency in microseconds */
    uint32_t power_mw;              /* Power consumption in mW */
    uint8_t supported;              /* Is this state supported */
} acpi_cstate_t;

/* ACPI P-State (Performance/frequency states) */
typedef struct {
    uint32_t frequency_mhz;         /* Core frequency in MHz */
    uint32_t voltage_mv;            /* Core voltage in mV */
    uint32_t power_mw;              /* Power consumption in mW */
    uint8_t supported;              /* Is this state supported */
} acpi_pstate_t;

/* ACPI CPU info */
typedef struct {
    uint32_t cpu_id;
    uint8_t online;
    acpi_cstate_t cstates[8];       /* C0-C6 states */
    acpi_pstate_t pstates[16];      /* P-states for frequency scaling */
    uint32_t current_pstate;
    uint32_t current_cstate;
    uint32_t temperature_celsius;
    uint64_t power_consumed_mj;     /* Total power in milli-joules */
} acpi_cpu_t;

/* ACPI device info */
typedef struct {
    char device_id[32];
    uint8_t power_state;            /* 0=On, 1=Standby, 2=Sleep, 3=Off */
    uint32_t power_mw;
    uint8_t can_power_manage;
} acpi_device_t;

/* ACPI system info */
typedef struct {
    uint32_t num_cpus;
    acpi_cpu_t cpus[4];
    uint32_t num_devices;
    acpi_device_t devices[ACPI_MAX_DEVICES];
    uint8_t acpi_version;
    uint8_t fixed_feature_flags;
} acpi_info_t;

/* Function declarations */
int acpi_init(void);
int acpi_detect(void);

/* CPU power management */
int acpi_cpu_set_frequency(uint32_t cpu_id, uint32_t frequency_mhz);
uint32_t acpi_cpu_get_frequency(uint32_t cpu_id);
int acpi_cpu_set_cstate(uint32_t cpu_id, uint8_t cstate);
uint8_t acpi_cpu_get_cstate(uint32_t cpu_id);
uint32_t acpi_cpu_get_temperature(uint32_t cpu_id);
uint64_t acpi_cpu_get_power_consumed(uint32_t cpu_id);

/* Device power management */
int acpi_device_enable(const char *device_id);
int acpi_device_disable(const char *device_id);
int acpi_device_standby(const char *device_id);
int acpi_device_set_power_state(const char *device_id, uint8_t state);
uint8_t acpi_device_get_power_state(const char *device_id);

/* Power profile management */
typedef enum {
    ACPI_PROFILE_PERFORMANCE = 0,
    ACPI_PROFILE_BALANCED = 1,
    ACPI_PROFILE_POWER_SAVER = 2,
    ACPI_PROFILE_CUSTOM = 3
} acpi_power_profile_t;

int acpi_set_power_profile(acpi_power_profile_t profile);
acpi_power_profile_t acpi_get_power_profile(void);

/* System power states */
typedef enum {
    ACPI_SYSTEM_STATE_S0 = 0,       /* Normal operation */
    ACPI_SYSTEM_STATE_S1 = 1,       /* Sleep with quick resume */
    ACPI_SYSTEM_STATE_S3 = 3,       /* Suspend to RAM */
    ACPI_SYSTEM_STATE_S4 = 4,       /* Suspend to disk (hibernation) */
    ACPI_SYSTEM_STATE_S5 = 5        /* Soft power-off */
} acpi_system_state_t;

int acpi_set_system_state(acpi_system_state_t state);
acpi_system_state_t acpi_get_system_state(void);

/* Thermal management */
int acpi_thermal_get_temperature(void);
int acpi_thermal_set_limit(uint32_t limit_celsius);
int acpi_thermal_enable_passive_cooling(void);
int acpi_thermal_enable_active_cooling(void);

/* Event handling */
typedef void (*acpi_event_callback_t)(uint32_t event_type, void *data);
int acpi_register_event_handler(uint32_t event_type, acpi_event_callback_t callback);

/* Status and info */
acpi_info_t acpi_get_info(void);
void acpi_dump_info(void);
void acpi_dump_cpu_states(void);
void acpi_dump_device_states(void);

#endif /* __ACPI_DRIVER_H__ */
