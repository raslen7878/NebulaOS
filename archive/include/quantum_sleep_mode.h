/*
 * NebulaOS Quantum Sleep Mode Header
 * 
 * Revolutionary sleep technology using quantum mechanics
 */

#ifndef NEBULA_QUANTUM_SLEEP_MODE_H
#define NEBULA_QUANTUM_SLEEP_MODE_H

#include <types.h>

/* Quantum Sleep States */
typedef enum {
    QUANTUM_SLEEP_NORMAL = 0,    /* Normal quantum sleep - 0.01W */
    QUANTUM_SLEEP_DEEP = 1,      /* Deep quantum sleep - 0.005W */
    QUANTUM_SLEEP_SUPERPOSITION = 2, /* Superposition state - 0.001W */
    QUANTUM_SLEEP_ENTANGLED = 3,  /* Entangled state - 0.0001W */
    QUANTUM_SLEEP_HIBERNATION = 4 /* Quantum hibernation - 0.00001W */
} quantum_sleep_state_t;

/* Main Functions */
int quantum_sleep_init(void);
int quantum_sleep_get_status(void);
int quantum_sleep_test_all(void);

/* Sleep Mode Functions */
int quantum_sleep_normal(void);
int quantum_sleep_deep(void);
int quantum_sleep_superposition(void);
int quantum_sleep_entangled(void);
int quantum_sleep_hibernation(void);

/* Wake Functions */
int quantum_wake_instant(void);

/* Performance Metrics */
float quantum_sleep_get_power_savings_watts(void);

#endif /* NEBULA_QUANTUM_SLEEP_MODE_H */
