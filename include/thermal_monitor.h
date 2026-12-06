#ifndef __THERMAL_MONITOR_H__
#define __THERMAL_MONITOR_H__

#include <types.h>

#define MAX_THERMAL_SENSORS 16
#define THERMAL_THRESHOLD_WARNING 75    /* °C */
#define THERMAL_THRESHOLD_CRITICAL 90   /* °C */
#define THERMAL_THRESHOLD_THROTTLE 80   /* °C */
#define THERMAL_HISTORY_SIZE 256

/* Thermal sensor types */
typedef enum {
    SENSOR_TYPE_CORE = 0,      /* CPU core */
    SENSOR_TYPE_PKG = 1,       /* Package (socket) */
    SENSOR_TYPE_GPU = 2,       /* GPU */
    SENSOR_TYPE_MEMORY = 3,    /* Memory module */
    SENSOR_TYPE_VRM = 4,       /* Voltage Regulator Module */
    SENSOR_TYPE_STORAGE = 5    /* Storage device */
} sensor_type_t;

/* Thermal sensor info */
typedef struct {
    uint8_t sensor_id;
    sensor_type_t type;
    char name[32];
    uint32_t current_temp;      /* Current temperature in °C */
    uint32_t min_temp;
    uint32_t max_temp;
    uint32_t avg_temp;
    uint32_t last_update;
    uint8_t active;
    uint32_t throttle_count;
} thermal_sensor_t;

/* Thermal zone */
typedef struct {
    uint8_t zone_id;
    char name[32];
    thermal_sensor_t *sensors[8];
    uint32_t sensor_count;
    uint32_t avg_temperature;
    uint8_t cooling_device_active;
} thermal_zone_t;

/* Cooling strategy */
typedef enum {
    COOLING_PASSIVE = 0,       /* Frequency scaling only */
    COOLING_ACTIVE = 1,        /* Active fan cooling */
    COOLING_AGGRESSIVE = 2,    /* Aggressive throttling */
    COOLING_EMERGENCY = 3      /* Maximum cooling */
} cooling_strategy_t;

/* Thermal manager state */
typedef struct {
    uint32_t num_sensors;
    uint32_t num_zones;
    thermal_sensor_t sensors[MAX_THERMAL_SENSORS];
    thermal_zone_t zones[4];
    cooling_strategy_t strategy;
    uint32_t max_temperature;
    uint32_t avg_temperature;
    uint8_t critical_alert;
    uint32_t throttle_count;
    uint32_t fan_speed_percent;
} thermal_manager_t;

/* Function declarations */
int thermal_init(void);
int thermal_detect_sensors(void);

/* Sensor operations */
int thermal_sensor_register(uint8_t sensor_id, sensor_type_t type, const char *name);
int thermal_sensor_read(uint8_t sensor_id, uint32_t *temp);
int thermal_sensor_update(uint8_t sensor_id, uint32_t temp);
uint32_t thermal_sensor_get_current(uint8_t sensor_id);
uint32_t thermal_sensor_get_average(uint8_t sensor_id);
uint32_t thermal_sensor_get_max(uint8_t sensor_id);

/* Thermal zone operations */
int thermal_zone_create(uint8_t zone_id, const char *name);
int thermal_zone_add_sensor(uint8_t zone_id, uint8_t sensor_id);
uint32_t thermal_zone_get_temperature(uint8_t zone_id);
uint8_t thermal_zone_is_critical(uint8_t zone_id);

/* Cooling management */
int thermal_cooling_enable(void);
int thermal_cooling_disable(void);
int thermal_set_cooling_strategy(cooling_strategy_t strategy);
int thermal_set_fan_speed(uint32_t speed_percent);

/* Passive cooling (frequency/voltage scaling) */
int thermal_passive_cooling_apply(void);
int thermal_passive_cooling_remove(void);

/* Active cooling (fan control) */
int thermal_active_cooling_enable(void);
int thermal_active_cooling_disable(void);
int thermal_fan_ramp_up(void);
int thermal_fan_ramp_down(void);

/* Emergency cooling */
int thermal_emergency_shutdown(void);
int thermal_emergency_throttle(void);

/* Thermal thresholds */
int thermal_set_warning_threshold(uint32_t temp_celsius);
int thermal_set_critical_threshold(uint32_t temp_celsius);
int thermal_set_throttle_threshold(uint32_t temp_celsius);

/* Thermal harvesting (energy recovery from heat) */
uint32_t thermal_harvesting_get_power(void);
uint32_t thermal_harvesting_estimate_potential(void);

/* Monitoring and diagnostics */
typedef struct {
    uint8_t thermal_ok;
    uint32_t current_max_temp;
    uint32_t warning_count;
    uint32_t critical_count;
    uint32_t throttle_events;
    uint32_t cooling_cycles;
} thermal_diagnostics_t;

thermal_diagnostics_t thermal_get_diagnostics(void);
void thermal_dump_sensor_data(void);
void thermal_dump_zone_data(void);
void thermal_dump_statistics(void);

#endif /* __THERMAL_MONITOR_H__ */
