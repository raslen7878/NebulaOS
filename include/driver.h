/* Driver interface for NebulaOS */
#ifndef INCLUDE_DRIVER_H
#define INCLUDE_DRIVER_H

#include <stdint.h>

typedef struct driver_ops {
    const char *name;
    int (*probe)(uint16_t vendor_id, uint16_t device_id);
    int (*init)(void);
    int (*shutdown)(void);
    int (*read)(void *buf, int len);
    int (*write)(const void *buf, int len);
} driver_ops_t;

/* Register a driver implementation with the kernel driver manager. */
int driver_register(const driver_ops_t *ops);

/* Find a registered driver by name. Returns NULL if not found. */
const driver_ops_t *driver_find_by_name(const char *name);

/* Initialize all registered drivers (called during boot or on demand). */
int drivers_init_all(void);

#endif /* INCLUDE_DRIVER_H */
