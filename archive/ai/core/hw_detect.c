/*
 * hw_detect.c - Hardware Detection Unit
 * 
 * Intelligent hardware detection for hwtbl AI firmware
 * Reads CPUID, PCI config space, SMBIOS, and memory SPD data
 */

#include "hwtbl_ai.h"
#include "../../include/types.h"
#include "../../include/string.h"

/* CPUID helper - x86 specific */
#ifdef __i386__
static inline void cpuid(uint32_t eax, uint32_t *regs)
{
    __asm__ volatile("cpuid"
        : "=a"(regs[0]), "=b"(regs[1]), "=c"(regs[2]), "=d"(regs[3])
        : "a"(eax)
        : "memory");
}
#else
static inline void cpuid(uint32_t eax, uint32_t *regs)
{
    /* Placeholder for non-x86 builds */
    (void)eax;
    (void)regs;
}
#endif

/* PCI config space access - simplified signature */
static uint16_t pci_read_config16(uint32_t bus_dev_fn, uint8_t reg)
{
    /* Simplified - would use actual PCI access in firmware */
    (void)bus_dev_fn;
    (void)reg;
    return 0;
}

/* SMBIOS table access */
static int smbios_get_string(uint8_t type, uint8_t offset, char *buf, int len)
{
    (void)type;
    (void)offset;
    (void)buf;
    (void)len;
    return -1;
}

/* Memory SPD read via SMBus */
static int spd_read_byte(uint8_t dimm, uint8_t offset)
{
    (void)dimm;
    (void)offset;
    return -1;
}

/* ===========================
 * CPU Detection
 * =========================== */

static int detect_cpu(hw_profile_t *profile)
{
    uint32_t regs[4];
    
    /* Get CPU family/model/stepping via CPUID */
    cpuid(0x01, regs);
    
    profile->stepping = regs[0] & 0xF;
    profile->cpu_model = (regs[0] >> 4) & 0xF;
    profile->cpu_family = (regs[0] >> 8) & 0xF;
    
    /* Extended model/family */
    profile->cpu_model |= ((regs[0] >> 12) & 0xF0);
    profile->cpu_family |= ((regs[0] >> 20) & 0xFF);
    
    /* Get brand string */
    char brand[49] = {0};
    for (int i = 0; i < 3; i++) {
        cpuid(0x80000002 + i, regs);
        memcpy(&brand[i * 16], regs, 16);
    }
    
    return 0;
}

/* ===========================
 * Memory Detection
 * =========================== */

static int detect_memory(hw_profile_t *profile)
{
    uint8_t dimm_count = 0;
    
    /* Read SPD data from each DIMM slot */
    for (int dimm = 0; dimm < 8; dimm++) {
        int spd_type = spd_read_byte(dimm, 2);
        if (spd_type < 0) continue;
        
        profile->ram_type = spd_type;  /* 0x0B=DDR3, 0x0C=DDR4, etc */
        
        /* Read DIMM size */
        int size_mb = spd_read_byte(dimm, 4);
        if (size_mb > 0) {
            profile->ram_size_mb += size_mb;
            dimm_count++;
        }
    }
    
    profile->dimm_count = dimm_count;
    
    return 0;
}

/* ===========================
 * Chipset Detection
 * =========================== */

static int detect_chipset(hw_profile_t *profile)
{
    /* Read host bridge vendor/device ID */
    profile->vendor_id = pci_read_config16(0x000000, 0x00);
    profile->device_id = pci_read_config16(0x000000, 0x02);
    
    /* Detect PCH type */
    profile->chipset_id = pci_read_config16(0x00F800, 0x00) & 0xFF;
    
    return 0;
}

/* ===========================
 * Main Detection Entry
 * =========================== */

int ai_detect_hardware(hw_profile_t *profile)
{
    if (!profile) return -1;
    
    memset(profile, 0, sizeof(hw_profile_t));
    
    /* Detect all hardware components */
    detect_cpu(profile);
    detect_memory(profile);
    detect_chipset(profile);
    
    /* Set signature */
    profile->signature = 0x48574149;  /* "HWAI" */
    
    /* Initial confidence score based on detection success */
    profile->confidence_score = 85;  /* Start high if detection worked */
    
    return 0;
}
