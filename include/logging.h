/*
 *  NebulaOS Logging System Header
 *
 *  تعريفات نظام تسجيل الأحداث والأخطاء
 */

#ifndef LOGGING_H
#define LOGGING_H

#include "types.h"
#include <stdarg.h>

/* Log entry structure */
typedef struct {
    uint32_t timestamp;
    int level;
    int facility;
    char message[256];
    char source[32];
} log_entry_t;

/* Log levels */
#define LOG_EMERG       0   /* System is unusable */
#define LOG_ALERT       1   /* Action must be taken immediately */
#define LOG_CRIT        2   /* Critical conditions */
#define LOG_ERR         3   /* Error conditions */
#define LOG_WARNING     4   /* Warning conditions */
#define LOG_NOTICE      5   /* Normal but significant condition */
#define LOG_INFO        6   /* Informational */
#define LOG_DEBUG       7   /* Debug-level messages */

/* Log facilities */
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

/* Logging functions */
int logging_init(void);
void logging_log(int level, int facility, const char *message);
void logging_vlog(int level, int facility, const char *format, ...);
void logging_set_level(int level);
void logging_set_console_output(int enable);
void logging_set_file_output(int enable);
int logging_get_entries(log_entry_t *buffer, int max_entries);
void logging_clear(void);
void logging_get_stats(int *total_entries, int *buffer_size, int *current_level);

#endif /* LOGGING_H */