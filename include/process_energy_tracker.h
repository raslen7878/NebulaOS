#ifndef __PROCESS_ENERGY_TRACKER_H__
#define __PROCESS_ENERGY_TRACKER_H__

#include <types.h>

#define MAX_TRACKED_PROCESSES 512
#define ENERGY_SAMPLE_INTERVAL 100  /* milliseconds */

/* Process energy tracking structure */
typedef struct {
    uint32_t pid;                   /* Process ID */
    uint32_t uid;                   /* User ID */
    char name[64];                  /* Process name */
    uint32_t cpu_cycles;            /* CPU cycles consumed */
    uint32_t memory_pages;          /* Memory pages allocated */
    uint32_t io_operations;         /* I/O operations */
    uint64_t total_energy_uj;       /* Total energy in micro-Joules */
    uint32_t power_mw;              /* Current power consumption in mW */
    uint32_t last_update_time;      /* Last update timestamp */
    uint8_t active;                 /* Is process active */
} process_energy_t;

/* Global energy tracking data */
typedef struct {
    process_energy_t processes[MAX_TRACKED_PROCESSES];
    uint32_t process_count;
    uint64_t system_total_energy;
    uint32_t sampling_rate;
    uint8_t enabled;
} energy_tracker_t;

/* Function declarations */
int process_energy_init(void);
void process_energy_enable(void);
void process_energy_disable(void);

/* Process tracking */
int process_energy_register(uint32_t pid, uint32_t uid, const char *name);
void process_energy_unregister(uint32_t pid);
void process_energy_update(uint32_t pid, uint32_t cpu_cycles, uint32_t memory_pages, uint32_t io_ops);

/* Energy calculations */
uint64_t process_energy_calculate(process_energy_t *proc);
uint32_t process_energy_get_power(uint32_t pid);
uint64_t process_energy_total(void);

/* Reporting */
void process_energy_dump_stats(void);
void process_energy_dump_top_consumers(uint32_t count);
uint64_t process_energy_get_by_pid(uint32_t pid);
uint64_t process_energy_get_by_name(const char *name);

/* Optimization */
void process_energy_optimize_pid(uint32_t pid);
void process_energy_throttle_pid(uint32_t pid);
void process_energy_profile_workload(const char *label);

/* Energy attribution */
typedef struct {
    uint32_t kernel_energy;
    uint32_t user_energy;
    uint32_t io_energy;
    uint32_t memory_energy;
    uint32_t thermal_energy;
} energy_attribution_t;

energy_attribution_t process_energy_attribute(uint32_t pid);

#endif /* __PROCESS_ENERGY_TRACKER_H__ */
