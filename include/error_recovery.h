/*
 *  NebulaOS Error Recovery Header
 *
 *  تعريفات نظام معالجة الأخطاء واستعادة النظام
 */

#ifndef ERROR_RECOVERY_H
#define ERROR_RECOVERY_H

#include "types.h"

/* Error types */
#define ERROR_NONE              0
#define ERROR_MEMORY_FAULT      1
#define ERROR_DISK_FAULT        2
#define ERROR_NETWORK_FAULT     3
#define ERROR_PROCESS_FAULT     4
#define ERROR_SECURITY_FAULT    5
#define ERROR_HARDWARE_FAULT    6
#define ERROR_SYSTEM_FAULT      7

/* Recovery actions */
#define RECOVERY_NONE           0
#define RECOVERY_RETRY          1
#define RECOVERY_RESTART        2
#define RECOVERY_FAILOVER       3
#define RECOVERY_PANIC          4

/* Error context structure */
typedef struct {
    int error_type;
    int error_code;
    void *fault_addr;
    int fault_process;
    uint32_t timestamp;
    char description[256];
} error_context_t;

/* Error recovery functions */
int error_recovery_init(void);
void error_report(int error_type, int error_code, void *fault_addr, const char *description);
int error_recover(int error_type);
void error_panic(const char *message);
void error_watchdog(void);
void error_log(error_context_t *error);
void error_get_statistics(int *total_errors, int *recovery_attempts, int *uptime_seconds);

#endif /* ERROR_RECOVERY_H */