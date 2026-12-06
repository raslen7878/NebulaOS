/*
 * NebulaOS Time Dilation Mode Header
 * 
 * Revolutionary time manipulation system
 */

#ifndef NEBULA_TIME_DILATION_MODE_H
#define NEBULA_TIME_DILATION_MODE_H

#include <types.h>

/* Time Dilation States */
typedef enum {
    TIME_DILATION_OFF = 0,        /* Off - normal time */
    TIME_DILATION_SLOW = 1,       /* Slow time - 2x processing */
    TIME_DILATION_QUANTUM = 2,    /* Quantum dilation - 10x processing */
    TIME_DILATION_RELATIVISTIC = 3, /* Relativistic - 100x processing */
    TIME_DILATION_OMNISCIENT = 4,  /* Omniscient - 1000x processing */
    TIME_DILATION_INFINITE = 5     /* Infinite - unlimited processing */
} time_dilation_state_t;

/* Main Functions */
int time_dilation_mode_init(void);
int time_dilation_get_status(void);
int time_dilation_test_all_modes(void);

/* Time Dilation Functions */
int time_dilation_set_state(time_dilation_state_t state);
int time_dilation_perform_cycle(void);
int time_dilation_create_loop(uint32_t iterations);
int time_dilation_quantum_travel(uint32_t target_timestamp);

/* Performance Metrics */
float time_dilation_get_speed_multiplier(void);
float time_dilation_get_energy_consumption(void);

#endif /* NEBULA_TIME_DILATION_MODE_H */
