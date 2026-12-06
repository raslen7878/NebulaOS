/*
 *  NebulaOS Smart Power Manager Header
 *
 *  تعريفات إدارة الطاقة الذكية
 */

#ifndef SMART_POWER_MANAGER_H
#define SMART_POWER_MANAGER_H

#include "types.h"

/* Power profiles */
#define POWER_PROFILE_BALANCED      0
#define POWER_PROFILE_PERFORMANCE   1
#define POWER_PROFILE_POWER_SAVE    2
#define POWER_PROFILE_ULTRA_SAVE    3

/* CPU power states */
#define POWER_STATE_C0              0
#define POWER_STATE_C1              1
#define POWER_STATE_C2              2
#define POWER_STATE_C3              3
#define POWER_STATE_C4              4

/* Function declarations */
int smart_power_init(void);
int smart_power_set_profile(int profile);
int smart_power_get_profile(void);
void smart_power_monitor(void *data);
void smart_power_auto_adjust(void);
uint32_t smart_power_predict_usage(int hours_ahead);
void smart_power_set_cpu_frequency(uint32_t mhz);
void smart_power_set_display_brightness(int percentage);
void smart_power_enter_deep_sleep(void);
void smart_power_get_stats(uint32_t *consumption, uint32_t *battery, int *profile);
void smart_power_shutdown(void);

/* Advanced Power Management Functions */
void smart_power_dvfs(uint32_t cpu_load);              /* Dynamic Voltage & Frequency Scaling */
void smart_power_shutdown_cores(int active_cores);    /* Core shutdown */
void smart_power_enable_power_gating(void);           /* Power gating for unused components */
void smart_power_disable_unused_devices(void);        /* Disable unused devices */
void smart_power_predictive_management(void);        /* AI-based predictive management */
void smart_power_thermal_throttling(void);           /* Thermal management */
void smart_power_memory_optimization(void);          /* Memory frequency scaling */
void smart_power_screen_timeout(void);               /* Screen idle timeout */
void smart_power_ultra_power_save(void);             /* Extreme power saving mode */
void smart_power_adaptive_frequency(uint32_t load);  /* Intelligent frequency scaling */
void smart_power_battery_health(void);               /* Battery health protection */
void smart_power_get_stats_extended(void);           /* Extended statistics */

/* Quantum Battery Technology */
void smart_power_quantum_battery_init(void);         /* Initialize quantum battery */
void smart_power_quantum_charge(uint32_t energy);    /* Quantum charging */
uint32_t smart_power_quantum_discharge(uint32_t request); /* Quantum discharge */
void smart_power_quantum_coherence_maintain(void);   /* Maintain quantum coherence */
void smart_power_quantum_tunneling_charge(void);     /* Instant quantum tunneling charge */
void smart_power_quantum_entanglement_sync(void);    /* Quantum entanglement power sync */

/* Wireless Power Transfer */
void smart_power_wireless_init(void);                /* Initialize wireless power */
void smart_power_inductive_coupling_rx(void);        /* Inductive coupling receiver */
void smart_power_microwave_rx(void);                 /* Microwave power receiver */
void smart_power_laser_rx(void);                     /* Laser power receiver */
void smart_power_ambient_harvest(void);              /* Ambient energy harvesting */
void smart_power_wireless_tx(uint32_t power);        /* Wireless power transmission */

/* EXTREME POWER SAVING - Absolute Maximum */
void smart_power_extreme_save_mode(void);            /* Extreme saving: 1 mW */
void smart_power_hibernation_mode(void);             /* Deep hibernation: 0.1 mW */
void smart_power_cpu_clock_gating(void);             /* Stop CPU clock completely */
void smart_power_disable_caches(void);               /* Disable L1/L2/L3 caches */
void smart_power_bus_frequency_reduction(void);      /* Reduce system bus frequency */
void smart_power_disable_dma(void);                  /* Disable all DMA engines */
void smart_power_interrupt_coalescing(void);         /* Coalesce interrupts */
void smart_power_thermal_harvesting(void);           /* Harvest thermal energy */
void smart_power_dynamic_predictive_gating(void);    /* AI-based power gating */
void smart_power_zero_activity_mode(void);           /* Minimal system activity */
void smart_power_memory_compression_extreme(void);   /* Compress all memory */
void smart_power_voltage_droop_control(void);        /* Voltage scaling */
void smart_power_leakage_reduction(void);            /* Reduce leakage current */
void smart_power_power_island_isolation(void);       /* Isolate unused power islands */

#endif /* SMART_POWER_MANAGER_H */