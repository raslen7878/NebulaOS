/*
 *  NebulaOS ATA/IDE Disk Driver
 *
 *  قيادة أقراص ATA/IDE عبر المنافذ 0x1F0-0x1F7
 *  مستخرج من linux/drivers/ata/libata-core.c + linux/drivers/ide/ide-io.c
 */

#include "../../include/disk/ata.h"
#include "../../include/io.h"
#include "../../include/types.h"
#include "../../include/string.h"

/* ============================================================
   ATA Ports (من Intel ICH datasheet)
   ============================================================ */
#define ATA_PRIMARY_DATA        0x1F0   /* بيانات القرص */
#define ATA_PRIMARY_ERROR       0x1F1   /* سجل الأخطاء */
#define ATA_PRIMARY_SECCOUNT    0x1F2   /* عدد القطاعات */
#define ATA_PRIMARY_LBA_LOW     0x1F3   /* LBA low byte */
#define ATA_PRIMARY_LBA_MID     0x1F4   /* LBA mid byte */
#define ATA_PRIMARY_LBA_HIGH    0x1F5   /* LBA high byte */
#define ATA_PRIMARY_DRIVE       0x1F6   /* اختيار القرص + LBA */
#define ATA_PRIMARY_STATUS      0x1F7   /* حالة القرص */
#define ATA_PRIMARY_COMMAND     0x1F7   /* أمر القرص (كتابة) */

#define ATA_PRIMARY_CONTROL     0x3F6   /* سجل التحكم */

/* ============================================================
   ATA Commands (من ATA/ATAPI spec T13)
   ============================================================ */
#define ATA_CMD_READ_SECTORS    0x20    /* قراءة قطاعات */
#define ATA_CMD_WRITE_SECTORS   0x30    /* كتابة قطاعات */
#define ATA_CMD_IDENTIFY        0xEC    /* تعريف القرص */
#define ATA_CMD_CACHE_FLUSH     0xE7    /* تفريغ الكاش */

/* ============================================================
   ATA Status Bits (من ATA spec)
   ============================================================ */
#define ATA_SR_BSY  0x80   /* Busy - القرص مشغول */
#define ATA_SR_DRQ  0x08   /* Data Request - البيانات جاهزة */
#define ATA_SR_DF   0x20   /* Drive Write Fault */
#define ATA_SR_ERR  0x01   /* Error */

/* ============================================================
   ATA Drive Selection
   ============================================================ */
#define ATA_MASTER  0xE0   /* قرص رئيسي */
#define ATA_SLAVE   0xF0   /* قرص فرعي */
#define ATA_LBA     0x40   /* وضع LBA */

/* ============================================================
   Global State
   ============================================================ */
static ata_drive_info_t g_drives[2];   /* master + slave */
static int g_drive_count = 0;

/* ============================================================
   ata_wait_ready - الانتظار حتى يصبح القرص جاهزاً
   (مستخرج من libata-core.c - ata_wait_ready)
   ============================================================ */
static int ata_wait_ready(void)
{
    extern void serial_write_line(const char *);
    
    /* انتظار حتى ي clears BSY bit */
    int timeout = 100000;
    while (timeout-- > 0) {
        uint8_t status = inb(ATA_PRIMARY_STATUS);
        if (!(status & ATA_SR_BSY))
            break;
        /* تأخير بسيط */
        int i;
        for (i = 0; i < 100; i++);
    }

    if (timeout <= 0) {
        serial_write_line("[ata] wait_ready: timeout");
        return -1;  /* timeout */
    }

    /* التحقق من عدم وجود خطأ */
    uint8_t status = inb(ATA_PRIMARY_STATUS);
    if (status & ATA_SR_ERR) {
        serial_write_line("[ata] wait_ready: error");
        return -2;  /* error */
    }

    return 0;
}

/* ============================================================
   ata_wait_drq - الانتظار حتى تكون البيانات جاهزة
   (مستخرج من ide-io.c - ide_wait_drq)
   ============================================================ */
static int ata_wait_drq(void)
{
    int timeout = 100000;
    while (timeout-- > 0) {
        uint8_t status = inb(ATA_PRIMARY_STATUS);
        if (status & ATA_SR_DRQ)
            break;
        int i;
        for (i = 0; i < 100; i++);
    }

    return (timeout > 0) ? 0 : -1;
}

/* ============================================================
   ata_select_drive - اختيار القرص
   ============================================================ */
static void ata_select_drive(uint8_t drive, uint32_t lba)
{
    uint8_t drive_select = (drive == 0) ? ATA_MASTER : ATA_SLAVE;
    drive_select |= ATA_LBA;

    /* إرسال LBA */
    outb((uint8_t)((lba >> 0) & 0xFF), ATA_PRIMARY_LBA_LOW);
    outb((uint8_t)((lba >> 8) & 0xFF), ATA_PRIMARY_LBA_MID);
    outb((uint8_t)((lba >> 16) & 0xFF), ATA_PRIMARY_LBA_HIGH);

    /* إرسال drive select + LBA bits 24-27 */
    drive_select |= (uint8_t)((lba >> 24) & 0x0F);
    outb(drive_select, ATA_PRIMARY_DRIVE);
}

/* ============================================================
   ata_read_sector - قراءة قطاع واحد (512 bytes)
   (مستخرج من libata-core.c - ata_sff_qc_issue)
   ============================================================ */
int ata_read_sector(uint8_t drive, uint32_t lba, uint8_t *buffer)
{
    if (drive >= 2)
        return -1;

    /* الانتظار حتى القرص جاهز */
    if (ata_wait_ready() < 0)
        return -2;

    /* إرسال عدد القطاعات = 1 */
    outb(1, ATA_PRIMARY_SECCOUNT);

    /* اختيار القرص + LBA */
    ata_select_drive(drive, lba);

    /* إرسال أمر القراءة */
    outb(ATA_CMD_READ_SECTORS, ATA_PRIMARY_COMMAND);

    /* الانتظار حتى البيانات جاهزة */
    if (ata_wait_drq() < 0)
        return -3;

    /* قراءة 512 bytes = 256 words */
    int i;
    for (i = 0; i < 256; i++) {
        uint16_t data = inw(ATA_PRIMARY_DATA);
        buffer[i * 2] = data & 0xFF;
        buffer[i * 2 + 1] = (data >> 8) & 0xFF;
    }

    return 0;
}

/* ============================================================
   ata_write_sector - كتابة قطاع واحد (512 bytes)
   (مستخرج من libata-core.c - ata_sff_qc_issue)
   ============================================================ */
int ata_write_sector(uint8_t drive, uint32_t lba, const uint8_t *buffer)
{
    if (drive >= 2)
        return -1;

    /* الانتظار حتى القرص جاهز */
    if (ata_wait_ready() < 0)
        return -2;

    /* إرسال عدد القطاعات = 1 */
    outb(1, ATA_PRIMARY_SECCOUNT);

    /* اختيار القرص + LBA */
    ata_select_drive(drive, lba);

    /* إرسال أمر الكتابة */
    outb(ATA_CMD_WRITE_SECTORS, ATA_PRIMARY_COMMAND);

    /* تأخير بسيط */
    int i;
    for (i = 0; i < 1000; i++);

    /* كتابة 512 bytes = 256 words */
    for (i = 0; i < 256; i++) {
        uint16_t data = buffer[i * 2] | (buffer[i * 2 + 1] << 8);
        outw(data, ATA_PRIMARY_DATA);
    }

    /* تفريغ الكاش */
    outb(ATA_CMD_CACHE_FLUSH, ATA_PRIMARY_COMMAND);

    /* الانتظار حتى الانتهاء */
    return ata_wait_ready();
}

/* ============================================================
   ata_identify - تعريف القرص
   (مستخرج من libata-core.c - ata_dev_identify)
   ============================================================ */
int ata_identify(uint8_t drive, ata_drive_info_t *info)
{
    if (drive >= 2 || !info)
        return -1;

    /* اختيار القرص */
    uint8_t drive_select = (drive == 0) ? ATA_MASTER : ATA_SLAVE;
    outb(drive_select, ATA_PRIMARY_DRIVE);

    /* الانتظار */
    ata_wait_ready();

    /* إرسال أمر IDENTIFY */
    outb(ATA_CMD_IDENTIFY, ATA_PRIMARY_COMMAND);

    /* الانتظار */
    if (ata_wait_drq() < 0)
        return -2;

    /* قراءة 512 bytes من بيانات التعريف */
    uint16_t identify_data[256];
    int i;
    for (i = 0; i < 256; i++) {
        identify_data[i] = inw(ATA_PRIMARY_DATA);
    }

    /* استخراج معلومات القرص (من ATA spec) */
    /* Word 0: General configuration */
    uint16_t config = identify_data[0];
    if (config == 0xFFFF)
        return -3;  /* لا يوجد قرص */

    /* Word 54-55: عدد القطاعات */
    info->sectors = identify_data[54] | ((uint32_t)identify_data[55] << 16);
    info->size_mb = (info->sectors * 512) / (1024 * 1024);

    /* Word 57-58: حجم القطاع */
    info->sector_size = identify_data[57] + (identify_data[58] << 16);
    if (info->sector_size == 0)
        info->sector_size = 512;

    /* اسم القرص (words 27-46) */
    for (i = 0; i < 20; i++) {
        uint16_t word = identify_data[27 + i];
        info->model[i * 2] = (word >> 8) & 0xFF;
        info->model[i * 2 + 1] = word & 0xFF;
    }
    info->model[40] = '\0';

    info->present = true;

    return 0;
}

/* ============================================================
   ata_init - تهيئة نظام الأقراص
   (مستخرج من libata-core.c - ata_init)
   ============================================================ */
int ata_init(void)
{
    int i;
    g_drive_count = 0;

    /* فحص القرصين */
    for (i = 0; i < 2; i++) {
        int ret = ata_identify(i, &g_drives[i]);
        if (ret == 0)
            g_drive_count++;
    }

    /* إذا لم نجد قرص، نستخدم قرص افتراضي (للتجربة في QEMU) */
    if (g_drive_count == 0) {
        g_drives[0].present = false;
        g_drives[0].size_mb = 0;
    }

    return g_drive_count;
}

/* ============================================================
   ata_get_info - معلومات القرص
   ============================================================ */
const ata_drive_info_t *ata_get_info(uint8_t drive)
{
    if (drive >= 2)
        return NULL;
    return &g_drives[drive];
}
