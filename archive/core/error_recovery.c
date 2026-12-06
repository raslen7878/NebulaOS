/*
 *  NebulaOS Error Handling and Recovery System
 *
 *  نظام معالجة الأخطاء واستعادة النظام
 */

#include "error_recovery.h"
#include "process.h"
#include "vmm.h"
#include "system.h"
#include "string.h"

/* ============================================================
   Error Types
   ============================================================ */
#define ERROR_NONE              0
#define ERROR_MEMORY_FAULT      1
#define ERROR_DISK_FAULT        2
#define ERROR_NETWORK_FAULT     3
#define ERROR_PROCESS_FAULT     4
#define ERROR_SECURITY_FAULT    5
#define ERROR_HARDWARE_FAULT    6
#define ERROR_SYSTEM_FAULT      7

/* Recovery Actions */
#define RECOVERY_NONE           0
#define RECOVERY_RETRY          1
#define RECOVERY_RESTART        2
#define RECOVERY_FAILOVER       3
#define RECOVERY_PANIC          4

/* ============================================================
   Error Context Structure
   ============================================================ */
typedef struct {
    int error_type;
    int error_code;
    void *fault_addr;
    int fault_process;
    uint32_t timestamp;
    char description[256];
} error_context_t;

/* ============================================================
   Global Error State
   ============================================================ */
static error_context_t g_last_error;
static int g_error_count = 0;
static int g_recovery_attempts = 0;

/* ============================================================
   error_recovery_init - تهيئة نظام معالجة الأخطاء
   ============================================================ */
int error_recovery_init(void)
{
    memset(&g_last_error, 0, sizeof(error_context_t));
    g_error_count = 0;
    g_recovery_attempts = 0;

    vgacon_print("Error Recovery System initialized\n");
    return 0;
}

/* ============================================================
   error_report - الإبلاغ عن خطأ
   ============================================================ */
void error_report(int error_type, int error_code, void *fault_addr, const char *description)
{
    g_last_error.error_type = error_type;
    g_last_error.error_code = error_code;
    g_last_error.fault_addr = fault_addr;
    g_last_error.fault_process = g_current_process;
    g_last_error.timestamp = timer_get_ticks();
    strncpy(g_last_error.description, description, sizeof(g_last_error.description) - 1);

    g_error_count++;

    /* طباعة معلومات الخطأ */
    vgacon_print("ERROR [");
    vgacon_print_int(error_type);
    vgacon_print("]: ");
    vgacon_print(description);
    vgacon_print(" at 0x");
    vgacon_print_hex((uint32_t)fault_addr);
    vgacon_print("\n");
}

/* ============================================================
   error_recover - محاولة استرداد من الخطأ
   ============================================================ */
int error_recover(int error_type)
{
    g_recovery_attempts++;

    switch (error_type) {
        case ERROR_MEMORY_FAULT:
            return error_recover_memory();
        case ERROR_DISK_FAULT:
            return error_recover_disk();
        case ERROR_PROCESS_FAULT:
            return error_recover_process();
        case ERROR_SECURITY_FAULT:
            return error_recover_security();
        default:
            return RECOVERY_PANIC;
    }
}

/* ============================================================
   error_recover_memory - استرداد من خطأ ذاكرة
   ============================================================ */
int error_recover_memory(void)
{
    /* محاولة إصلاح الذاكرة */
    if (vmm_check_and_repair()) {
        return RECOVERY_RETRY;
    }

    /* إذا فشل، إعادة تشغيل النظام */
    return RECOVERY_RESTART;
}

/* ============================================================
   error_recover_disk - استرداد من خطأ قرص
   ============================================================ */
int error_recover_disk(void)
{
    /* محاولة إصلاح نظام الملفات */
    if (fs_check_and_repair()) {
        return RECOVERY_RETRY;
    }

    /* التبديل لقرص احتياطي إذا أمكن */
    return RECOVERY_FAILOVER;
}

/* ============================================================
   error_recover_process - استرداد من خطأ عملية
   ============================================================ */
int error_recover_process(void)
{
    /* إنهاء العملية المعطلة */
    if (g_current_process >= 0) {
        process_terminate(g_current_process);
        return RECOVERY_RETRY;
    }

    return RECOVERY_PANIC;
}

/* ============================================================
   error_recover_security - استرداد من خطأ أمان
   ============================================================ */
int error_recover_security(void)
{
    /* تشديد الإجراءات الأمنية */
    security_lockdown();

    /* تسجيل الحادثة */
    security_log_incident(&g_last_error);

    return RECOVERY_NONE; /* لا إعادة محاولة للأخطاء الأمنية */
}

/* ============================================================
   error_panic - kernel panic مع معلومات مفصلة
   ============================================================ */
void error_panic(const char *message)
{
    /* طباعة معلومات الذعر */
    vgacon_clear();
    vgacon_set_cursor(0, 0);
    vgacon_print("KERNEL PANIC!\n");
    vgacon_print("Message: ");
    vgacon_print(message);
    vgacon_print("\n\n");

    /* طباعة معلومات آخر خطأ */
    if (g_last_error.error_type != ERROR_NONE) {
        vgacon_print("Last Error:\n");
        vgacon_print("  Type: ");
        vgacon_print_int(g_last_error.error_type);
        vgacon_print("\n");
        vgacon_print("  Code: ");
        vgacon_print_int(g_last_error.error_code);
        vgacon_print("\n");
        vgacon_print("  Address: 0x");
        vgacon_print_hex((uint32_t)g_last_error.fault_addr);
        vgacon_print("\n");
        vgacon_print("  Process: ");
        vgacon_print_int(g_last_error.fault_process);
        vgacon_print("\n");
        vgacon_print("  Description: ");
        vgacon_print(g_last_error.description);
        vgacon_print("\n\n");
    }

    /* طباعة إحصائيات */
    vgacon_print("System Statistics:\n");
    vgacon_print("  Total Errors: ");
    vgacon_print_int(g_error_count);
    vgacon_print("\n");
    vgacon_print("  Recovery Attempts: ");
    vgacon_print_int(g_recovery_attempts);
    vgacon_print("\n");
    vgacon_print("  Uptime: ");
    vgacon_print_int(timer_get_seconds());
    vgacon_print(" seconds\n\n");

    /* إيقاف النظام */
    vgacon_print("System halted. Please restart.\n");

    /* تعطيل المقاطعات وإيقاف */
    __asm__ volatile("cli; hlt");
}

/* ============================================================
   error_watchdog - مراقبة النظام للكشف عن مشاكل
   ============================================================ */
void error_watchdog(void)
{
    static uint32_t last_check = 0;
    uint32_t current_time = timer_get_ticks();

    /* فحص دوري كل ثانية */
    if (current_time - last_check < TIMER_FREQUENCY) {
        return;
    }

    last_check = current_time;

    /* فحص صحة الذاكرة */
    if (!vmm_integrity_check()) {
        error_report(ERROR_MEMORY_FAULT, 0, NULL, "Memory integrity check failed");
        error_recover(ERROR_MEMORY_FAULT);
    }

    /* فحص صحة العمليات */
    if (!process_integrity_check()) {
        error_report(ERROR_PROCESS_FAULT, 0, NULL, "Process integrity check failed");
        error_recover(ERROR_PROCESS_FAULT);
    }

    /* فحص صحة نظام الملفات */
    if (!fs_integrity_check()) {
        error_report(ERROR_DISK_FAULT, 0, NULL, "Filesystem integrity check failed");
        error_recover(ERROR_DISK_FAULT);
    }
}

/* ============================================================
   error_log - تسجيل الخطأ في السجل
   ============================================================ */
void error_log(error_context_t *error)
{
    /* تسجيل في memory buffer أو ملف */
    /* يمكن توسيعه لاحقاً لدعم logging للملفات */
    static error_context_t error_log[100];
    static int log_index = 0;

    if (log_index < 100) {
        memcpy(&error_log[log_index], error, sizeof(error_context_t));
        log_index++;
    }
}

/* ============================================================
   error_get_statistics - الحصول على إحصائيات الأخطاء
   ============================================================ */
void error_get_statistics(int *total_errors, int *recovery_attempts, int *uptime_seconds)
{
    if (total_errors) *total_errors = g_error_count;
    if (recovery_attempts) *recovery_attempts = g_recovery_attempts;
    if (uptime_seconds) *uptime_seconds = timer_get_seconds();
}

/* ============================================================
   Placeholder functions (to be implemented)
   ============================================================ */
static int vmm_check_and_repair(void) { return 1; }
static int fs_check_and_repair(void) { return 1; }
static int process_integrity_check(void) { return 1; }
static int vmm_integrity_check(void) { return 1; }
static int fs_integrity_check(void) { return 1; }
static void security_lockdown(void) {}
static void security_log_incident(error_context_t *error) {}