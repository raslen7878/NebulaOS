/*
 *  NebulaOS ATA/IDE Header
 */

#ifndef NEBULA_ATA_H
#define NEBULA_ATA_H

#include "../types.h"

/* ============================================================
   Drive Information
   ============================================================ */
typedef struct {
    bool     present;         /* هل القرص موجود؟ */
    uint32_t sectors;         /* عدد القطاعات */
    uint32_t sector_size;     /* حجم القطاع */
    uint32_t size_mb;         /* الحجم بالميجابايت */
    char     model[41];       /* اسم القرص */
} ata_drive_info_t;

/* ============================================================
   API
   ============================================================ */

/* تهيئة الأقراص */
int ata_init(void);

/* قراءة قطاع واحد (512 bytes) */
int ata_read_sector(uint8_t drive, uint32_t lba, uint8_t *buffer);

/* كتابة قطاع واحد */
int ata_write_sector(uint8_t drive, uint32_t lba, const uint8_t *buffer);

/* تعريف القرص */
int ata_identify(uint8_t drive, ata_drive_info_t *info);

/* معلومات القرص */
const ata_drive_info_t *ata_get_info(uint8_t drive);

#endif /* NEBULA_ATA_H */
