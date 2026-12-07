/*
 *  NebulaOS Logging System
 *
 *  نظام تسجيل الأحداث والأخطاء
 */

#include "logging.h"
#include "string.h"
#include "system.h"
#include "storage.h"
#include "vgacon.h"
#include <stdio.h>
#include <stdarg.h>

/* File flags */
#define O_RDONLY    0x0000
#define O_WRONLY    0x0001
#define O_RDWR      0x0002
#define O_CREAT     0x0040
#define O_EXCL      0x0080
#define O_NOCTTY    0x0100
#define O_TRUNC     0x0200
#define O_APPEND    0x0400
#define O_NONBLOCK  0x0800

/* ============================================================

   Log Levels
   ============================================================ */
#define LOG_EMERG       0   /* System is unusable */
#define LOG_ALERT       1   /* Action must be taken immediately */
#define LOG_CRIT        2   /* Critical conditions */
#define LOG_ERR         3   /* Error conditions */
#define LOG_WARNING     4   /* Warning conditions */
#define LOG_NOTICE      5   /* Normal but significant condition */
#define LOG_INFO        6   /* Informational */
#define LOG_DEBUG       7   /* Debug-level messages */

/* ============================================================
   Log Facilities
   ============================================================ */
#define LOG_KERN        0   /* Kernel messages */
#define LOG_USER        1   /* User-level messages */
#define LOG_MAIL        2   /* Mail system */
#define LOG_DAEMON      3   /* System daemons */
#define LOG_AUTH        4   /* Security/authorization messages */
#define LOG_SYSLOG      5   /* Messages generated internally by syslogd */
#define LOG_LPR         6   /* Line printer subsystem */
#define LOG_NEWS        7   /* Network news subsystem */
#define LOG_UUCP        8   /* UUCP subsystem */
#define LOG_CRON        9   /* Clock daemon */
#define LOG_AUTHPRIV    10  /* Security/authorization messages (private) */
#define LOG_FTP         11  /* FTP daemon */

/* ============================================================
   Global Log State
   ============================================================ */
#define LOG_BUFFER_SIZE 1024
static log_entry_t g_log_buffer[LOG_BUFFER_SIZE];
static int g_log_head = 0;
static int g_log_tail = 0;
static int g_log_count = 0;
static int g_log_level = LOG_INFO;
static int g_log_to_console = 1;
static int g_log_to_file = 0;

/* Forward declarations */
void logging_output_to_console(log_entry_t *entry);
void logging_output_to_file(log_entry_t *entry);

/* ============================================================
   logging_init - تهيئة نظام التسجيل
   ============================================================ */
int logging_init(void)
{
    memset(g_log_buffer, 0, sizeof(g_log_buffer));
    g_log_head = 0;
    g_log_tail = 0;
    g_log_count = 0;
    g_log_level = LOG_INFO;
    g_log_to_console = 0;
    g_log_to_file = 0;

    /* Log initialization message */
    logging_log(LOG_INFO, LOG_KERN, "Logging system initialized");

    return 0;
}

/* ============================================================
   logging_log - تسجيل رسالة
   ============================================================ */
void logging_log(int level, int facility, const char *message)
{
    log_entry_t entry;

    if (level > g_log_level) {
        return; /* Message filtered out */
    }

    /* Create log entry */
    memset(&entry, 0, sizeof(entry));
    entry.timestamp = timer_get_ticks();
    entry.level = level;
    entry.facility = facility;
    strncpy(entry.message, message, sizeof(entry.message) - 1);
    strncpy(entry.source, "kernel", sizeof(entry.source) - 1);
    entry.message[sizeof(entry.message) - 1] = '\0';
    entry.source[sizeof(entry.source) - 1] = '\0';

    /* Add to buffer */
    g_log_buffer[g_log_head] = entry;
    g_log_head = (g_log_head + 1) % LOG_BUFFER_SIZE;

    if (g_log_count < LOG_BUFFER_SIZE) {
        g_log_count++;
    } else {
        g_log_tail = (g_log_tail + 1) % LOG_BUFFER_SIZE;
    }

    if (serial_is_ready()) {
        serial_write("[log] ");
        serial_write(entry.message);
        serial_write("\n");
    }

    (void)g_log_to_console;
    (void)g_log_to_file;
}

/* ============================================================
   logging_vlog - تسجيل رسالة مع arguments
   ============================================================ */
int vsnprintf(char *str, size_t size, const char *format, va_list args);

void logging_vlog(int level, int facility, const char *format, ...)
{
    char message[256];
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    logging_log(level, facility, message);
}

/* ============================================================
   logging_output_to_console - إخراج للكونسول
   ============================================================ */
void logging_output_to_console(log_entry_t *entry)
{
    const char *level_str;
    const char *facility_str;

    /* Get level string */
    switch (entry->level) {
        case LOG_EMERG: level_str = "EMERG"; break;
        case LOG_ALERT: level_str = "ALERT"; break;
        case LOG_CRIT: level_str = "CRIT"; break;
        case LOG_ERR: level_str = "ERR"; break;
        case LOG_WARNING: level_str = "WARN"; break;
        case LOG_NOTICE: level_str = "NOTICE"; break;
        case LOG_INFO: level_str = "INFO"; break;
        case LOG_DEBUG: level_str = "DEBUG"; break;
        default: level_str = "UNKNOWN"; break;
    }

    /* Get facility string */
    switch (entry->facility) {
        case LOG_KERN: facility_str = "kern"; break;
        case LOG_USER: facility_str = "user"; break;
        case LOG_MAIL: facility_str = "mail"; break;
        case LOG_DAEMON: facility_str = "daemon"; break;
        case LOG_AUTH: facility_str = "auth"; break;
        case LOG_SYSLOG: facility_str = "syslog"; break;
        case LOG_LPR: facility_str = "lpr"; break;
        case LOG_NEWS: facility_str = "news"; break;
        case LOG_UUCP: facility_str = "uucp"; break;
        case LOG_CRON: facility_str = "cron"; break;
        case LOG_AUTHPRIV: facility_str = "authpriv"; break;
        case LOG_FTP: facility_str = "ftp"; break;
        default: facility_str = "unknown"; break;
    }

    vgacon_print("[");
    vgacon_print_int((int)entry->timestamp);
    vgacon_print("] ");
    vgacon_print(level_str);
    vgacon_print(" ");
    vgacon_print(facility_str);
    vgacon_print(": ");
    vgacon_print(entry->message);
    vgacon_print("\n");
}

/* ============================================================
   logging_output_to_file - إخراج للملف
   ============================================================ */
void logging_output_to_file(log_entry_t *entry)
{
    static int log_fd = -1;
    char buffer[512];
    const char *level_str;
    const char *facility_str;

    /* Get level string */
    switch (entry->level) {
        case LOG_EMERG: level_str = "EMERG"; break;
        case LOG_ALERT: level_str = "ALERT"; break;
        case LOG_CRIT: level_str = "CRIT"; break;
        case LOG_ERR: level_str = "ERR"; break;
        case LOG_WARNING: level_str = "WARN"; break;
        case LOG_NOTICE: level_str = "NOTICE"; break;
        case LOG_INFO: level_str = "INFO"; break;
        case LOG_DEBUG: level_str = "DEBUG"; break;
        default: level_str = "UNKNOWN"; break;
    }

    /* Get facility string */
    switch (entry->facility) {
        case LOG_KERN: facility_str = "kern"; break;
        case LOG_USER: facility_str = "user"; break;
        case LOG_MAIL: facility_str = "mail"; break;
        case LOG_DAEMON: facility_str = "daemon"; break;
        case LOG_AUTH: facility_str = "auth"; break;
        case LOG_SYSLOG: facility_str = "syslog"; break;
        case LOG_LPR: facility_str = "lpr"; break;
        case LOG_NEWS: facility_str = "news"; break;
        case LOG_UUCP: facility_str = "uucp"; break;
        case LOG_CRON: facility_str = "cron"; break;
        case LOG_AUTHPRIV: facility_str = "authpriv"; break;
        case LOG_FTP: facility_str = "ftp"; break;
        default: facility_str = "unknown"; break;
    }

    /* Open log file if not already open */
    if (log_fd < 0) {
        log_fd = storage_open_file("/var/log/nebula.log", FS_MODE_WRITE | FS_MODE_CREATE | FS_MODE_APPEND);
        if (log_fd < 0) {
            return; /* Can't open log file */
        }
    }

    /* Format log entry - using sprintf instead of snprintf */
    sprintf(buffer, "[%u] %s %s: %s\n",
            entry->timestamp,
            level_str,
            facility_str,
            entry->message);

    /* Write to file */
    storage_write_file(log_fd, buffer, strlen(buffer));
}

/* ============================================================
   logging_level_to_string - تحويل level لنص
   ============================================================ */
const char* logging_level_to_string(int level)
{
    switch (level) {
        case LOG_EMERG: return "EMERG";
        case LOG_ALERT: return "ALERT";
        case LOG_CRIT: return "CRIT";
        case LOG_ERR: return "ERR";
        case LOG_WARNING: return "WARN";
        case LOG_NOTICE: return "NOTICE";
        case LOG_INFO: return "INFO";
        case LOG_DEBUG: return "DEBUG";
        default: return "UNKNOWN";
    }
}

/* ============================================================
   logging_facility_to_string - تحويل facility لنص
   ============================================================ */
const char* logging_facility_to_string(int facility)
{
    switch (facility) {
        case LOG_KERN: return "kern";
        case LOG_USER: return "user";
        case LOG_MAIL: return "mail";
        case LOG_DAEMON: return "daemon";
        case LOG_AUTH: return "auth";
        case LOG_SYSLOG: return "syslog";
        case LOG_LPR: return "lpr";
        case LOG_NEWS: return "news";
        case LOG_UUCP: return "uucp";
        case LOG_CRON: return "cron";
        case LOG_AUTHPRIV: return "authpriv";
        case LOG_FTP: return "ftp";
        default: return "unknown";
    }
}

/* ============================================================
   logging_set_level - تعيين مستوى التسجيل
   ============================================================ */
void logging_set_level(int level)
{
    if (level >= LOG_EMERG && level <= LOG_DEBUG) {
        g_log_level = level;
        logging_log(LOG_INFO, LOG_KERN, "Log level changed");
    }
}

/* ============================================================
   logging_set_console_output - تفعيل/تعطيل إخراج الكونسول
   ============================================================ */
void logging_set_console_output(int enable)
{
    g_log_to_console = enable ? 1 : 0;
}

/* ============================================================
   logging_set_file_output - تفعيل/تعطيل إخراج الملف
   ============================================================ */
void logging_set_file_output(int enable)
{
    g_log_to_file = enable ? 1 : 0;
    if (enable) {
        logging_log(LOG_INFO, LOG_KERN, "File logging enabled");
    } else {
        logging_log(LOG_INFO, LOG_KERN, "File logging disabled");
    }
}

/* ============================================================
   logging_get_entries - الحصول على إدخالات السجل
   ============================================================ */
int logging_get_entries(log_entry_t *buffer, int max_entries)
{
    int count = 0;
    int index = g_log_tail;

    while (count < max_entries && count < g_log_count) {
        buffer[count] = g_log_buffer[index];
        index = (index + 1) % LOG_BUFFER_SIZE;
        count++;
    }

    return count;
}

/* ============================================================
   logging_clear - مسح السجل
   ============================================================ */
void logging_clear(void)
{
    memset(g_log_buffer, 0, sizeof(g_log_buffer));
    g_log_head = 0;
    g_log_tail = 0;
    g_log_count = 0;

    logging_log(LOG_INFO, LOG_KERN, "Log cleared");
}

/* ============================================================
   logging_get_stats - إحصائيات السجل
   ============================================================ */
void logging_get_stats(int *total_entries, int *buffer_size, int *current_level)
{
    if (total_entries) *total_entries = g_log_count;
    if (buffer_size) *buffer_size = LOG_BUFFER_SIZE;
    if (current_level) *current_level = g_log_level;
}
