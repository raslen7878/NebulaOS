/*
 * Simple Neural Network for AI Core
 */

#include <stdint.h>
#include "neural_net.h"

// Simple sigmoid approximation (no math.h needed)
static float sigmoid(float x) {
    // Approximation: sigmoid(x) ≈ 0.5 + 0.5 * tanh(x/2), but simplified
    if (x > 5.0f) return 1.0f;
    if (x < -5.0f) return 0.0f;
    return 1.0f / (1.0f + (x > 0 ? x : -x) * 0.5f); // Rough approximation
}

// Simple feedforward neural network (1 hidden layer)
typedef struct {
    int input_size;
    int hidden_size;
    int output_size;
    float* weights_ih; // Input to hidden
    float* weights_ho; // Hidden to output
    float* bias_h;
    float* bias_o;
} neural_net_t;

static neural_net_t g_nn;

void neural_net_init(int input_size, int hidden_size, int output_size) {
    g_nn.input_size = input_size;
    g_nn.hidden_size = hidden_size;
    g_nn.output_size = output_size;

    // Allocate weights (simplified, no dynamic allocation in kernel)
    // In real implementation, use kernel memory allocation
    g_nn.weights_ih = (float*)0x100000; // Placeholder address
    g_nn.weights_ho = (float*)0x101000;
    g_nn.bias_h = (float*)0x102000;
    g_nn.bias_o = (float*)0x103000;

    // Initialize with random values (placeholder)
    for (int i = 0; i < input_size * hidden_size; i++) {
        g_nn.weights_ih[i] = 0.1f; // Fixed for simplicity
    }
    for (int i = 0; i < hidden_size * output_size; i++) {
        g_nn.weights_ho[i] = 0.1f;
    }
    for (int i = 0; i < hidden_size; i++) {
        g_nn.bias_h[i] = 0.0f;
    }
    for (int i = 0; i < output_size; i++) {
        g_nn.bias_o[i] = 0.0f;
    }
}

void neural_net_predict(const float* input, float* output) {
    // Forward pass
    float hidden[g_nn.hidden_size];

    // Input to hidden
    for (int h = 0; h < g_nn.hidden_size; h++) {
        hidden[h] = g_nn.bias_h[h];
        for (int i = 0; i < g_nn.input_size; i++) {
            hidden[h] += input[i] * g_nn.weights_ih[i * g_nn.hidden_size + h];
        }
        hidden[h] = sigmoid(hidden[h]);
    }

    // Hidden to output
    for (int o = 0; o < g_nn.output_size; o++) {
        output[o] = g_nn.bias_o[o];
        for (int h = 0; h < g_nn.hidden_size; h++) {
            output[o] += hidden[h] * g_nn.weights_ho[h * g_nn.output_size + o];
        }
        output[o] = sigmoid(output[o]);
    }
}

// AI-assisted prediction (example: predict system load)
float ai_predict_load(const float* features, int num_features) {
    float output[1];
    neural_net_predict(features, output);
    return output[0];
}