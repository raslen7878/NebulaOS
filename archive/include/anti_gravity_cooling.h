/*
 * NebulaOS Anti-Gravity Cooling System Header
 * 
 * Revolutionary cooling technology that uses NO power
 */

#ifndef NEBULA_ANTI_GRAVITY_COOLING_H
#define NEBULA_ANTI_GRAVITY_COOLING_H

#include <types.h>

/* Anti-Gravity Cooling States */
typedef enum {
    AG_COOLING_OFF = 0,        /* Off - 0W */
    AG_COOLING_PASSIVE = 1,    /* Passive anti-gravity - 0W */
    AG_COOLING_QUANTUM = 2,    /* Quantum vacuum - 0W */
    AG_COOLING_PLASMA = 3,     /* Plasma dissipation - 0W */
    AG_COOLING_NANO = 4,       /* Nanotube conduction - 0W */
    AG_COOLING_DIMENSIONAL = 5  /* Dimensional heat transfer - 0W */
} ag_cooling_state_t;

/* Main Functions */
int anti_gravity_cooling_init(void);
int ag_cooling_get_status(void);
int ag_cooling_test_all(void);

/* Cooling Mode Functions */
int ag_cooling_passive(void);
int ag_cooling_quantum_vacuum(void);
int ag_cooling_plasma(void);
int ag_cooling_nanotube(void);
int ag_cooling_dimensional(void);
int ag_cooling_auto_adjust(void);

/* Performance Metrics */
uint32_t ag_cooling_get_power_savings_watts(void);

#endif /* NEBULA_ANTI_GRAVITY_COOLING_H */
