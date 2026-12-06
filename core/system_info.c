/*
 * NebulaOS System Identity Implementation
 */

#include "../include/system_info.h"

static const nebula_system_info_t g_system_info = {
    .name = NEBULA_OS_NAME,
    .version_major = NEBULA_OS_VERSION_MAJOR,
    .version_minor = NEBULA_OS_VERSION_MINOR,
    .build = NEBULA_OS_BUILD,
    .release_date = NEBULA_OS_RELEASE_DATE,
    .device_name = NEBULA_OS_DEVICE_NAME,
    .kernel_arch = NEBULA_OS_KERNEL_ARCH,
    .filesystem = NEBULA_OS_FILESYSTEM
};

const nebula_system_info_t *nebula_get_system_info(void)
{
    return &g_system_info;
}

const char *nebula_get_system_name(void)
{
    return g_system_info.name;
}

const char *nebula_get_device_name(void)
{
    return g_system_info.device_name;
}

const char *nebula_get_filesystem(void)
{
    return g_system_info.filesystem;
}
