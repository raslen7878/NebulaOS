/*
 * hwtbl_ai.h - AI Firmware Core Header
 * 
 * Neural network-based hardware intelligence for hwtbl firmware
 * This is a revolutionary replacement for traditional UEFI tables
 */

#ifndef HWTBL_AI_H
#define HWTBL_AI_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Neural Network Configuration
 * =========================== */
#define AI_MAX_LAYERS        8
#define AI_MAX_NEURONS       64
#define AI_INPUT_SIZE        32
#define AI_OUTPUT_SIZE       16

/* ===========================
 * Hardware Sensor Data
 * =========================== */
typedef struct {
    uint16_t cpu_temp;
    uint16_t pch_temp;
    uint16_t voltage_core;
    uint16_t voltage_ram;
    uint32_t cpu_frequency;
    uint32_t ram_frequency;
    uint16_t fan_rpm;
    uint8_t  power_state;
    uint8_t  boot_phase;
    uint32_t post_code;
    uint8_t  dimm_count;
    uint8_t  pcie_devices;
    uint16_t tdp_current;
    uint16_t tdp_limit;
    uint32_t uptime_ms;
    uint8_t  reserved[11];
} __attribute__((packed)) hw_sensor_data_t;

/* ===========================
 * Neural Network Structures
 * =========================== */
typedef struct {
    float weights[AI_MAX_NEURONS];
    float bias;
    float output;
} neuron_t;

typedef struct {
    neuron_t neurons[AI_MAX_NEURONS];
    int neuron_count;
    float activation_params[AI_MAX_NEURONS];
} layer_t;

typedef struct {
    layer_t layers[AI_MAX_LAYERS];
    int layer_count;
    float learning_rate;
    float momentum;
    bool is_trained;
} neural_network_t;

/* ===========================
 * Hardware Profile
 * =========================== */
typedef struct {
    uint32_t signature;
    uint8_t  cpu_family;
    uint8_t  cpu_model;
    uint8_t  stepping;
    uint8_t  core_count;
    uint32_t ram_size_mb;
    uint8_t  ram_type;
    uint8_t  dimm_count;
    uint8_t  pcie_devices;
    uint8_t  chipset_id;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t  confidence_score;  /* AI confidence 0-100 */
    uint8_t  reserved[13];
} __attribute__((packed)) hw_profile_t;

/* ===========================
 * AI Decision Output
 * =========================== */
typedef struct {
    /* Voltage/Frequency scaling */
    int32_t  cpu_voltage_offset_uv;
    int32_t  ram_voltage_offset_uv;
    uint32_t cpu_max_frequency_mhz;
    uint32_t ram_frequency_mhz;
    
    /* Thermal management */
    uint16_t fan_target_rpm;
    uint16_t thermal_threshold_c;
    
    /* Power management */
    uint8_t  power_profile;     /* 0=balanced, 1=performance, 2=power-save */
    uint8_t  c_state_limit;
    uint16_t tdp_limit_w;
    
    /* Hardware configuration */
    uint8_t  enable_smt;
    uint8_t  enable_turbo;
    uint8_t  pcie_gen;          /* 1=Gen1, 2=Gen2, 3=Gen3 */
    uint8_t  dimm_interleave;
    
    /* Diagnostics */
    uint8_t  health_score;      /* 0-100 */
    uint8_t  stability_index;   /* 0-100 */
    uint32_t predicted_mttf_hours;
    
    uint8_t  reserved[16];
} __attribute__((packed)) ai_decision_t;

/* ===========================
 * Training Data Storage
 * =========================== */
typedef struct {
    hw_sensor_data_t input;
    ai_decision_t output;
    uint8_t reward;  /* Feedback score 0-255 */
} training_sample_t;

#define MAX_TRAINING_SAMPLES  128

typedef struct {
    training_sample_t samples[MAX_TRAINING_SAMPLES];
    uint16_t sample_count;
    uint16_t generation;
} training_dataset_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize AI firmware core */
int ai_firmware_init(neural_network_t *nn);

/* Run inference on sensor data */
int ai_inference(neural_network_t *nn, 
                 const hw_sensor_data_t *sensors,
                 ai_decision_t *decision);

/* Online learning - update with new data */
int ai_learn(neural_network_t *nn,
             const training_sample_t *sample);

/* Generate hardware profile */
int ai_detect_hardware(hw_profile_t *profile);

/* Load/save neural network from/to CBFS */
int ai_save_network(const neural_network_t *nn, uint32_t cbfs_addr);
int ai_load_network(neural_network_t *nn, uint32_t cbfs_addr);

/* Utility functions */
float ai_activation_sigmoid(float x);
float ai_activation_relu(float x);
void ai_normalize_input(hw_sensor_data_t *raw, float *normalized);
void ai_denormalize_output(float *raw, ai_decision_t *decision);

/* Diagnostics */
const char* ai_get_health_string(uint8_t score);
const char* ai_get_stability_string(uint8_t index);

#endif /* HWTBL_AI_H */
