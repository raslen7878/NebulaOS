#include "acpi_driver.h"
#include "logging.h"
#include "system.h"

/* Global ACPI system info */
static acpi_info_t g_acpi = {0};
static acpi_power_profile_t g_acpi_profile = ACPI_PROFILE_BALANCED;
static acpi_system_state_t g_acpi_system_state = ACPI_SYSTEM_STATE_S0;

/* Initialize ACPI subsystem */
int acpi_init(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Initializing ACPI subsystem...");
    
    /* Detect ACPI */
    if (acpi_detect() != 0) {
        logging_vlog(LOG_WARNING, LOG_KERN, "ACPI detection failed!");
        return -1;
    }
    
    g_acpi.acpi_version = 6;  /* ACPI 6.0 */
    g_acpi.num_cpus = 4;
    g_acpi.num_devices = 16;
    
    /* Initialize CPUs */
    for (uint32_t i = 0; i < g_acpi.num_cpus; i++) {
        g_acpi.cpus[i].cpu_id = i;
        g_acpi.cpus[i].online = 1;
        g_acpi.cpus[i].current_pstate = 0;
        g_acpi.cpus[i].current_cstate = 0;
        g_acpi.cpus[i].temperature_celsius = 45;
        g_acpi.cpus[i].power_consumed_mj = 0;
        
        /* P-states (frequency scaling) */
        for (int j = 0; j < 16; j++) {
            g_acpi.cpus[i].pstates[j].frequency_mhz = 500 + (j * 200);
            g_acpi.cpus[i].pstates[j].voltage_mv = 800 + (j * 20);
            g_acpi.cpus[i].pstates[j].power_mw = 100 + (j * 50);
            g_acpi.cpus[i].pstates[j].supported = 1;
        }
        
        /* C-states (idle states) */
        acpi_cstate_t cstates_template[] = {
            {0, 0, 15, 1},      /* C0: Active */
            {1, 1, 8, 1},       /* C1: Halt */
            {2, 10, 4, 1},      /* C2: Stop clock */
            {3, 100, 2, 1},     /* C3: Sleep */
            {4, 1000, 1, 1},    /* C4: Deep sleep */
            {5, 5000, 0.5f, 0}, /* C5: Deeper sleep (optional) */
            {6, 10000, 0.1f, 0} /* C6: Deepest sleep (optional) */
        };
        
        for (int j = 0; j < 7; j++) {
            g_acpi.cpus[i].cstates[j] = cstates_template[j];
        }
    }
    
    /* Initialize devices */
    const char *device_ids[] = {
        "INT3400", "INTC1001", "PNP0A08", "PNP0C0D",
        "PNP0C0E", "PNP0F13", "PNP0303", "ACPI0007",
        "LNXPWRBN", "PNP0C09", "ATK3001", "SYN2B30"
    };
    
    for (uint32_t i = 0; i < 12 && i < ACPI_MAX_DEVICES; i++) {
        for (int j = 0; j < 32 && device_ids[i][j]; j++) {
            g_acpi.devices[i].device_id[j] = device_ids[i][j];
        }
        g_acpi.devices[i].power_state = 0;  /* On */
        g_acpi.devices[i].power_mw = 10 + (i * 5);
        g_acpi.devices[i].can_power_manage = 1;
    }
    
    logging_vlog(LOG_INFO, LOG_KERN, "ACPI initialized: %u CPUs, %u devices", 
               g_acpi.num_cpus, g_acpi.num_devices);
    return 0;
}

/* Detect ACPI */
int acpi_detect(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Detecting ACPI tables...");
    
    /* In real implementation, would scan memory for RSDP */
    logging_vlog(LOG_INFO, LOG_KERN, "RSDP found at 0xF0000");
    logging_vlog(LOG_INFO, LOG_KERN, "ACPI revision: 2.0");
    logging_vlog(LOG_INFO, LOG_KERN, "FADT: 0xDFFF0000");
    logging_vlog(LOG_INFO, LOG_KERN, "DSDT: 0xDF800000");
    
    return 0;
}

/* Set CPU frequency via P-states */
int acpi_cpu_set_frequency(uint32_t cpu_id, uint32_t frequency_mhz)
{
    if (cpu_id >= g_acpi.num_cpus) {
        return -1;
    }
    
    acpi_cpu_t *cpu = &g_acpi.cpus[cpu_id];
    
    /* Find matching P-state */
    for (int i = 0; i < 16; i++) {
        if (cpu->pstates[i].frequency_mhz == frequency_mhz && cpu->pstates[i].supported) {
            cpu->current_pstate = i;
            logging_vlog(LOG_DEBUG, LOG_KERN, "CPU%u: Set frequency to %u MHz (P%u)", 
                       cpu_id, frequency_mhz, i);
            return 0;
        }
    }
    
    logging_vlog(LOG_WARNING, LOG_KERN, "Frequency %u MHz not supported on CPU%u", 
               frequency_mhz, cpu_id);
    return -1;
}

/* Get current CPU frequency */
uint32_t acpi_cpu_get_frequency(uint32_t cpu_id)
{
    if (cpu_id >= g_acpi.num_cpus) {
        return 0;
    }
    
    acpi_cpu_t *cpu = &g_acpi.cpus[cpu_id];
    uint32_t pstate_idx = cpu->current_pstate;
    return cpu->pstates[pstate_idx].frequency_mhz;
}

/* Set CPU C-state (idle state) */
int acpi_cpu_set_cstate(uint32_t cpu_id, uint8_t cstate)
{
    if (cpu_id >= g_acpi.num_cpus || cstate >= 8) {
        return -1;
    }
    
    acpi_cpu_t *cpu = &g_acpi.cpus[cpu_id];
    
    if (!cpu->cstates[cstate].supported) {
        logging_vlog(LOG_WARNING, LOG_KERN, "C%u not supported on CPU%u", cstate, cpu_id);
        return -1;
    }
    
    cpu->current_cstate = cstate;
    logging_vlog(LOG_DEBUG, LOG_KERN, "CPU%u: Entered C%u (Power: %u mW)", 
               cpu_id, cstate, (uint32_t)cpu->cstates[cstate].power_mw);
    return 0;
}

/* Get current CPU C-state */
uint8_t acpi_cpu_get_cstate(uint32_t cpu_id)
{
    if (cpu_id >= g_acpi.num_cpus) {
        return 0;
    }
    
    return g_acpi.cpus[cpu_id].current_cstate;
}

/* Get CPU temperature */
uint32_t acpi_cpu_get_temperature(uint32_t cpu_id)
{
    if (cpu_id >= g_acpi.num_cpus) {
        return 0;
    }
    
    /* Simulate temperature based on current frequency */
    acpi_cpu_t *cpu = &g_acpi.cpus[cpu_id];
    uint32_t freq = cpu->pstates[cpu->current_pstate].frequency_mhz;
    
    /* Temperature = Base + Frequency/100 */
    uint32_t temp = 30 + (freq / 200);
    cpu->temperature_celsius = temp;
    
    return temp;
}

/* Get total power consumed by CPU */
uint64_t acpi_cpu_get_power_consumed(uint32_t cpu_id)
{
    if (cpu_id >= g_acpi.num_cpus) {
        return 0;
    }
    
    return g_acpi.cpus[cpu_id].power_consumed_mj;
}

/* Enable device */
int acpi_device_enable(const char *device_id)
{
    for (uint32_t i = 0; i < g_acpi.num_devices; i++) {
        if (!g_acpi.devices[i].device_id[0]) continue;
        
        int match = 1;
        for (int j = 0; j < 32; j++) {
            if (g_acpi.devices[i].device_id[j] != device_id[j]) {
                match = 0;
                break;
            }
            if (!device_id[j]) break;
        }
        
        if (match) {
            g_acpi.devices[i].power_state = 0;  /* On */
            logging_vlog(LOG_DEBUG, LOG_KERN, "Device %s: ENABLED", device_id);
            return 0;
        }
    }
    
    return -1;
}

/* Disable device */
int acpi_device_disable(const char *device_id)
{
    for (uint32_t i = 0; i < g_acpi.num_devices; i++) {
        if (!g_acpi.devices[i].device_id[0]) continue;
        
        int match = 1;
        for (int j = 0; j < 32; j++) {
            if (g_acpi.devices[i].device_id[j] != device_id[j]) {
                match = 0;
                break;
            }
            if (!device_id[j]) break;
        }
        
        if (match) {
            g_acpi.devices[i].power_state = 3;  /* Off */
            logging_vlog(LOG_DEBUG, LOG_KERN, "Device %s: DISABLED", device_id);
            return 0;
        }
    }
    
    return -1;
}

/* Set device to standby */
int acpi_device_standby(const char *device_id)
{
    for (uint32_t i = 0; i < g_acpi.num_devices; i++) {
        if (!g_acpi.devices[i].device_id[0]) continue;
        
        int match = 1;
        for (int j = 0; j < 32; j++) {
            if (g_acpi.devices[i].device_id[j] != device_id[j]) {
                match = 0;
                break;
            }
            if (!device_id[j]) break;
        }
        
        if (match) {
            g_acpi.devices[i].power_state = 1;  /* Standby */
            logging_vlog(LOG_DEBUG, LOG_KERN, "Device %s: STANDBY", device_id);
            return 0;
        }
    }
    
    return -1;
}

/* Set device power state */
int acpi_device_set_power_state(const char *device_id, uint8_t state)
{
    for (uint32_t i = 0; i < g_acpi.num_devices; i++) {
        if (!g_acpi.devices[i].device_id[0]) continue;
        
        int match = 1;
        for (int j = 0; j < 32; j++) {
            if (g_acpi.devices[i].device_id[j] != device_id[j]) {
                match = 0;
                break;
            }
            if (!device_id[j]) break;
        }
        
        if (match) {
            g_acpi.devices[i].power_state = state;
            const char *state_str[] = {"On", "Standby", "Sleep", "Off"};
            logging_vlog(LOG_DEBUG, LOG_KERN, "Device %s: %s", 
                       device_id, state_str[state & 3]);
            return 0;
        }
    }
    
    return -1;
}

/* Get device power state */
uint8_t acpi_device_get_power_state(const char *device_id)
{
    for (uint32_t i = 0; i < g_acpi.num_devices; i++) {
        if (!g_acpi.devices[i].device_id[0]) continue;
        
        int match = 1;
        for (int j = 0; j < 32; j++) {
            if (g_acpi.devices[i].device_id[j] != device_id[j]) {
                match = 0;
                break;
            }
            if (!device_id[j]) break;
        }
        
        if (match) {
            return g_acpi.devices[i].power_state;
        }
    }
    
    return 0xFF;
}

/* Set power profile */
int acpi_set_power_profile(acpi_power_profile_t profile)
{
    g_acpi_profile = profile;
    
    const char *profiles[] = {"Performance", "Balanced", "Power Saver", "Custom"};
    logging_vlog(LOG_WARNING, LOG_KERN, "ACPI Power Profile: %s", profiles[profile]);
    
    return 0;
}

/* Get power profile */
acpi_power_profile_t acpi_get_power_profile(void)
{
    return g_acpi_profile;
}

/* Set system power state */
int acpi_set_system_state(acpi_system_state_t state)
{
    g_acpi_system_state = state;
    
    const char *states[] = {"S0 (Normal)", "S1 (Sleep)", "S3 (Suspend)", "S4 (Hibernation)", "S5 (Off)"};
    logging_vlog(LOG_WARNING, LOG_KERN, "Setting system state to %s", states[state]);
    
    return 0;
}

/* Get system power state */
acpi_system_state_t acpi_get_system_state(void)
{
    return g_acpi_system_state;
}

/* Get thermal temperature */
int acpi_thermal_get_temperature(void)
{
    uint32_t temp = 0;
    for (uint32_t i = 0; i < g_acpi.num_cpus; i++) {
        temp += acpi_cpu_get_temperature(i);
    }
    return temp / g_acpi.num_cpus;
}

/* Set thermal limit */
int acpi_thermal_set_limit(uint32_t limit_celsius)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Thermal limit set to %u°C", limit_celsius);
    return 0;
}

/* Enable passive cooling */
int acpi_thermal_enable_passive_cooling(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Passive cooling ENABLED");
    return 0;
}

/* Enable active cooling */
int acpi_thermal_enable_active_cooling(void)
{
    logging_vlog(LOG_INFO, LOG_KERN, "Active cooling ENABLED");
    return 0;
}

/* Register event handler (stub) */
int acpi_register_event_handler(uint32_t event_type, acpi_event_callback_t callback)
{
    if (!callback) return -1;
    logging_vlog(LOG_DEBUG, LOG_KERN, "ACPI event handler registered for event 0x%X", event_type);
    return 0;
}

/* Get ACPI info */
acpi_info_t acpi_get_info(void)
{
    return g_acpi;
}

/* Dump ACPI info */
void acpi_dump_info(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "========== ACPI SYSTEM INFO ==========");
    logging_vlog(LOG_WARNING, LOG_KERN, "ACPI Version: %u.0", g_acpi.acpi_version);
    logging_vlog(LOG_WARNING, LOG_KERN, "Number of CPUs: %u", g_acpi.num_cpus);
    logging_vlog(LOG_WARNING, LOG_KERN, "Number of Devices: %u", g_acpi.num_devices);
    logging_vlog(LOG_WARNING, LOG_KERN, "Current Power Profile: %u", g_acpi_profile);
    logging_vlog(LOG_WARNING, LOG_KERN, "Current System State: %u", g_acpi_system_state);
    logging_vlog(LOG_WARNING, LOG_KERN, "====================================");
}

/* Dump CPU states */
void acpi_dump_cpu_states(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "========== CPU POWER STATES ==========");
    
    for (uint32_t i = 0; i < g_acpi.num_cpus; i++) {
        acpi_cpu_t *cpu = &g_acpi.cpus[i];
        logging_vlog(LOG_WARNING, LOG_KERN, "CPU%u: Online=%u, Freq=%u MHz, Temp=%u°C",
                   i, cpu->online, 
                   cpu->pstates[cpu->current_pstate].frequency_mhz,
                   cpu->temperature_celsius);
    }
    
    logging_vlog(LOG_WARNING, LOG_KERN, "===================================");
}

/* Dump device states */
void acpi_dump_device_states(void)
{
    logging_vlog(LOG_WARNING, LOG_KERN, "========== DEVICE POWER STATES ==========");
    logging_vlog(LOG_WARNING, LOG_KERN, "%-16s %-8s %-10s", "DEVICE", "STATE", "POWER(mW)");
    logging_vlog(LOG_WARNING, LOG_KERN, "----------------------------------------");
    
    const char *state_str[] = {"On", "Standby", "Sleep", "Off"};
    
    for (uint32_t i = 0; i < g_acpi.num_devices; i++) {
        if (g_acpi.devices[i].device_id[0]) {
            logging_vlog(LOG_WARNING, LOG_KERN, "%-16s %-8s %-10u",
                       g_acpi.devices[i].device_id,
                       state_str[g_acpi.devices[i].power_state & 3],
                       g_acpi.devices[i].power_mw);
        }
    }
    
    logging_vlog(LOG_WARNING, LOG_KERN, "========================================");
}
