/*
 * Neural Network Header
 */

#ifndef NEURAL_NET_H
#define NEURAL_NET_H

#include <stdint.h>

// Function prototypes
void neural_net_init(int input_size, int hidden_size, int output_size);
void neural_net_predict(const float* input, float* output);
float ai_predict_load(const float* features, int num_features);

#endif