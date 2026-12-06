/*
 * NebulaOS BIOS/Firmware Driver Definition
 *
 * Minimal firmware identity for system reporting and compatibility.
 */

#ifndef NEBULA_BIOS_H
#define NEBULA_BIOS_H

#include "types.h"

#define BIOS_VENDOR_LEN 32
#define BIOS_VERSION_LEN 32
#define BIOS_DATE_LEN 16

typedef struct {
    char vendor[BIOS_VENDOR_LEN];
    char version[BIOS_VERSION_LEN];
    char date[BIOS_DATE_LEN];
    uint16_t major_version;
    uint16_t minor_version;
    bool initialized;
} bios_info_t;

int bios_init(void);
int bios_get_info(bios_info_t *info);
const char *bios_get_vendor(void);
const char *bios_get_version(void);
const char *bios_get_date(void);
uint16_t bios_get_major_version(void);
uint16_t bios_get_minor_version(void);
bool bios_is_present(void);

#endif /* NEBULA_BIOS_H */
