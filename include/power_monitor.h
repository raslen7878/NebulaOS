/*
 *  NebulaOS Power Monitor Header
 *
 *  تعريفات مراقب الطاقة
 */

#ifndef POWER_MONITOR_H
#define POWER_MONITOR_H

#include "types.h"

/* Function declarations */
int power_monitor_init(void);
void power_monitor_full_cycle(void);
void power_monitor_optimize(void);
void power_monitor_thermal_check(void);
void power_monitor_battery_check(void);
void power_monitor_memory_mgmt(void);
void power_monitor_predictive_adjustment(void);
void power_monitor_screen_control(void);
void power_monitor_adaptive_scaling(void);
void power_monitor_start_workload(void);
void power_monitor_end_workload(void);
uint32_t power_monitor_get_load(void);
void power_monitor_get_stats(void);
uint32_t power_monitor_analyze_load(void);

#endif /* POWER_MONITOR_H */
