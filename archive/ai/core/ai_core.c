/*
 * ai_core.c - Neural Network Core Implementation
 * 
 * Lightweight neural network for firmware environments
 * Designed for hwtbl AI firmware - replaces static UEFI tables
 */

#include "hwtbl_ai.h"
#include "../../include/string.h"
#include <math.h>

/* ===========================
 * Activation Functions
 * =========================== */

float ai_activation_sigmoid(float x)
{
    /* Clamp input to prevent overflow */
    if (x > 500.0f) x = 500.0f;
    if (x < -500.0f) x = -500.0f;
    
    return 1.0f / (1.0f + expf(-x));
}

float ai_activation_relu(float x)
{
    return (x > 0.0f) ? x : 0.0f;
}

/* ===========================
 * Input/Output Normalization
 * =========================== */

void ai_normalize_input(hw_sensor_data_t *raw, float *normalized)
{
    /* Normalize all inputs to 0.0 - 1.0 range */
    normalized[0]  = (float)raw->cpu_temp / 150.0f;         /* 0-150°C */
    normalized[1]  = (float)raw->pch_temp / 120.0f;         /* 0-120°C */
    normalized[2]  = (float)raw->voltage_core / 2000.0f;    /* 0-2.0V */
    normalized[3]  = (float)raw->voltage_ram / 2000.0f;     /* 0-2.0V */
    normalized[4]  = (float)raw->cpu_frequency / 5000.0f;   /* 0-5GHz */
    normalized[5]  = (float)raw->ram_frequency / 3000.0f;   /* 0-3GHz */
    normalized[6]  = (float)raw->fan_rpm / 5000.0f;         /* 0-5000 RPM */
    normalized[7]  = (float)raw->power_state / 4.0f;        /* C0-C4 */
    normalized[8]  = (float)raw->boot_phase / 10.0f;
    normalized[9]  = (float)raw->post_code / 0xFFFF;
    normalized[10] = (float)raw->dimm_count / 8.0f;
    normalized[11] = (float)raw->pcie_devices / 16.0f;
    normalized[12] = (float)raw->tdp_current / 200.0f;      /* 0-200W */
    normalized[13] = (float)raw->tdp_limit / 200.0f;
    normalized[14] = (float)raw->uptime_ms / 86400000.0f;   /* 0-24h */
    
    /* Fill rest with zeros */
    for (int i = 15; i < AI_INPUT_SIZE; i++) {
        normalized[i] = 0.0f;
    }
}

void ai_denormalize_output(float *raw, ai_decision_t *decision)
{
    /* Denormalize outputs back to real values */
    decision->cpu_voltage_offset_uv = (int32_t)(raw[0] * 200000.0f - 100000.0f);  /* ±100mV */
    decision->ram_voltage_offset_uv = (int32_t)(raw[1] * 200000.0f - 100000.0f);
    decision->cpu_max_frequency_mhz = (uint32_t)(raw[2] * 5000.0f);
    decision->ram_frequency_mhz = (uint32_t)(raw[3] * 3000.0f);
    
    decision->fan_target_rpm = (uint16_t)(raw[4] * 5000.0f);
    decision->thermal_threshold_c = (uint16_t)(raw[5] * 120.0f);
    
    decision->power_profile = (uint8_t)(raw[6] * 3.0f);
    decision->c_state_limit = (uint8_t)(raw[7] * 8.0f);
    decision->tdp_limit_w = (uint16_t)(raw[8] * 200.0f);
    
    decision->enable_smt = (uint8_t)(raw[9] > 0.5f ? 1 : 0);
    decision->enable_turbo = (uint8_t)(raw[10] > 0.5f ? 1 : 0);
    decision->pcie_gen = (uint8_t)(raw[11] * 3.0f) + 1;
    decision->dimm_interleave = (uint8_t)(raw[12] * 3.0f);
    
    decision->health_score = (uint8_t)(raw[13] * 100.0f);
    decision->stability_index = (uint8_t)(raw[14] * 100.0f);
    decision->predicted_mttf_hours = (uint32_t)(raw[15] * 100000.0f);
}

/* ===========================
 * Neural Network Initialization
 * =========================== */

int ai_firmware_init(neural_network_t *nn)
{
    if (!nn) return -1;
    
    memset(nn, 0, sizeof(neural_network_t));
    
    /* Default architecture: 32 -> 48 -> 32 -> 16 */
    nn->layer_count = 4;
    nn->layers[0].neuron_count = 48;
    nn->layers[1].neuron_count = 32;
    nn->layers[2].neuron_count = 32;
    nn->layers[3].neuron_count = 16;
    
    /* Training parameters */
    nn->learning_rate = 0.01f;
    nn->momentum = 0.9f;
    nn->is_trained = false;
    
    /* Initialize weights with small random values (Xavier initialization) */
    for (int l = 0; l < nn->layer_count; l++) {
        for (int n = 0; n < nn->layers[l].neuron_count; n++) {
            /* Simple pseudo-random initialization */
            nn->layers[l].neurons[n].bias = 0.0f;
            for (int w = 0; w < AI_MAX_NEURONS; w++) {
                nn->layers[l].neurons[n].weights[w] = 
                    ((float)((w * 7 + l * 13 + n * 17) % 1000) / 1000.0f - 0.5f) * 0.1f;
            }
        }
    }
    
    return 0;
}

/* ===========================
 * Forward Propagation (Inference)
 * =========================== */

static void forward_layer(layer_t *current, layer_t *prev, int input_size)
{
    float inputs[AI_MAX_NEURONS];
    
    /* Gather previous layer outputs */
    if (prev) {
        for (int i = 0; i < prev->neuron_count && i < AI_MAX_NEURONS; i++) {
            inputs[i] = prev->neurons[i].output;
        }
    }
    
    /* Process each neuron */
    for (int n = 0; n < current->neuron_count; n++) {
        float sum = current->neurons[n].bias;
        
        for (int w = 0; w < input_size && w < AI_MAX_NEURONS; w++) {
            sum += inputs[w] * current->neurons[n].weights[w];
        }
        
        /* Apply activation function (ReLU for hidden, Sigmoid for output) */
        current->neurons[n].output = ai_activation_relu(sum);
    }
}

int ai_inference(neural_network_t *nn, 
                 const hw_sensor_data_t *sensors,
                 ai_decision_t *decision)
{
    if (!nn || !sensors || !decision) return -1;
    
    float normalized[AI_INPUT_SIZE];
    ai_normalize_input((hw_sensor_data_t *)sensors, normalized);
    
    /* Create virtual layers for inference */
    layer_t virtual_layers[AI_MAX_LAYERS];
    memcpy(virtual_layers, nn->layers, sizeof(layer_t) * nn->layer_count);
    
    /* Set input as first layer outputs */
    for (int i = 0; i < AI_INPUT_SIZE && i < AI_MAX_NEURONS; i++) {
        virtual_layers[0].neurons[i].output = normalized[i];
    }
    virtual_layers[0].neuron_count = AI_INPUT_SIZE;
    
    /* Forward pass through all layers */
    for (int l = 1; l < nn->layer_count; l++) {
        int input_size = virtual_layers[l-1].neuron_count;
        forward_layer(&virtual_layers[l], &virtual_layers[l-1], input_size);
    }
    
    /* Get output from last layer */
    float output[AI_OUTPUT_SIZE];
    layer_t *last = &virtual_layers[nn->layer_count - 1];
    for (int i = 0; i < AI_OUTPUT_SIZE && i < last->neuron_count; i++) {
        /* Apply sigmoid to output layer */
        output[i] = ai_activation_sigmoid(last->neurons[i].output);
    }
    
    /* Denormalize to get final decision */
    ai_denormalize_output(output, decision);
    
    return 0;
}

/* ===========================
 * Online Learning (Simplified Backprop)
 * =========================== */

int ai_learn(neural_network_t *nn,
             const training_sample_t *sample)
{
    if (!nn || !sample) return -1;
    
    /* This is a simplified online learning implementation */
    /* In production, you'd want full backpropagation */
    
    float normalized[AI_INPUT_SIZE];
    ai_normalize_input((hw_sensor_data_t *)&sample->input, normalized);
    
    float target[AI_OUTPUT_SIZE];
    /* Extract target from sample output */
    target[0]  = (float)(sample->output.cpu_voltage_offset_uv + 100000) / 200000.0f;
    target[1]  = (float)(sample->output.ram_voltage_offset_uv + 100000) / 200000.0f;
    target[2]  = (float)sample->output.cpu_max_frequency_mhz / 5000.0f;
    target[3]  = (float)sample->output.ram_frequency_mhz / 3000.0f;
    target[4]  = (float)sample->output.fan_target_rpm / 5000.0f;
    target[5]  = (float)sample->output.thermal_threshold_c / 120.0f;
    target[6]  = (float)sample->output.power_profile / 3.0f;
    target[7]  = (float)sample->output.c_state_limit / 8.0f;
    target[8]  = (float)sample->output.tdp_limit_w / 200.0f;
    target[9]  = (float)sample->output.enable_smt;
    target[10] = (float)sample->output.enable_turbo;
    target[11] = (float)(sample->output.pcie_gen - 1) / 3.0f;
    target[12] = (float)sample->output.dimm_interleave / 3.0f;
    target[13] = (float)sample->output.health_score / 100.0f;
    target[14] = (float)sample->output.stability_index / 100.0f;
    target[15] = (float)sample->output.predicted_mttf_hours / 100000.0f;
    
    /* Update weights based on error and reward */
    float reward_factor = (float)sample->reward / 255.0f;
    
    for (int l = 0; l < nn->layer_count; l++) {
        for (int n = 0; n < nn->layers[l].neuron_count; n++) {
            for (int w = 0; w < AI_MAX_NEURONS; w++) {
                /* Simple Hebbian learning with reward modulation */
                float error = (l == nn->layer_count - 1) ? 
                    (target[n] - nn->layers[l].neurons[n].output) : 0.0f;
                
                nn->layers[l].neurons[n].weights[w] += 
                    nn->learning_rate * error * normalized[w % AI_INPUT_SIZE] * reward_factor;
                
                /* Momentum term */
                nn->layers[l].neurons[n].bias += 
                    nn->learning_rate * error * 0.1f;
            }
        }
    }
    
    nn->is_trained = true;
    
    return 0;
}

/* ===========================
 * Save/Load Network (CBFS Integration)
 * =========================== */

int ai_save_network(const neural_network_t *nn, uint32_t cbfs_addr)
{
    /* Placeholder for CBFS write implementation */
    /* Would use cbfs_write() to persist the network */
    (void)nn;
    (void)cbfs_addr;
    return 0;
}

int ai_load_network(neural_network_t *nn, uint32_t cbfs_addr)
{
    /* Placeholder for CBFS read implementation */
    /* Would use cbfs_find() and cbfs_read() */
    (void)nn;
    (void)cbfs_addr;
    return -1; /* Return -1 to indicate no saved network found */
}

/* ===========================
 * Diagnostics Strings
 * =========================== */

const char* ai_get_health_string(uint8_t score)
{
    if (score >= 90) return "Excellent";
    if (score >= 75) return "Good";
    if (score >= 60) return "Fair";
    if (score >= 40) return "Degraded";
    if (score >= 20) return "Warning";
    return "Critical";
}

const char* ai_get_stability_string(uint8_t index)
{
    if (index >= 90) return "Rock Solid";
    if (index >= 75) return "Stable";
    if (index >= 60) return "Moderate";
    if (index >= 40) return "Unstable";
    return "Critical";
}
