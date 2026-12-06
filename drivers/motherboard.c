/*
 * NebulaOS Motherboard Driver
 *
 * Minimal baseboard definition for basic system identification and reporting.
 * This is intentionally lightweight: it does not emulate full DMI scanning,
 * but it provides a stable board identity for the kernel and basic apps.
 */

#include "../include/motherboard.h"
#include "../include/string.h"

static motherboard_info_t g_motherboard = {
    .manufacturer = "Dell Inc.",
    .product_name = "084J0R",
    .version = "A00",
    .serial = ".4MSJFY1.CN7016332L00PC.",
    .chassis_type = "Desktop",
    .initialized = false,
};

int motherboard_init(void)
{
    g_motherboard.initialized = true;
    return 0;
}

int motherboard_get_info(motherboard_info_t *info)
{
    if (!info) {
        return -1;
    }

    memcpy(info, &g_motherboard, sizeof(g_motherboard));
    return 0;
}

const char *motherboard_get_manufacturer(void)
{
    return g_motherboard.manufacturer;
}

const char *motherboard_get_product_name(void)
{
    return g_motherboard.product_name;
}

const char *motherboard_get_version(void)
{
    return g_motherboard.version;
}

const char *motherboard_get_serial(void)
{
    return g_motherboard.serial;
}

bool motherboard_is_present(void)
{
    return g_motherboard.initialized;
}
