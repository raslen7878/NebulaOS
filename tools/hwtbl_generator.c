/*
 * hwtbl_generator.c - AI-Powered hwtbl File Generator
 * 
 * Uses the neural network to generate optimal hardware table configurations
 * This replaces manual devicetree.cb editing with intelligent auto-generation
 */

#include "hwtbl_ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ===========================
 * hwtbl File Format
 * =========================== */

#define HWTBL_MAGIC  0x48575442  /* "HWTB" */
#define HWTBL_VERSION 0x0001

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t entry_count;
    uint32_t checksum;
    uint64_t timestamp;
    hw_profile_t profile;
    ai_decision_t decisions;
} __attribute__((packed)) hwtbl_header_t;

typedef struct {
    uint16_t type;
    uint16_t flags;
    uint32_t address;
    uint32_t value;
    uint32_t mask;
    char description[64];
} __attribute__((packed)) hwtbl_entry_t;

/* ===========================
 * Entry Generation
 * =========================== */

static int generate_cpu_entries(hwtbl_entry_t *entries, int *count, 
                                const ai_decision_t *dec)
{
    int idx = 0;
    
    /* CPU Voltage entry */
    entries[idx].type = 0x01;  /* CPU_VOLTAGE */
    entries[idx].flags = 0;
    entries[idx].address = 0x1A;  /* MSR_IA32_MISC_ENABLE */
    entries[idx].value = dec->cpu_voltage_offset_uv;
    entries[idx].mask = 0xFFFFFFFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI CPU Voltage Offset: %d uV", dec->cpu_voltage_offset_uv);
    idx++;
    
    /* CPU Frequency entry */
    entries[idx].type = 0x02;  /* CPU_FREQUENCY */
    entries[idx].flags = dec->enable_turbo ? 1 : 0;
    entries[idx].address = 0x198;  /* MSR_IA32_PERF_STATUS */
    entries[idx].value = dec->cpu_max_frequency_mhz;
    entries[idx].mask = 0xFFFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI CPU Max Freq: %u MHz (Turbo: %s)", 
             dec->cpu_max_frequency_mhz, dec->enable_turbo ? "ON" : "OFF");
    idx++;
    
    /* TDP Limit entry */
    entries[idx].type = 0x03;  /* TDP_LIMIT */
    entries[idx].flags = 0;
    entries[idx].address = 0x610;  /* MSR_PKG_POWER_LIMIT */
    entries[idx].value = dec->tdp_limit_w;
    entries[idx].mask = 0x7FFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI TDP Limit: %u W", dec->tdp_limit_w);
    idx++;
    
    /* C-State entry */
    entries[idx].type = 0x04;  /* C_STATE */
    entries[idx].flags = 0;
    entries[idx].address = 0xE2;  /* MSR_PMG_IO_CAPTURE_BASE */
    entries[idx].value = dec->c_state_limit;
    entries[idx].mask = 0xFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI C-State Limit: C%d", dec->c_state_limit);
    idx++;
    
    *count = idx;
    return 0;
}

static int generate_ram_entries(hwtbl_entry_t *entries, int *count,
                                const ai_decision_t *dec)
{
    int idx = 0;
    
    /* RAM Frequency */
    entries[idx].type = 0x10;  /* RAM_FREQ */
    entries[idx].flags = 0;
    entries[idx].address = 0x00;  /* MCHBAR offset */
    entries[idx].value = dec->ram_frequency_mhz;
    entries[idx].mask = 0xFFFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI RAM Frequency: %u MHz", dec->ram_frequency_mhz);
    idx++;
    
    /* RAM Voltage */
    entries[idx].type = 0x11;  /* RAM_VOLTAGE */
    entries[idx].flags = 0;
    entries[idx].address = 0x00;
    entries[idx].value = dec->ram_voltage_offset_uv;
    entries[idx].mask = 0xFFFFFFFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI RAM Voltage Offset: %d uV", dec->ram_voltage_offset_uv);
    idx++;
    
    /* DIMM Interleave */
    entries[idx].type = 0x12;  /* RAM_INTERLEAVE */
    entries[idx].flags = dec->dimm_interleave;
    entries[idx].address = 0x00;
    entries[idx].value = dec->dimm_interleave;
    entries[idx].mask = 0x03;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI DIMM Interleave Mode: %d", dec->dimm_interleave);
    idx++;
    
    *count = idx;
    return 0;
}

static int generate_pcie_entries(hwtbl_entry_t *entries, int *count,
                                 const ai_decision_t *dec)
{
    int idx = 0;
    
    /* PCIe Generation */
    entries[idx].type = 0x20;  /* PCIE_GEN */
    entries[idx].flags = 0;
    entries[idx].address = 0x80;  /* PCI_EXP_LNKCTL2 */
    entries[idx].value = dec->pcie_gen;
    entries[idx].mask = 0x0F;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI PCIe Generation: Gen%d", dec->pcie_gen);
    idx++;
    
    *count = idx;
    return 0;
}

static int generate_thermal_entries(hwtbl_entry_t *entries, int *count,
                                    const ai_decision_t *dec)
{
    int idx = 0;
    
    /* Fan Control */
    entries[idx].type = 0x30;  /* FAN_CONTROL */
    entries[idx].flags = 0;
    entries[idx].address = 0x00;  /* EC/SIO port */
    entries[idx].value = dec->fan_target_rpm;
    entries[idx].mask = 0xFFFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI Target Fan Speed: %u RPM", dec->fan_target_rpm);
    idx++;
    
    /* Thermal Threshold */
    entries[idx].type = 0x31;  /* THERMAL_THRESHOLD */
    entries[idx].flags = 0;
    entries[idx].address = 0x00;
    entries[idx].value = dec->thermal_threshold_c;
    entries[idx].mask = 0xFF;
    snprintf(entries[idx].description, sizeof(entries[idx].description),
             "AI Thermal Threshold: %u°C", dec->thermal_threshold_c);
    idx++;
    
    *count = idx;
    return 0;
}

/* ===========================
 * Checksum Calculation
 * =========================== */

static uint32_t calculate_checksum(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t sum = 0;
    
    for (size_t i = 0; i < len; i++) {
        sum += p[i];
        sum = (sum << 1) | (sum >> 31);  /* Rotate left */
    }
    
    return sum;
}

/* ===========================
 * Main Generation Function
 * =========================== */

int hwtbl_generate_file(const hw_profile_t *profile,
                        const ai_decision_t *decisions,
                        const char *filename)
{
    if (!profile || !decisions || !filename) return -1;
    
    hwtbl_header_t header;
    hwtbl_entry_t entries[32];
    int entry_count = 0;
    int idx = 0;
    
    memset(&header, 0, sizeof(header));
    memset(entries, 0, sizeof(entries));
    
    /* Build header */
    header.magic = HWTBL_MAGIC;
    header.version = HWTBL_VERSION;
    header.timestamp = (uint64_t)time(NULL);
    memcpy(&header.profile, profile, sizeof(hw_profile_t));
    memcpy(&header.decisions, decisions, sizeof(ai_decision_t));
    
    /* Generate entries by category */
    generate_cpu_entries(&entries[idx], &entry_count, decisions);
    idx += entry_count;
    
    generate_ram_entries(&entries[idx], &entry_count, decisions);
    idx += entry_count;
    
    generate_pcie_entries(&entries[idx], &entry_count, decisions);
    idx += entry_count;
    
    generate_thermal_entries(&entries[idx], &entry_count, decisions);
    idx += entry_count;
    
    header.entry_count = idx;
    
    /* Calculate checksum */
    header.checksum = calculate_checksum(entries, idx * sizeof(hwtbl_entry_t));
    
    /* Write to file */
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open %s for writing\n", filename);
        return -1;
    }
    
    fwrite(&header, sizeof(header), 1, fp);
    fwrite(entries, sizeof(hwtbl_entry_t), idx, fp);
    fclose(fp);
    
    printf("Generated hwtbl file: %s\n", filename);
    printf("  Magic: 0x%08X\n", header.magic);
    printf("  Version: 0x%04X\n", header.version);
    printf("  Entries: %d\n", header.entry_count);
    printf("  Checksum: 0x%08X\n", header.checksum);
    printf("  CPU: Family=%d Model=%d Stepping=%d\n",
           profile->cpu_family, profile->cpu_model, profile->stepping);
    printf("  RAM: %u MB (%d DIMMs)\n", profile->ram_size_mb, profile->dimm_count);
    printf("  AI Health: %s (%d/100)\n",
           ai_get_health_string(decisions->health_score),
           decisions->health_score);
    printf("  AI Stability: %s (%d/100)\n",
           ai_get_stability_string(decisions->stability_index),
           decisions->stability_index);
    
    return 0;
}

/* ===========================
 * CLI Tool
 * =========================== */

#ifdef HWTBL_GENERATOR_CLI
int main(int argc, char *argv[])
{
    printf("=====================================\n");
    printf("  hwtbl AI Firmware Generator v1.0\n");
    printf("=====================================\n\n");
    
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <output.hwtbl>\n", argv[0]);
        return 1;
    }
    
    /* Initialize AI */
    neural_network_t nn;
    ai_firmware_init(&nn);
    
    /* Detect hardware */
    hw_profile_t profile;
    ai_detect_hardware(&profile);
    
    /* Create sample sensor data */
    hw_sensor_data_t sensors = {0};
    sensors.cpu_temp = 45;
    sensors.pch_temp = 40;
    sensors.voltage_core = 1200;
    sensors.voltage_ram = 1350;
    sensors.cpu_frequency = 3400;
    sensors.ram_frequency = 1600;
    sensors.fan_rpm = 1200;
    sensors.power_state = 0;
    sensors.boot_phase = 5;
    sensors.dimm_count = 2;
    sensors.pcie_devices = 3;
    sensors.tdp_current = 65;
    sensors.tdp_limit = 95;
    sensors.uptime_ms = 0;
    
    /* Run AI inference */
    ai_decision_t decisions;
    ai_inference(&nn, &sensors, &decisions);
    
    /* Generate file */
    return hwtbl_generate_file(&profile, &decisions, argv[1]);
}
#endif
