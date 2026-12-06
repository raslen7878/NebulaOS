/*
 * NebulaOS Motherboard Driver Definition
 *
 * Minimal baseboard definition for compatibility and basic system reporting.
 */

#ifndef NEBULA_MOTHERBOARD_H
#define NEBULA_MOTHERBOARD_H

#include "types.h"

#define MOTHERBOARD_MANUFACTURER_LEN 32
#define MOTHERBOARD_NAME_LEN         32
#define MOTHERBOARD_VERSION_LEN      16
#define MOTHERBOARD_SERIAL_LEN       48
#define MOTHERBOARD_CHASSIS_LEN      32

typedef struct {
    char manufacturer[MOTHERBOARD_MANUFACTURER_LEN];
    char product_name[MOTHERBOARD_NAME_LEN];
    char version[MOTHERBOARD_VERSION_LEN];
    char serial[MOTHERBOARD_SERIAL_LEN];
    char chassis_type[MOTHERBOARD_CHASSIS_LEN];
    bool initialized;
} motherboard_info_t;

int motherboard_init(void);
int motherboard_get_info(motherboard_info_t *info);
const char *motherboard_get_manufacturer(void);
const char *motherboard_get_product_name(void);
const char *motherboard_get_version(void);
const char *motherboard_get_serial(void);
bool motherboard_is_present(void);

#endif /* NEBULA_MOTHERBOARD_H */
