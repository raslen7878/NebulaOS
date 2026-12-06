/*
 * NebulaOS Negative Charging System Header
 * 
 * Revolutionary technology for wireless battery attraction
 * Uses negative charges to attract positive energy
 */

#ifndef NEBULA_NEGATIVE_CHARGING_SYSTEM_H
#define NEBULA_NEGATIVE_CHARGING_SYSTEM_H

#include <types.h>

/* Negative Charging States */
typedef enum {
    NEG_CHARGE_OFF = 0,        /* Off - 0W */
    NEG_CHARGE_PASSIVE = 1,    /* Passive negative - 0W */
    NEG_CHARGE_QUANTUM = 2,    /* Quantum negative - -5W */
    NEG_CHARGE_PLASMA = 3,     /* Plasma negative - -10W */
    NEG_CHARGE_DIMENSIONAL = 4, /* Dimensional negative - -20W */
    NEG_CHARGE_INFINITE = 5    /* Infinite negative - -100W */
} neg_charge_state_t;

/* Main Functions */
int negative_charging_init(void);
int neg_charge_get_status(void);
int neg_charge_test_all(void);

/* Charging Mode Functions */
int neg_charge_passive(void);
int neg_charge_quantum(void);
int neg_charge_plasma(void);
int neg_charge_dimensional(void);
int neg_charge_infinite(void);

/* Wireless Functions */
int wireless_battery_attraction(void);

/* Performance Metrics */
float neg_charge_get_net_power_watts(void);

#endif /* NEBULA_NEGATIVE_CHARGING_SYSTEM_H */
