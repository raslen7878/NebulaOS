/*
 * NebulaOS PIT Driver (8254-compatible)
 *
 * Minimal implementation for the system timer, used as the basic tick
 * source for scheduler and uptime logic.
 */

#include "../include/pit.h"
#include "../include/io.h"

#define PIT_MAX_CALLBACKS 8

typedef void (*pit_callback_t)(uint32_t);

static pit_device_t g_pit = {
    .frequency_hz = PIT_DEFAULT_HZ,
    .divisor = 0,
    .ticks = 0,
    .seconds = 0,
    .initialized = false,
};

static pit_callback_t g_callbacks[PIT_MAX_CALLBACKS];
static uint32_t g_callback_count = 0;

static void pit_tick(void)
{
    uint32_t i;

    g_pit.ticks++;
    if (g_pit.ticks % g_pit.frequency_hz == 0) {
        g_pit.seconds++;
    }

    for (i = 0; i < g_callback_count; i++) {
        if (g_callbacks[i]) {
            g_callbacks[i](g_pit.ticks);
        }
    }
}

int pit_init(uint32_t hz)
{
    uint32_t divisor;

    if (hz == 0) {
        hz = PIT_DEFAULT_HZ;
    }

    g_pit.frequency_hz = hz;
    divisor = PIT_FREQUENCY / hz;

    if (divisor == 0) {
        divisor = 1;
    }

    g_pit.divisor = divisor;

    outb(0x36, PIT_IO_PORT_COMMAND);
    outb((uint8_t)(divisor & 0xFF), PIT_IO_PORT_CHANNEL0);
    outb((uint8_t)((divisor >> 8) & 0xFF), PIT_IO_PORT_CHANNEL0);

    g_pit.ticks = 0;
    g_pit.seconds = 0;
    g_pit.initialized = true;

    return 0;
}

void pit_reset(void)
{
    g_pit.ticks = 0;
    g_pit.seconds = 0;
    g_pit.initialized = false;
    pit_init(PIT_DEFAULT_HZ);
}

uint32_t pit_get_ticks(void)
{
    return g_pit.ticks;
}

uint32_t pit_get_seconds(void)
{
    return g_pit.seconds;
}

bool pit_is_initialized(void)
{
    return g_pit.initialized;
}

void pit_register_callback(void (*callback)(uint32_t))
{
    uint32_t i;

    if (!callback || g_callback_count >= PIT_MAX_CALLBACKS) {
        return;
    }

    for (i = 0; i < g_callback_count; i++) {
        if (g_callbacks[i] == callback) {
            return;
        }
    }

    g_callbacks[g_callback_count++] = callback;
}

void pit_irq_handler(void *ignored)
{
    (void)ignored;
    pit_tick();
}
