/*
 * decoy_fs.c - Decoy Filesystem System Implementation
 * 
 * Creates fake files and directories to waste attacker's time
 */

#include "decoy_fs.h"
#include "../../include/string.h"

/* ===========================
 * Internal State
 * =========================== */
static bool g_decoyfs_initialized = false;

/* ===========================
 * Fake File Contents
 * =========================== */

static const char *FAKE_PASSWORDS[] = {
    "admin:password123",
    "root:toor",
    "user:123456",
    "administrator:admin",
    "guest:guest",
    "test:test123",
    "backup:backup2024",
    "ftp:ftp123",
    "mysql:mysql",
    "postgres:postgres"
};

static const char *FAKE_SECRETS[] = {
    "TOP SECRET PROJECT CODE: 0xDEADBEEF",
    "LAUNCH CODES: 1234-5678-9012-3456",
    "CRYPTO WALLET: 0x1234...DEAD (Empty 😂)",
    "Nuclear Launch Authorization: DENIED",
    "Area 51 Blueprints: [REDACTED]",
    "Illuminati Meeting Schedule: Fridays",
    "Reptilian Shapeshifting Guide: Page 404",
    "Flat Earth Evidence: [File Corrupt]",
    "Bigfoot DNA Sequence: ATCG...LOL",
    "Time Machine Instructions: Buy a DeLorean"
};

static const char *FAKE_LOGS[] = {
    "[2024-01-01 00:00:00] System started",
    "[2024-01-01 00:00:01] Loading fake data...",
    "[2024-01-01 00:00:02] Wasting hacker's time...",
    "[2024-01-01 00:00:03] Troll screen ready",
    "[2024-01-01 00:00:04] AI laughing at intruder",
    "[2024-01-01 00:00:05] 11 security layers active",
    "[2024-01-01 00:00:06] Camouflage: OPERATIONAL",
    "[2024-01-01 00:00:07] Hacker skill level: -5/10",
    "[2024-01-01 00:00:08] Estimated time to hack us: ∞",
    "[2024-01-01 00:00:09] Good luck, you'll need it! 😂"
};

/* ===========================
 * Helper: Random String
 * =========================== */

static void random_hex_string(char *buffer, uint32_t length)
{
    const char hex_chars[] = "0123456789ABCDEF";
    uint32_t seed = length * 0x12345678;
    
    for (uint32_t i = 0; i < length - 1; i++) {
        seed = (seed * 1103515245 + 12345) & 0x7fffffff;
        buffer[i] = hex_chars[seed % 16];
    }
    buffer[length - 1] = '\0';
}

/* ===========================
 * Initialize
 * =========================== */

int decoy_fs_init(decoy_fs_t *fs)
{
    if (!fs) return -1;
    
    memset(fs, 0, sizeof(decoy_fs_t));
    
    fs->magic = DECOYFS_MAGIC;
    fs->version = 0x0001;
    fs->file_count = 0;
    fs->dir_count = 0;
    fs->active = false;
    fs->intruder_present = false;
    
    /* Create default decoy directories */
    decoy_fs_create_dir(fs, "/home/admin", false);
    decoy_fs_create_dir(fs, "/etc/secrets", false);
    decoy_fs_create_dir(fs, "/var/log", false);
    decoy_fs_create_dir(fs, "/root/.ssh", false);
    decoy_fs_create_dir(fs, "/tmp/hacking_tools", true);  /* Infinite loop! */
    
    /* Create default decoy files */
    decoy_fs_create_file(fs, "/home/admin/passwords.txt", DECOY_TYPE_FAKE_PASSWORDS);
    decoy_fs_create_file(fs, "/etc/secrets/classified.pdf", DECOY_TYPE_FAKE_SECRETS);
    decoy_fs_create_file(fs, "/root/.ssh/id_rsa", DECOY_TYPE_FAKE_KEYS);
    decoy_fs_create_file(fs, "/var/log/auth.log", DECOY_TYPE_FAKE_LOGS);
    decoy_fs_create_file(fs, "/home/admin/crypto_keys.dat", DECOY_TYPE_FAKE_KEYS);
    decoy_fs_create_file(fs, "/home/admin/secret_plans.docx", DECOY_TYPE_FAKE_SECRETS);
    decoy_fs_create_file(fs, "/var/log/syslog", DECOY_TYPE_FAKE_LOGS);
    decoy_fs_create_file(fs, "/home/admin/.bash_history", DECOY_TYPE_FAKE_LOGS);
    
    /* Troll files */
    decoy_fs_create_file(fs, "/home/admin/HACKED_BY_YOU.txt", DECOY_TYPE_FAKE_TROLL);
    decoy_fs_create_file(fs, "/home/admin/README_HACKER.txt", DECOY_TYPE_FAKE_TROLL);
    
    g_decoyfs_initialized = true;
    
    return 0;
}

/* ===========================
 * Activate
 * =========================== */

int decoy_fs_activate(decoy_fs_t *fs)
{
    if (!fs) return -1;
    
    fs->active = true;
    fs->intruder_present = true;
    fs->activation_time_ms = 0;  /* Would use real timestamp */
    
    return 0;
}

/* ===========================
 * Create Fake File
 * =========================== */

int decoy_fs_create_file(decoy_fs_t *fs, const char *path, decoy_file_type_t type)
{
    if (!fs || !path || fs->file_count >= DECOYFS_MAX_FILES) return -1;
    
    uint32_t idx = fs->file_count;
    
    strncpy(fs->files[idx].path, path, DECOYFS_MAX_PATH_LEN - 1);
    fs->files[idx].path[DECOYFS_MAX_PATH_LEN - 1] = '\0';
    fs->files[idx].type = type;
    fs->files[idx].size_bytes = 1024 + (idx * 256);  /* Varying sizes */
    fs->files[idx].fake_hash = idx * 0xDEADBEEF;
    fs->files[idx].fake_mtime = 1704067200 + (idx * 86400);  /* Fake timestamps */
    fs->files[idx].open_count = 0;
    fs->files[idx].read_count = 0;
    fs->files[idx].time_wasted_ms = 0;
    fs->files[idx].is_troll_file = (type == DECOY_TYPE_FAKE_TROLL);
    
    fs->file_count++;
    
    return 0;
}

/* ===========================
 * Create Fake Directory
 * =========================== */

int decoy_fs_create_dir(decoy_fs_t *fs, const char *path, bool infinite_loop)
{
    if (!fs || !path || fs->dir_count >= DECOYFS_MAX_DIRS) return -1;
    
    uint32_t idx = fs->dir_count;
    
    strncpy(fs->dirs[idx].path, path, DECOYFS_MAX_PATH_LEN - 1);
    fs->dirs[idx].path[DECOYFS_MAX_PATH_LEN - 1] = '\0';
    fs->dirs[idx].file_count = 5 + (idx * 2);  /* Fake file count */
    fs->dirs[idx].subdir_count = 1 + idx;
    fs->dirs[idx].access_count = 0;
    fs->dirs[idx].is_infinite_loop = infinite_loop;
    fs->dirs[idx].is_access_denied_loop = false;
    
    fs->dir_count++;
    
    return 0;
}

/* ===========================
 * Handle File Open
 * =========================== */

int decoy_fs_handle_open(decoy_fs_t *fs, const char *path)
{
    if (!fs || !path || !fs->active) return -1;
    
    /* Find the file */
    for (uint32_t i = 0; i < fs->file_count; i++) {
        if (strncmp(fs->files[i].path, path, DECOYFS_MAX_PATH_LEN) == 0) {
            fs->files[i].open_count++;
            fs->total_intruder_accesses++;
            return 0;
        }
    }
    
    return -1;  /* File not found */
}

/* ===========================
 * Handle File Read
 * =========================== */

int decoy_fs_handle_read(decoy_fs_t *fs, const char *path, void *buffer, uint32_t size)
{
    if (!fs || !path || !buffer || !fs->active) return -1;
    
    /* Find the file */
    for (uint32_t i = 0; i < fs->file_count; i++) {
        if (strncmp(fs->files[i].path, path, DECOYFS_MAX_PATH_LEN) == 0) {
            fs->files[i].read_count++;
            fs->total_files_read++;
            
            /* Fill with fake content based on type */
            memset(buffer, 0, size);
            
            switch (fs->files[i].type) {
                case DECOY_TYPE_FAKE_PASSWORDS:
                    strncpy((char *)buffer, FAKE_PASSWORDS[i % 10], size - 1);
                    break;
                case DECOY_TYPE_FAKE_SECRETS:
                    strncpy((char *)buffer, FAKE_SECRETS[i % 10], size - 1);
                    break;
                case DECOY_TYPE_FAKE_KEYS:
                    random_hex_string((char *)buffer, size < 64 ? size : 64);
                    break;
                case DECOY_TYPE_FAKE_LOGS:
                    strncpy((char *)buffer, FAKE_LOGS[i % 10], size - 1);
                    break;
                case DECOY_TYPE_FAKE_TROLL:
                    snprintf((char *)buffer, size,
                             "😂😂😂  YOU'RE READING TROLL FILES!  😂😂😂\n"
                             "hwtbl AI is laughing at you! 💀\n"
                             "Your hacking skill: -5/10 👎\n"
                             "Time wasted here: %u ms\n",
                             fs->total_time_wasted_ms);
                    fs->troll_files_served++;
                    break;
                default:
                    random_hex_string((char *)buffer, size < 64 ? size : 64);
                    break;
            }
            
            /* Track time wasted */
            fs->files[i].time_wasted_ms += 5000;  /* 5 seconds per read */
            fs->total_time_wasted_ms += 5000;
            fs->total_hours_wasted = fs->total_time_wasted_ms / 3600000;
            
            return 0;
        }
    }
    
    return -1;
}

/* ===========================
 * Handle Directory Listing
 * =========================== */

int decoy_fs_handle_listdir(decoy_fs_t *fs, const char *path)
{
    if (!fs || !path || !fs->active) return -1;
    
    /* Find the directory */
    for (uint32_t i = 0; i < fs->dir_count; i++) {
        if (strncmp(fs->dirs[i].path, path, DECOYFS_MAX_PATH_LEN) == 0) {
            fs->dirs[i].access_count++;
            fs->total_intruder_accesses++;
            
            /* Check for infinite loop */
            if (fs->dirs[i].is_infinite_loop) {
                /* Keep returning same files forever */
                return -2;  /* Special code for infinite loop */
            }
            
            return 0;
        }
    }
    
    return -1;
}

/* ===========================
 * Statistics
 * =========================== */

uint32_t decoy_fs_get_time_wasted(const decoy_fs_t *fs)
{
    if (!fs) return 0;
    return fs->total_time_wasted_ms;
}

void decoy_fs_print_stats(const decoy_fs_t *fs)
{
    if (!fs) return;
    
    /* Pseudo-code for serial output:
     * 
     * printk(BIOS_INFO, "\n=== Decoy Filesystem Stats ===\n");
     * printk(BIOS_INFO, "Active: %s\n", fs->active ? "YES" : "NO");
     * printk(BIOS_INFO, "Intruder Present: %s\n", fs->intruder_present ? "YES" : "NO");
     * printk(BIOS_INFO, "Files: %u\n", fs->file_count);
     * printk(BIOS_INFO, "Directories: %u\n", fs->dir_count);
     * printk(BIOS_INFO, "Intruder Accesses: %u\n", fs->total_intruder_accesses);
     * printk(BIOS_INFO, "Files Read by Intruder: %u\n", fs->total_files_read);
     * printk(BIOS_INFO, "Time Wasted: %u ms (%u hours)\n",
     *        fs->total_time_wasted_ms, fs->total_hours_wasted);
     * printk(BIOS_INFO, "Troll Files Served: %u\n", fs->troll_files_served);
     * printk(BIOS_INFO, "Frustrated Hackers: %u\n", fs->frustrated_hackers);
     */
}
