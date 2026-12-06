#include "thermal_monitor.h"
#include "logging.h"
#include "system.h"

/* Global thermal manager */
static thermal_manager_t g_thermal = {0};
static uint32_t g_temp_history[THERMAL_HISTORY_SIZE] = {0};
static uint32_t g_history_index = 0;

/* Initialize thermal monitoring */
int thermal_init(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Initializing thermal monitoring...");
    
    g_thermal.num_sensors = 0;
    g_thermal.num_zones = 0;
    g_thermal.strategy = COOLING_PASSIVE;
    g_thermal.max_temperature = 0;
    g_thermal.avg_temperature = 0;
    g_thermal.critical_alert = 0;
    g_thermal.throttle_count = 0;
    g_thermal.fan_speed_percent = 30;
    
    /* Detect sensors */
    thermal_detect_sensors();
    
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal monitor initialized: %u sensors, %u zones", 
               g_thermal.num_sensors, g_thermal.num_zones);
    return 0;
}

/* Detect thermal sensors */
int thermal_detect_sensors(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Detecting thermal sensors...");
    
    /* Register CPU core sensors */
    thermal_sensor_register(0, SENSOR_TYPE_CORE, "CPU Core 0");
    thermal_sensor_register(1, SENSOR_TYPE_CORE, "CPU Core 1");
    thermal_sensor_register(2, SENSOR_TYPE_CORE, "CPU Core 2");
    thermal_sensor_register(3, SENSOR_TYPE_CORE, "CPU Core 3");
    
    /* Register package sensor */
    thermal_sensor_register(4, SENSOR_TYPE_PKG, "CPU Package");
    
    /* Register other sensors */
    thermal_sensor_register(5, SENSOR_TYPE_GPU, "GPU");
    thermal_sensor_register(6, SENSOR_TYPE_MEMORY, "Memory");
    thermal_sensor_register(7, SENSOR_TYPE_VRM, "VRM");
    
    /* Create thermal zones */
    thermal_zone_create(0, "CPU");
    thermal_zone_create(1, "GPU");
    thermal_zone_create(2, "Memory");
    
    /* Add sensors to zones */
    thermal_zone_add_sensor(0, 0);
    thermal_zone_add_sensor(0, 1);
    thermal_zone_add_sensor(0, 2);
    thermal_zone_add_sensor(0, 3);
    thermal_zone_add_sensor(0, 4);
    
    thermal_zone_add_sensor(1, 5);
    thermal_zone_add_sensor(2, 6);
    
    logging_vlog(LOG_INFO, LOG_KERN, "Detected %u sensors in %u zones", 
               g_thermal.num_sensors, g_thermal.num_zones);
    return 0;
}

/* Register thermal sensor */
int thermal_sensor_register(uint8_t sensor_id, sensor_type_t type, const char *name)
{
    if (sensor_id >= MAX_THERMAL_SENSORS || g_thermal.num_sensors >= MAX_THERMAL_SENSORS) {
        return -1;
    }
    
    thermal_sensor_t *sensor = &g_thermal.sensors[sensor_id];
    sensor->sensor_id = sensor_id;
    sensor->type = type;
    sensor->active = 1;
    sensor->current_temp = 45;
    sensor->min_temp = 20;
    sensor->max_temp = 45;
    sensor->avg_temp = 45;
    sensor->throttle_count = 0;
    
    /* Copy sensor name */
    for (int i = 0; i < 31 && name && name[i]; i++) {
        sensor->name[i] = name[i];
    }
    sensor->name[31] = '\0';
    
    if (sensor_id == g_thermal.num_sensors) {
        g_thermal.num_sensors++;
    }
    
    logging_vlog(LOG_DEBUG, LOG_KERN, "Registered sensor %u: %s (type=%u)", 
               sensor_id, name, type);
    return 0;
}

/* Read sensor temperature */
int thermal_sensor_read(uint8_t sensor_id, uint32_t *temp)
{
    if (sensor_id >= g_thermal.num_sensors || !temp) {
        return -1;
    }
    
    thermal_sensor_t *sensor = &g_thermal.sensors[sensor_id];
    
    if (!sensor->active) {
        return -1;
    }
    
    /* Simulate temperature reading with slight variations */
    uint32_t base_temp = sensor->current_temp;
    uint32_t variation = (timer_get_ticks() % 5);
    
    *temp = base_temp + (variation > 2 ? 1 : 0);
    
    return 0;
}

/* Update sensor temperature */
int thermal_sensor_update(uint8_t sensor_id, uint32_t temp)
{
    if (sensor_id >= g_thermal.num_sensors) {
        return -1;
    }
    
    thermal_sensor_t *sensor = &g_thermal.sensors[sensor_id];
    
    /* Update statistics */
    sensor->current_temp = temp;
    
    if (temp > sensor->max_temp) {
        sensor->max_temp = temp;
    }
    if (temp < sensor->min_temp && temp > 0) {
        sensor->min_temp = temp;
    }
    
    /* Update average */
    sensor->avg_temp = (sensor->avg_temp + temp) / 2;
    sensor->last_update = timer_get_ticks();
    
    /* Store in history */
    g_temp_history[g_history_index] = temp;
    g_history_index = (g_history_index + 1) % THERMAL_HISTORY_SIZE;
    
    /* Check thresholds */
    if (temp >= THERMAL_THRESHOLD_CRITICAL) {
        logging_vlog(LOG_ERR, LOG_KERN, "CRITICAL TEMPERATURE on %s: %u°C", 
                   sensor->name, temp);
        g_thermal.critical_alert = 1;
        thermal_emergency_throttle();
    } else if (temp >= THERMAL_THRESHOLD_THROTTLE) {
        logging_vlog(LOG_WARNING, LOG_KERN, "Throttle threshold reached on %s: %u°C", 
                   sensor->name, temp);
        sensor->throttle_count++;
        g_thermal.throttle_count++;
        thermal_passive_cooling_apply();
    } else if (temp >= THERMAL_THRESHOLD_WARNING) {
        logging_vlog(LOG_WARNING, LOG_KERN, "Warning: %s approaching limit: %u°C", 
                   sensor->name, temp);
    }
    
    return 0;
}

/* Get sensor current temperature */
uint32_t thermal_sensor_get_current(uint8_t sensor_id)
{
    if (sensor_id >= g_thermal.num_sensors) {
        return 0;
    }
    
    return g_thermal.sensors[sensor_id].current_temp;
}

/* Get sensor average temperature */
uint32_t thermal_sensor_get_average(uint8_t sensor_id)
{
    if (sensor_id >= g_thermal.num_sensors) {
        return 0;
    }
    
    return g_thermal.sensors[sensor_id].avg_temp;
}

/* Get sensor max temperature */
uint32_t thermal_sensor_get_max(uint8_t sensor_id)
{
    if (sensor_id >= g_thermal.num_sensors) {
        return 0;
    }
    
    return g_thermal.sensors[sensor_id].max_temp;
}

/* Create thermal zone */
int thermal_zone_create(uint8_t zone_id, const char *name)
{
    if (zone_id >= 4) {
        return -1;
    }
    
    thermal_zone_t *zone = &g_thermal.zones[zone_id];
    zone->zone_id = zone_id;
    zone->sensor_count = 0;
    zone->avg_temperature = 0;
    zone->cooling_device_active = 0;
    
    for (int i = 0; i < 32 && name && name[i]; i++) {
        zone->name[i] = name[i];
    }
    zone->name[31] = '\0';
    
    if (zone_id == g_thermal.num_zones) {
        g_thermal.num_zones++;
    }
    
    logging_vlog(LOG_DEBUG, LOG_KERN, "Created thermal zone %u: %s", zone_id, name);
    return 0;
}

/* Add sensor to zone */
int thermal_zone_add_sensor(uint8_t zone_id, uint8_t sensor_id)
{
    if (zone_id >= 4 || sensor_id >= MAX_THERMAL_SENSORS) {
        return -1;
    }
    
    thermal_zone_t *zone = &g_thermal.zones[zone_id];
    
    if (zone->sensor_count >= 8) {
        return -1;
    }
    
    zone->sensors[zone->sensor_count++] = &g_thermal.sensors[sensor_id];
    
    logging_vlog(LOG_DEBUG, LOG_KERN, "Added sensor %u to zone %u", sensor_id, zone_id);
    return 0;
}

/* Get zone average temperature */
uint32_t thermal_zone_get_temperature(uint8_t zone_id)
{
    if (zone_id >= 4) {
        return 0;
    }
    
    thermal_zone_t *zone = &g_thermal.zones[zone_id];
    uint32_t total = 0;
    
    for (uint32_t i = 0; i < zone->sensor_count; i++) {
        if (zone->sensors[i] && zone->sensors[i]->active) {
            total += zone->sensors[i]->current_temp;
        }
    }
    
    zone->avg_temperature = (zone->sensor_count > 0) ? (total / zone->sensor_count) : 0;
    return zone->avg_temperature;
}

/* Check if zone is critical */
uint8_t thermal_zone_is_critical(uint8_t zone_id)
{
    if (zone_id >= 4) {
        return 0;
    }
    
    uint32_t temp = thermal_zone_get_temperature(zone_id);
    return (temp >= THERMAL_THRESHOLD_CRITICAL) ? 1 : 0;
}

/* Enable cooling */
int thermal_cooling_enable(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal cooling ENABLED");
    return 0;
}

/* Disable cooling */
int thermal_cooling_disable(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal cooling DISABLED");
    return 0;
}

/* Set cooling strategy */
int thermal_set_cooling_strategy(cooling_strategy_t strategy)
{
    g_thermal.strategy = strategy;
    
    const char *strategies[] = {"Passive", "Active", "Aggressive", "Emergency"};
    logging_vlog(LOG_WARNING, LOG_KERN, "Cooling strategy set to: %s", strategies[strategy]);
    
    return 0;
}

/* Set fan speed */
int thermal_set_fan_speed(uint32_t speed_percent)
{
    if (speed_percent > 100) {
        speed_percent = 100;
    }
    
    g_thermal.fan_speed_percent = speed_percent;
    logging_vlog(LOG_DEBUG, LOG_KERN, "Fan speed set to %u%%", speed_percent);
    
    return 0;
}

/* Apply passive cooling */
int thermal_passive_cooling_apply(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "Passive cooling: Reducing CPU frequency...");
    
    /* In real implementation would reduce CPU frequency via ACPI/DVFS */
    return 0;
}

/* Remove passive cooling */
int thermal_passive_cooling_remove(void)
{
    logging_vlog(LOG_DEBUG, LOG_KERN, "Passive cooling: Restoring CPU frequency...");
    return 0;
}

/* Enable active cooling */
int thermal_active_cooling_enable(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Active cooling (fan) ENABLED");
    return 0;
}

/* Disable active cooling */
int thermal_active_cooling_disable(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Active cooling (fan) DISABLED");
    return 0;
}

/* Ramp fan up */
int thermal_fan_ramp_up(void)
{
    g_thermal.fan_speed_percent = (g_thermal.fan_speed_percent + 20 > 100) ? 
                                   100 : g_thermal.fan_speed_percent + 20;
    logging_vlog(LOG_DEBUG, LOG_KERN, "Fan ramped up to %u%%", g_thermal.fan_speed_percent);
    return 0;
}

/* Ramp fan down */
int thermal_fan_ramp_down(void)
{
    g_thermal.fan_speed_percent = (g_thermal.fan_speed_percent < 20) ? 
                                   0 : g_thermal.fan_speed_percent - 20;
    logging_vlog(LOG_DEBUG, LOG_KERN, "Fan ramped down to %u%%", g_thermal.fan_speed_percent);
    return 0;
}

/* Emergency shutdown */
int thermal_emergency_shutdown(void)
{
    logging_vlog(LOG_ERR, LOG_KERN, "THERMAL EMERGENCY SHUTDOWN!");
    return 0;
}

/* Emergency throttle */
int thermal_emergency_throttle(void)
{
    logging_vlog(LOG_ERR, LOG_KERN, "EMERGENCY THROTTLE ACTIVATED!");
    thermal_set_cooling_strategy(COOLING_EMERGENCY);
    thermal_fan_ramp_up();
    return 0;
}

/* Set warning threshold */
int thermal_set_warning_threshold(uint32_t temp_celsius)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal warning threshold: %u°C", temp_celsius);
    return 0;
}

/* Set critical threshold */
int thermal_set_critical_threshold(uint32_t temp_celsius)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal critical threshold: %u°C", temp_celsius);
    return 0;
}

/* Set throttle threshold */
int thermal_set_throttle_threshold(uint32_t temp_celsius)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal throttle threshold: %u°C", temp_celsius);
    return 0;
}

/* Get thermal harvesting power */
uint32_t thermal_harvesting_get_power(void)
{
    /* Calculate power from temperature differential */
    uint32_t total_temp = 0;
    for (uint32_t i = 0; i < g_thermal.num_sensors; i++) {
        if (g_thermal.sensors[i].active) {
            total_temp += g_thermal.sensors[i].current_temp;
        }
    }
    
    uint32_t avg_temp = (g_thermal.num_sensors > 0) ? (total_temp / g_thermal.num_sensors) : 0;
    
    /* Thermoelectric generator: ~5mW per 10°C above ambient (25°C) */
    if (avg_temp > 35) {
        return ((avg_temp - 35) / 10) * 5;  /* 5mW per 10°C */
    }
    
    return 0;
}

/* Estimate thermal harvesting potential */
uint32_t thermal_harvesting_estimate_potential(void)
{
    /* Get max temperature */
    uint32_t max_temp = 0;
    for (uint32_t i = 0; i < g_thermal.num_sensors; i++) {
        if (g_thermal.sensors[i].active && g_thermal.sensors[i].max_temp > max_temp) {
            max_temp = g_thermal.sensors[i].max_temp;
        }
    }
    
    /* Potential = ~5mW per 10°C */
    if (max_temp > 35) {
        return ((max_temp - 35) / 10) * 5;
    }
    
    return 0;
}

/* Get diagnostics */
thermal_diagnostics_t thermal_get_diagnostics(void)
{
    thermal_diagnostics_t diag = {0};
    
    diag.thermal_ok = (g_thermal.critical_alert == 0) ? 1 : 0;
    diag.current_max_temp = g_thermal.max_temperature;
    diag.throttle_events = g_thermal.throttle_count;
    diag.cooling_cycles = timer_get_ticks() / 60000;  /* Approximate cycles */
    
    return diag;
}

/* Dump sensor data */
void thermal_dump_sensor_data(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "========== THERMAL SENSORS ==========");
    logging_vlog(LOG_WARNING, LOG_KERN, "%-16s %-8s %-8s %-8s %-8s", 
               "SENSOR", "CURR(°C)", "MIN(°C)", "MAX(°C)", "AVG(°C)");
    logging_vlog(LOG_WARNING, LOG_KERN, "-------------------------------------");
    
    for (uint32_t i = 0; i < g_thermal.num_sensors; i++) {
        if (g_thermal.sensors[i].active) {
            thermal_sensor_t *s = &g_thermal.sensors[i];
            logging_vlog(LOG_WARNING, LOG_KERN, "%-16s %-8u %-8u %-8u %-8u",
                       s->name, s->current_temp, s->min_temp, s->max_temp, s->avg_temp);
        }
    }
    logging_vlog(LOG_WARNING, LOG_KERN, "====================================");
}

/* Dump zone data */
void thermal_dump_zone_data(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "========== THERMAL ZONES ==========");
    logging_vlog(LOG_WARNING, LOG_KERN, "%-16s %-8s %-12s", "ZONE", "TEMP(°C)", "COOLING");
    logging_vlog(LOG_WARNING, LOG_KERN, "----------------------------------");
    
    for (uint32_t i = 0; i < g_thermal.num_zones; i++) {
        thermal_zone_t *z = &g_thermal.zones[i];
        uint32_t temp = thermal_zone_get_temperature(i);
        const char *cooling = z->cooling_device_active ? "ACTIVE" : "OFF";
        logging_vlog(LOG_WARNING, LOG_KERN, "%-16s %-8u %-12s", z->name, temp, cooling);
    }
    logging_vlog(LOG_WARNING, LOG_KERN, "==================================");
}

/* Dump statistics */
void thermal_dump_statistics(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "========== THERMAL STATISTICS ==========");
    logging_vlog(LOG_WARNING, LOG_KERN, "Max Temperature: %u°C", g_thermal.max_temperature);
    logging_vlog(LOG_WARNING, LOG_KERN, "Average Temperature: %u°C", g_thermal.avg_temperature);
    logging_vlog(LOG_WARNING, LOG_KERN, "Throttle Events: %u", g_thermal.throttle_count);
    logging_vlog(LOG_WARNING, LOG_KERN, "Fan Speed: %u%%", g_thermal.fan_speed_percent);
    logging_vlog(LOG_WARNING, LOG_KERN, "Cooling Strategy: %u", g_thermal.strategy);
    logging_vlog(LOG_WARNING, LOG_KERN, "Thermal Harvesting: %u mW", thermal_harvesting_get_power());
    logging_vlog(LOG_WARNING, LOG_KERN, "=======================================");
}
