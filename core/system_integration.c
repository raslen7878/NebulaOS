/*
 *  NebulaOS System Integration
 *
 *  يربط جميع المميزات: AI + Security + Pixel Lock + Troll + HyperBoot
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/serial.h"
#include "../include/cpu_ram_bridge.h"
#include "../include/data_bridge.h"

/* AI Core */
extern int ai_core_init(void);
extern int ai_run_inference(void);

/* Hardware Detection */
extern int hw_detect_init(void);
extern int hw_print_info(void);

/* Security Stack */
extern int anti_tamper_init(void);
extern int runtime_integrity_init(void);
extern int self_healing_init(void);
extern int camouflage_init(void);

/* Power Management */
extern int smart_power_init(void);
extern int decoy_fs_init(void);

/* HyperBoot */
extern int hyperboot_init(void);
extern int hyperboot_start(void);

/* Anti-Brick */
extern int anti_brick_init(void);
extern int anti_brick_check(void);

/* Bridges */
extern int cpu_ram_bridge_init(crb_control_block_t *ctrl);
extern int data_bridge_init(db_control_block_t *ctrl);

/* Storage System */
extern int storage_init(void);
extern int ramdisk_init(void);

/* Driver manager */
extern int drivers_init_all(void);

/* Unit Tests */
extern void run_tests(void);

/* Page Fault Handler */
extern void page_fault_init(void);

/* Process Management */
extern void process_init(void);

/* IPC System */
extern void ipc_init(void);

/* Virtual Memory Manager */
extern int vmm_init(void);

static crb_control_block_t g_crb_ctrl;
static db_control_block_t g_db_ctrl;

static int cpu_ram_bridge_init_wrapper(void)
{
    return cpu_ram_bridge_init(&g_crb_ctrl);
}

static int data_bridge_init_wrapper(void)
{
    return data_bridge_init(&g_db_ctrl);
}

/* ============================================================
   نظام الطبقات
   ============================================================ */

typedef struct {
    const char *name;
    int (*init)(void);
    bool enabled;
    int status;
} module_t;

static module_t g_modules[] = {
    /* الطبقة 1: الكشف عن العتاد */
    {"Hardware Detection",  hw_detect_init,       true, 0},

    {"Driver Manager",      drivers_init_all,     true, 0},

    /* الطبقة 2: الإقلاع السريع */
    {"HyperBoot",           hyperboot_init,        false, 0},
    {"Anti-Brick",          anti_brick_init,       false, 0},

    /* الطبقة 3: الذكاء الاصطناعي */
    {"AI Neural Network",   ai_core_init,          false, 0},

    /* الطبقة 4: الجسور */
    {"CPU-RAM Bridge",      cpu_ram_bridge_init_wrapper,   false, 0},
    {"Data Bridge",         data_bridge_init_wrapper,      false, 0},

    /* الطبقة 4.5: التخزين */
    {"Storage System",      storage_init,          true, 0},
    {"RAM Disk",            ramdisk_init,          true, 0},

    /* الطبقة 4.55: إدارة الذاكرة الافتراضية */
    {"Virtual Memory",      vmm_init,              false, 0},

    /* الطبقة 4.56: معالجة أخطاء الصفحات */
    {"Page Fault Handler",  (int (*)(void))page_fault_init, false, 0},

    /* الطبقة 4.6: إدارة العمليات */
    {"Process Management",  (int (*)(void))process_init, false, 0},

    /* الطبقة 4.7: التواصل بين العمليات */
    {"IPC System",          (int (*)(void))ipc_init,     false, 0},

    /* الطبقة 5: الأمان */
    {"Anti-Tamper",         anti_tamper_init,      false, 0},
    {"Runtime Integrity",   runtime_integrity_init,false, 0},
    {"Self-Healing",        self_healing_init,     false, 0},
    {"Camouflage",          camouflage_init,       false, 0},
    {"Decoy FS",            decoy_fs_init,         false, 0},

    /* الطبقة 5.5: إدارة الطاقة الذكية */
    {"Smart Power Manager", smart_power_init,     true, 0},

    /* الطبقة 6: الاختبارات */
    {"Unit Tests",          (int (*)(void))run_tests, false, 0},

    {NULL, NULL, false, 0}
};

/* ============================================================
   طباعة حالة الطبقة
   ============================================================ */
static void print_layer(int row, const char *name, bool ok)
{
    vgacon_set_cursor(row, 10);
    vgacon_print("[");
    if (ok)
        vgacon_print("OK");
    else
        vgacon_print("FAIL");
    vgacon_print("]   ");
    vgacon_print(name);
}

/* ============================================================
   nebula_system_init - تهيئة جميع الطبقات
   ============================================================ */
int nebula_system_init(void)
{
    int i = 0;
    int row = 8;

    vgacon_set_cursor(6, 20);
    vgacon_print("Initializing NebulaOS System Layers...");

    while (g_modules[i].name != NULL) {
        if (g_modules[i].enabled) {
            serial_write("[nebula] init module: ");
            serial_write_line(g_modules[i].name);
            int ret = g_modules[i].init();
            g_modules[i].status = ret;
            serial_write("[nebula] module status: ");
            serial_write_line(ret == 0 ? "ok" : "fail");
            print_layer(row, g_modules[i].name, ret == 0);
            row++;
        }
        i++;
    }

    /* طباعة الملخص */
    vgacon_set_cursor(row + 1, 10);
    vgacon_print("========================================");
    vgacon_set_cursor(row + 2, 10);
    vgacon_print("All system layers initialized!");

    return 0;
}

/* ============================================================
   nebula_system_status - طباعة حالة النظام
   ============================================================ */
void nebula_system_status(void)
{
    int i = 0;
    int row = 10;

    vgacon_set_cursor(row, 10);
    vgacon_print("=== System Status ===");
    row += 2;

    while (g_modules[i].name != NULL) {
        vgacon_set_cursor(row, 10);
        vgacon_print(g_modules[i].name);
        vgacon_print(": ");
        if (g_modules[i].status == 0)
            vgacon_print("OK");
        else
            vgacon_print("FAIL");
        row++;
        i++;
    }
}
