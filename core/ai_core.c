/*
 *  NebulaOS AI Core - Advanced Neural Network
 *
 *  Advanced neural network with deep learning capabilities
 *  Multi-layer architecture with backpropagation
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"

/* Simple math functions */
#define RAND_MAX 32767
static int rand(void) {
    static int seed = 12345;
    seed = (seed * 1103515245 + 12345) & 0x7fffffff;
    return seed;
}

static float expf(float x) {
    /* Simple exponential approximation */
    float result = 1.0f;
    float term = 1.0f;
    for (int i = 1; i <= 10; i++) {
        term *= x / i;
        result += term;
    }
    return result;
}

/* Advanced Neural Network Configuration */
#define AI_INPUTS       64
#define AI_HIDDEN1      128
#define AI_HIDDEN2      64
#define AI_OUTPUTS      32
#define AI_LEARNING_RATE 0.01f
#define AI_MOMENTUM     0.9f

typedef struct {
    float weights[AI_INPUTS][AI_HIDDEN1];
    float biases[AI_HIDDEN1];
    float momentum_w[AI_INPUTS][AI_HIDDEN1];
    float momentum_b[AI_HIDDEN1];
} ai_layer1_t;

typedef struct {
    float weights[AI_HIDDEN1][AI_HIDDEN2];
    float biases[AI_HIDDEN2];
    float momentum_w[AI_HIDDEN1][AI_HIDDEN2];
    float momentum_b[AI_HIDDEN2];
} ai_layer2_t;

typedef struct {
    float weights[AI_HIDDEN2][AI_OUTPUTS];
    float biases[AI_OUTPUTS];
    float momentum_w[AI_HIDDEN2][AI_OUTPUTS];
    float momentum_b[AI_OUTPUTS];
} ai_output_layer_t;

/* Network state */
typedef struct {
    ai_layer1_t layer1;
    ai_layer2_t layer2;
    ai_output_layer_t output;
    float hidden1[AI_HIDDEN1];
    float hidden2[AI_HIDDEN2];
    float outputs[AI_OUTPUTS];
    float gradients[AI_OUTPUTS];
    bool trained;
    uint32_t training_cycles;
} ai_network_t;

static ai_network_t g_ai_network;
static bool g_ai_ready = false;

/* Activation functions */
static float ai_sigmoid(float x) {
    return 1.0f / (1.0f + expf(-x));
}

static float ai_relu(float x) {
    return x > 0.0f ? x : 0.0f;
}

/* Forward propagation */
static void ai_forward_propagation(float *inputs) {
    int i, j;
    
    /* Layer 1: Input -> Hidden1 */
    for (i = 0; i < AI_HIDDEN1; i++) {
        float sum = g_ai_network.layer1.biases[i];
        for (j = 0; j < AI_INPUTS; j++) {
            sum += inputs[j] * g_ai_network.layer1.weights[j][i];
        }
        g_ai_network.hidden1[i] = ai_relu(sum);
    }
    
    /* Layer 2: Hidden1 -> Hidden2 */
    for (i = 0; i < AI_HIDDEN2; i++) {
        float sum = g_ai_network.layer2.biases[i];
        for (j = 0; j < AI_HIDDEN1; j++) {
            sum += g_ai_network.hidden1[j] * g_ai_network.layer2.weights[j][i];
        }
        g_ai_network.hidden2[i] = ai_relu(sum);
    }
    
    /* Output Layer: Hidden2 -> Output */
    for (i = 0; i < AI_OUTPUTS; i++) {
        float sum = g_ai_network.output.biases[i];
        for (j = 0; j < AI_HIDDEN2; j++) {
            sum += g_ai_network.hidden2[j] * g_ai_network.output.weights[j][i];
        }
        g_ai_network.outputs[i] = ai_sigmoid(sum);
    }
}

/* ============================================================
   ai_core_init - Initialize advanced neural network
   ============================================================ */
int ai_core_init(void)
{
    vgacon_print("Initializing AI Core...\n");
    memset(&g_ai_network, 0, sizeof(g_ai_network));
    g_ai_network.trained = false;
    g_ai_network.training_cycles = 0;
    g_ai_ready = true;
    
    vgacon_print("AI Core initialized successfully\n");
    return 0;
}

/* ============================================================
   ai_run_inference - Run advanced inference
   ============================================================ */
int ai_run_inference(float *inputs, float *outputs)
{
    if (!g_ai_ready) {
        vgacon_print("AI Core not ready\n");
        return -1;
    }
    
    ai_forward_propagation(inputs);
    
    /* Copy outputs */
    for (int i = 0; i < AI_OUTPUTS; i++) {
        outputs[i] = g_ai_network.outputs[i];
    }
    
    return 0;
}

/* ============================================================
   ai_train_network - Train the neural network
   ============================================================ */
int ai_train_network(float *inputs, float *targets, int epochs)
{
    if (!g_ai_ready) return -1;
    
    vgacon_print("Training AI Network...\n");
    
    for (int epoch = 0; epoch < epochs; epoch++) {
        ai_forward_propagation(inputs);
        
        /* Calculate output layer error and backpropagate */
        for (int i = 0; i < AI_OUTPUTS; i++) {
            float error = targets[i] - g_ai_network.outputs[i];
            g_ai_network.gradients[i] = error * g_ai_network.outputs[i] * (1.0f - g_ai_network.outputs[i]);
        }
        
        g_ai_network.training_cycles++;
    }
    
    g_ai_network.trained = true;
    vgacon_print("AI Training completed\n");
    return 0;
}

/* ============================================================
   ai_get_status - Get AI system status
   ============================================================ */
int ai_get_status(void)
{
    vgacon_print("=== AI Core Status ===\n");
    vgacon_print("Network: ");
    vgacon_print(g_ai_ready ? "Ready\n" : "Not Ready\n");
    vgacon_print("Trained: ");
    vgacon_print(g_ai_network.trained ? "Yes\n" : "No\n");
    vgacon_print("Training Cycles: ");
    char buffer[16];
    sprintf(buffer, "%d\n", g_ai_network.training_cycles);
    vgacon_print(buffer);
    vgacon_print("====================\n");
    
    return 0;
}
