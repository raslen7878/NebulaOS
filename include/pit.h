/*
 * NebulaOS PIT Driver Definition
 *
 * Minimal abstraction for the 8254 Programmable Interval Timer.
 */

#ifndef NEBULA_PIT_H
#define NEBULA_PIT_H

#include "types.h"

#define PIT_IO_PORT_CHANNEL0 0x40
#define PIT_IO_PORT_COMMAND  0x43
#define PIT_FREQUENCY        1193180u
#define PIT_DEFAULT_HZ       100u

typedef struct {
    uint32_t frequency_hz;
    uint32_t divisor;
    uint32_t ticks;
    uint32_t seconds;
    bool initialized;
} pit_device_t;

int pit_init(uint32_t hz);
void pit_reset(void);
uint32_t pit_get_ticks(void);
uint32_t pit_get_seconds(void);
bool pit_is_initialized(void);
void pit_register_callback(void (*callback)(uint32_t));
void pit_irq_handler(void *ignored);

#endif /* NEBULA_PIT_H */
