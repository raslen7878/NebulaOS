/*
 * NebulaOS BIOS Driver
 *
 * Minimal firmware identity, suitable for basic reporting and OS compatibility.
 */

#include "../include/bios.h"
#include "../include/string.h"

static bios_info_t g_bios = {
    .vendor = "Dell Inc.",
    .version = "A00",
    .date = "2024-03-15",
    .major_version = 1,
    .minor_version = 0,
    .initialized = false,
};

int bios_init(void)
{
    g_bios.initialized = true;
    return 0;
}

int bios_get_info(bios_info_t *info)
{
    if (!info) {
        return -1;
    }

    memcpy(info, &g_bios, sizeof(g_bios));
    return 0;
}

const char *bios_get_vendor(void)
{
    return g_bios.vendor;
}

const char *bios_get_version(void)
{
    return g_bios.version;
}

const char *bios_get_date(void)
{
    return g_bios.date;
}

uint16_t bios_get_major_version(void)
{
    return g_bios.major_version;
}

uint16_t bios_get_minor_version(void)
{
    return g_bios.minor_version;
}

bool bios_is_present(void)
{
    return g_bios.initialized;
}
