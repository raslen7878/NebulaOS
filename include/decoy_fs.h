/*
 * decoy_fs.h - Decoy Filesystem System
 * 
 * Revolutionary: Fake filesystem that intruders see after breaching camouflage
 * Complete with fake passwords, fake secrets, and time-wasting decoys
 * 
 * Features:
 * - Fake password files
 * - Fake secret documents
 * - Fake crypto keys (useless)
 * - Fake system logs
 * - Infinite loop directories
 * - Time-wasting archives
 */

#ifndef HWTBL_DECOY_FS_H
#define HWTBL_DECOY_FS_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define DECOYFS_MAGIC           0x4445434F  /* "DECO" */
#define DECOYFS_MAX_FILES       128
#define DECOYFS_MAX_DIRS        32
#define DECOYFS_MAX_FILE_SIZE   65536
#define DECOYFS_MAX_PATH_LEN    256

/* ===========================
 * Fake File Types
 * =========================== */
typedef enum {
    DECOY_TYPE_FAKE_PASSWORDS = 0,   /* Fake passwords.txt */
    DECOY_TYPE_FAKE_SECRETS = 1,     /* Fake secret documents */
    DECOY_TYPE_FAKE_KEYS = 2,        /* Fake crypto keys */
    DECOY_TYPE_FAKE_LOGS = 3,        /* Fake system logs */
    DECOY_TYPE_FAKE_DATABASE = 4,    /* Fake database dump */
    DECOY_TYPE_FAKE_EMAILS = 5,      /* Fake emails */
    DECOY_TYPE_FAKE_PHOTOS = 6,      /* Fake photos (corrupt) */
    DECOY_TYPE_FAKE_BACKUPS = 7,     /* Fake backups (corrupt) */
    DECOY_TYPE_INFINITE_LOOP = 8,    /* Directory that loops forever */
    DECOY_TYPE_TIME_WASTER = 9,      /* Archive that takes hours to extract */
    DECOY_TYPE_FAKE_TROLL = 10       /* Files that troll the hacker */
} decoy_file_type_t;

/* ===========================
 * Decoy File Entry
 * =========================== */
typedef struct {
    char     path[DECOYFS_MAX_PATH_LEN];
    uint8_t  type;                    /* decoy_file_type_t */
    uint32_t size_bytes;
    uint32_t fake_hash;
    uint64_t fake_mtime;
    uint32_t open_count;
    uint32_t read_count;
    uint32_t time_wasted_ms;
    bool     is_troll_file;
    uint8_t  reserved[3];
} __attribute__((packed)) decoy_file_entry_t;

/* ===========================
 * Decoy Directory
 * =========================== */
typedef struct {
    char     path[DECOYFS_MAX_PATH_LEN];
    uint32_t file_count;
    uint32_t subdir_count;
    uint32_t access_count;
    bool     is_infinite_loop;
    bool     is_access_denied_loop;
    uint8_t  reserved[2];
} __attribute__((packed)) decoy_dir_entry_t;

/* ===========================
 * Decoy Filesystem Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* File entries */
    decoy_file_entry_t files[DECOYFS_MAX_FILES];
    uint32_t file_count;
    
    /* Directory entries */
    decoy_dir_entry_t dirs[DECOYFS_MAX_DIRS];
    uint32_t dir_count;
    
    /* Statistics */
    uint32_t total_intruder_accesses;
    uint32_t total_files_read;
    uint32_t total_time_wasted_ms;
    uint32_t total_hours_wasted;
    uint32_t frustrated_hackers;
    uint32_t troll_files_served;
    
    /* Status */
    bool     active;
    bool     intruder_present;
    uint32_t activation_time_ms;
    uint32_t uptime_ms;
    
    uint32_t reserved2[16];
} __attribute__((packed)) decoy_fs_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize decoy filesystem */
int decoy_fs_init(decoy_fs_t *fs);

/* Activate decoy filesystem for intruder */
int decoy_fs_activate(decoy_fs_t *fs);

/* Create fake file */
int decoy_fs_create_file(decoy_fs_t *fs, const char *path, decoy_file_type_t type);

/* Create fake directory */
int decoy_fs_create_dir(decoy_fs_t *fs, const char *path, bool infinite_loop);

/* Handle intruder file open request */
int decoy_fs_handle_open(decoy_fs_t *fs, const char *path);

/* Handle intruder file read */
int decoy_fs_handle_read(decoy_fs_t *fs, const char *path, void *buffer, uint32_t size);

/* Handle intruder directory listing */
int decoy_fs_handle_listdir(decoy_fs_t *fs, const char *path);

/* Get time wasted by intruder */
uint32_t decoy_fs_get_time_wasted(const decoy_fs_t *fs);

/* Print decoy filesystem stats */
void decoy_fs_print_stats(const decoy_fs_t *fs);

#endif /* HWTBL_DECOY_FS_H */
