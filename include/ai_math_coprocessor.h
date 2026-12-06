/*
 * NebulaOS AI Math Coprocessor Header
 * 
 * Specialized AI for mathematical calculations
 * Power-efficient alternative to CPU math operations
 */

#ifndef NEBULA_AI_MATH_COPROCESSOR_H
#define NEBULA_AI_MATH_COPROCESSOR_H

#include <types.h>

/* Math Coprocessor States */
typedef enum {
    MATH_CO_IDLE = 0,        /* Idle - 0.1W */
    MATH_CO_BASIC = 1,       /* Basic math - 0.5W */
    MATH_CO_ADVANCED = 2,    /* Advanced math - 1.0W */
    MATH_CO_SCIENTIFIC = 3,  /* Scientific - 2.0W */
    MATH_CO_AI = 4           /* AI calculations - 3.0W */
} math_co_state_t;

/* Math Operation Types */
typedef enum {
    MATH_ADD = 0,
    MATH_SUB = 1,
    MATH_MUL = 2,
    MATH_DIV = 3,
    MATH_POW = 4,
    MATH_SQRT = 5,
    MATH_SIN = 6,
    MATH_COS = 7,
    MATH_TAN = 8,
    MATH_LOG = 9,
    MATH_EXP = 10,
    MATH_MATRIX = 11,
    MATH_INTEGRAL = 12,
    MATH_DERIVATIVE = 13,
    MATH_AI_PREDICTION = 14
} math_op_t;

/* Main Functions */
int ai_math_coprocessor_init(void);
int ai_math_get_status(void);
int ai_math_set_power_mode(math_co_state_t mode);
int ai_math_toggle_cpu_bypass(void);

/* Basic Math Operations */
float ai_math_add(float a, float b);
float ai_math_multiply(float a, float b);
float ai_math_sqrt(float x);
float ai_math_sin(float x);
float ai_math_exp(float x);

/* Advanced Operations */
int ai_math_matrix_multiply(float *a, float *b, float *result, int rows_a, int cols_a, int cols_b);
float ai_math_predict_next(float *data, int length);

/* Performance Metrics */
float ai_math_get_energy_savings(void);

/* Power Management */
extern const char *math_co_state_names[];

#endif /* NEBULA_AI_MATH_COPROCESSOR_H */
