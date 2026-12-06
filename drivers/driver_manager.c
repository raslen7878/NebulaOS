#include "../include/driver.h"
#include "../include/string.h"
#include "../include/serial.h"
#include "../include/vgacon.h"

/* Weak symbols for optional auto-registered drivers (e.g., driver_stub, network). */
extern int driver_stub_register(void) __attribute__((weak));
extern int driver_network_register(void) __attribute__((weak));

/* Simple fixed-size registry */
#define MAX_DRIVERS 64
static const driver_ops_t *g_drivers[MAX_DRIVERS];
static int g_driver_count = 0;

int driver_register(const driver_ops_t *ops)
{
    int i;
    if (!ops || !ops->name) return -1;
    if (g_driver_count >= MAX_DRIVERS) return -1;
    /* prevent duplicate names */
    for (i = 0; i < g_driver_count; i++) {
        if (strcmp(g_drivers[i]->name, ops->name) == 0) return -1;
        if (g_drivers[i] == ops) return -1;
    }
    g_drivers[g_driver_count++] = ops;
    /* Log registration */
    serial_write("[drivers] driver registered: ");
    serial_write_line(ops->name);
    /* registration logged above */
    return 0;
}

const driver_ops_t *driver_find_by_name(const char *name)
{
    int i;
    if (!name) return 0;
    for (i = 0; i < g_driver_count; i++) {
        if (strcmp(g_drivers[i]->name, name) == 0) return g_drivers[i];
    }
    return 0;
}

int drivers_init_all(void)
{
    int i;

    serial_write_line("[drivers] drivers_init_all() called");

    /* Attempt to auto-register built-in drivers (stub, network) if present */
    if (driver_stub_register) driver_stub_register();
    if (driver_network_register) driver_network_register();

    /* Debug: list registered drivers */
    if (g_driver_count > 0) {
        serial_write("[drivers] Registered drivers:\n");
        for (i = 0; i < g_driver_count; i++) {
            serial_write(" - ");
            serial_write_line(g_drivers[i]->name);
        }
    }

    for (i = 0; i < g_driver_count; i++) {
        if (g_drivers[i]->init) {
            g_drivers[i]->init();
        }
    }
    return 0;
}
