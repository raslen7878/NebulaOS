/*
 * NebulaOS System Identity Information
 */

#ifndef NEBULA_SYSTEM_INFO_H
#define NEBULA_SYSTEM_INFO_H

#include <types.h>

#define NEBULA_OS_NAME            "NebulaOS"
#define NEBULA_OS_VERSION_MAJOR   1
#define NEBULA_OS_VERSION_MINOR   0
#define NEBULA_OS_BUILD           "001"
#define NEBULA_OS_RELEASE_DATE    "2026-04-17"
#define NEBULA_OS_DEVICE_NAME     "NebulaOS Device"
#define NEBULA_OS_KERNEL_ARCH     "x86"
#define NEBULA_OS_FILESYSTEM      "FAT32"

typedef struct {
    const char *name;
    uint8_t version_major;
    uint8_t version_minor;
    const char *build;
    const char *release_date;
    const char *device_name;
    const char *kernel_arch;
    const char *filesystem;
} nebula_system_info_t;

const nebula_system_info_t *nebula_get_system_info(void);
const char *nebula_get_system_name(void);
const char *nebula_get_device_name(void);
const char *nebula_get_filesystem(void);

#endif /* NEBULA_SYSTEM_INFO_H */
