/*
 *  NebulaOS FAT32 Filesystem Driver
 *
 *  نظام ملفات FAT32 - قراءة وكتابة الملفات على القرص
 *  مستخرج من linux/fs/fat/ (fatent.c, inode.c, dir.c)
 */

#include "../../include/fs_fat32.h"
#include "../../include/disk/ata.h"
#include "../../include/string.h"

/* ============================================================
   FAT32 Structures (من FAT32 spec)
   ============================================================ */

/* Boot Sector (sector 0) */
typedef struct {
    uint8_t  jump_boot[3];          /* 0x00: EB 58 90 */
    uint8_t  oem_name[8];           /* 0x03: "MSWIN4.1" */
    uint16_t bytes_per_sector;      /* 0x0B: عادة 512 */
    uint8_t  sectors_per_cluster;   /* 0x0D */
    uint16_t reserved_sectors;      /* 0x0E */
    uint8_t  fat_count;             /* 0x10 */
    uint16_t root_entry_count;      /* 0x11: 0 لـ FAT32 */
    uint16_t total_sectors_16;      /* 0x13: 0 لـ FAT32 */
    uint8_t  media_type;            /* 0x15 */
    uint16_t fat_size_16;           /* 0x16: 0 لـ FAT32 */
    uint16_t sectors_per_track;     /* 0x18 */
    uint16_t heads;                 /* 0x1A */
    uint32_t hidden_sectors;        /* 0x1C */
    uint32_t total_sectors_32;      /* 0x20 */
    uint32_t fat_size_32;           /* 0x24 */
    uint16_t ext_flags;             /* 0x28 */
    uint16_t fs_version;            /* 0x2A */
    uint32_t root_cluster;          /* 0x2C */
    uint16_t fs_info_sector;        /* 0x30 */
    uint16_t backup_boot_sector;    /* 0x32 */
    uint8_t  reserved[12];          /* 0x34 */
    uint8_t  drive_number;          /* 0x40 */
    uint8_t  nt_flags;              /* 0x41 */
    uint8_t  signature;             /* 0x42: 0x29 */
    uint32_t volume_id;             /* 0x43 */
    uint8_t  volume_label[11];      /* 0x47 */
    uint8_t  fs_type[8];            /* 0x52: "FAT32   " */
} __attribute__((packed)) fat32_boot_sector_t;

/* Directory Entry */
/* (مُعرف في fs_fat32.h) */

/* ============================================================
   FAT32 Global State
   ============================================================ */
static fat32_boot_sector_t g_boot;
static uint32_t g_fat_start_sector;
static uint32_t g_data_start_sector;
static uint32_t g_sectors_per_cluster;
static uint32_t g_root_cluster;
static uint8_t g_sector_buffer[512];
static int g_fat32_initialized = 0;

/* ============================================================
   Helper: تحويل اسم الملف إلى FAT32 format
   ============================================================ */
static void fat32_make_name(const char *name, uint8_t *fat_name)
{
    int i;

    /* ملء بالمسافات */
    for (i = 0; i < 11; i++)
        fat_name[i] = ' ';

    /* نسخ الاسم والامتداد */
    int dot_pos = -1;
    int len = 0;
    while (name[len]) {
        if (name[len] == '.')
            dot_pos = len;
        len++;
    }

    /* الاسم (حتى 8 أحرف) */
    int name_len = (dot_pos >= 0) ? dot_pos : len;
    if (name_len > 8) name_len = 8;
    for (i = 0; i < name_len; i++) {
        char c = name[i];
        if (c >= 'a' && c <= 'z')
            c = c - 'a' + 'A';
        fat_name[i] = c;
    }

    /* الامتداد (حتى 3 أحرف) */
    if (dot_pos >= 0) {
        int ext_len = len - dot_pos - 1;
        if (ext_len > 3) ext_len = 3;
        for (i = 0; i < ext_len; i++) {
            char c = name[dot_pos + 1 + i];
            if (c >= 'a' && c <= 'z')
                c = c - 'a' + 'A';
            fat_name[8 + i] = c;
        }
    }
}

/* ============================================================
   Helper: قراءة قطاع من القرص
   ============================================================ */
static int read_sector(uint32_t lba, uint8_t *buffer)
{
    return ata_read_sector(0, lba, buffer);
}

/* ============================================================
   Helper: قراءة cluster إلى buffer
   ============================================================ */
static int read_cluster(uint32_t cluster, uint8_t *buffer)
{
    uint32_t sector = g_data_start_sector + (cluster - 2) * g_sectors_per_cluster;
    int i;

    for (i = 0; i < (int)g_sectors_per_cluster; i++) {
        if (read_sector(sector + i, buffer + i * 512) < 0)
            return -1;
    }

    return 0;
}

/* ============================================================
   Helper: قراءة FAT entry
   ============================================================ */
static uint32_t fat32_get_fat_entry(uint32_t cluster)
{
    /* حساب موقع FAT entry */
    uint32_t fat_sector = g_fat_start_sector + (cluster * 4) / 512;
    uint32_t fat_offset = (cluster * 4) % 512;

    if (read_sector(fat_sector, g_sector_buffer) < 0)
        return 0xFFFFFFFF;

    uint32_t entry = *(uint32_t *)(g_sector_buffer + fat_offset);
    return entry & 0x0FFFFFFF;  /* FAT32 uses 28 bits */
}

/* ============================================================
   Helper: مقارنة أسماء الملفات
   ============================================================ */
static int fat32_name_match(const uint8_t *fat_name, const char *name)
{
    uint8_t expected[11];
    fat32_make_name(name, expected);

    int i;
    for (i = 0; i < 11; i++) {
        if (fat_name[i] != expected[i])
            return 0;
    }
    return 1;
}

/* ============================================================
   Helper: استخراج اسم ملف من directory entry
   ============================================================ */
static void fat32_extract_name(const fat32_direntry_t *entry, char *name, int max_len)
{
    int i, pos = 0;

    /* الاسم */
    for (i = 0; i < 8 && pos < max_len - 1; i++) {
        if (entry->name[i] == ' ') break;
        name[pos++] = entry->name[i];
    }

    /* الامتداد */
    if (entry->ext[0] != ' ') {
        name[pos++] = '.';
        for (i = 0; i < 3 && pos < max_len - 1; i++) {
            if (entry->ext[i] == ' ') break;
            name[pos++] = entry->ext[i];
        }
    }

    name[pos] = '\0';
}

/* ============================================================
   fat32_init - تهيئة نظام الملفات
   ============================================================ */
int fat32_init(void)
{
    int ret;
    extern void serial_write_line(const char *);
    extern void serial_write_hex(uint32_t);

    /* قراءة boot sector */
    ret = read_sector(0, (uint8_t *)&g_boot);
    if (ret < 0) {
        serial_write_line("[fat32] read_sector(0) failed");
        return -1;
    }

    /* التحقق من FAT32 */
    if (g_boot.fs_type[0] != 'F' || g_boot.fs_type[4] != '3' ||
        g_boot.fs_type[5] != '2') {
        serial_write_line("[fat32] not FAT32 filesystem");
        return -2;  /* ليس FAT32 */
    }

    /* استخراج المعلومات */
    g_sectors_per_cluster = g_boot.sectors_per_cluster;
    g_root_cluster = g_boot.root_cluster;
    g_fat_start_sector = g_boot.reserved_sectors;
    g_data_start_sector = g_boot.reserved_sectors +
                          (g_boot.fat_size_32 * g_boot.fat_count);

    g_fat32_initialized = 1;
    serial_write_line("[fat32] initialized successfully");

    return 0;
}

/* ============================================================
   fat32_read_file - قراءة ملف من القرص
   ============================================================ */
int fat32_read_file(const char *path, char *buffer, int max_size)
{
    if (!g_fat32_initialized)
        return -1;

    /* إيجاد الملف في الدليل الجذري */
    uint32_t cluster = g_root_cluster;
    char filename[64];

    /* تحليل المسار للحصول على اسم الملف */
    const char *fname = path;
    const char *p = path;
    while (*p) {
        if (*p == '/')
            fname = p + 1;
        p++;
    }

    if (fname[0] == '\0')
        return -2;  /* مسار فارغ */

    /* البحث في الدليل الجذري */
    while (cluster < 0x0FFFFFF8 && cluster >= 2) {
        uint8_t cluster_data[512 * 32];  /* cluster واحد */
        if (read_cluster(cluster, cluster_data) < 0)
            return -3;

        /* فحص كل directory entry في الـ cluster */
        fat32_direntry_t *entries = (fat32_direntry_t *)cluster_data;
        int entries_per_cluster = (512 * g_sectors_per_cluster) / sizeof(fat32_direntry_t);
        int i;

        for (i = 0; i < entries_per_cluster; i++) {
            /* نهاية الدليل */
            if (entries[i].name[0] == 0x00)
                return -4;  /* الملف غير موجود */

            /* entry محذوف */
            if (entries[i].name[0] == 0xE5)
                continue;

            /* مقارنة الاسم */
            if (fat32_name_match(entries[i].name, fname)) {
                /* وجدنا الملف! قراءته */
                uint32_t file_cluster = entries[i].cluster_low |
                                       ((uint32_t)entries[i].cluster_high << 16);
                uint32_t file_size = entries[i].file_size;

                /* قراءة الملف cluster by cluster */
                uint32_t bytes_read = 0;
                while (file_cluster < 0x0FFFFFF8 && bytes_read < file_size) {
                    uint8_t *cluster_buf = cluster_data;
                    read_cluster(file_cluster, cluster_buf);

                    uint32_t to_read = file_size - bytes_read;
                    if (to_read > (uint32_t)(512 * g_sectors_per_cluster))
                        to_read = 512 * g_sectors_per_cluster;

                    if (bytes_read + to_read > (uint32_t)max_size)
                        to_read = max_size - bytes_read;

                    memcpy(buffer + bytes_read, cluster_buf, to_read);
                    bytes_read += to_read;

                    /* cluster التالي */
                    file_cluster = fat32_get_fat_entry(file_cluster);
                }

                buffer[bytes_read] = '\0';
                return bytes_read;
            }
        }

        /* cluster التالي في الدليل */
        cluster = fat32_get_fat_entry(cluster);
    }

    return -4;  /* الملف غير موجود */
}

/* ============================================================
   fat32_list_dir - قراءة محتويات مجلد
   ============================================================ */
int fat32_list_dir(const char *path, fat32_direntry_t *entries, int max_entries)
{
    if (!g_fat32_initialized)
        return -1;

    uint32_t cluster = g_root_cluster;
    int count = 0;

    while (cluster < 0x0FFFFFF8 && cluster >= 2 && count < max_entries) {
        uint8_t cluster_data[512 * 32];
        if (read_cluster(cluster, cluster_data) < 0)
            return -1;

        fat32_direntry_t *dir_entries = (fat32_direntry_t *)cluster_data;
        int entries_per_cluster = (512 * g_sectors_per_cluster) / sizeof(fat32_direntry_t);
        int i;

        for (i = 0; i < entries_per_cluster && count < max_entries; i++) {
            if (dir_entries[i].name[0] == 0x00)
                return count;

            if (dir_entries[i].name[0] == 0xE5)
                continue;

            memcpy(&entries[count], &dir_entries[i], sizeof(fat32_direntry_t));
            count++;
        }

        cluster = fat32_get_fat_entry(cluster);
    }

    return count;
}

/* ============================================================
   fat32_get_volume_label - الحصول على اسم الـ volume
   ============================================================ */
int fat32_get_volume_label(char *label, int max_len)
{
    if (!g_fat32_initialized)
        return -1;

    /* من boot sector */
    int i;
    for (i = 0; i < 11 && i < max_len - 1; i++) {
        label[i] = g_boot.volume_label[i];
        if (label[i] == ' ') label[i] = '\0';
    }
    label[i] = '\0';

    return 0;
}
