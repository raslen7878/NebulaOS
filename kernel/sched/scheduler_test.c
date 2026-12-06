/*
 * NebulaOS Scheduler Test
 *
 * بسيط: عملية اختبار تطبع رسالة كل tick لإثبات أن الـ scheduler يعمل
 */

#include "../../include/sched/scheduler.h"
#include "../../include/vgacon.h"
#include "../../include/serial.h"

/* ============================================================
   Test Task Data
   ============================================================ */
static uint32_t g_test_task_pid = 0;
static uint32_t g_test_task_ticks = 0;
static int g_test_task_running = 0;

/* ============================================================
   Simple Test Task Entry Point
   ============================================================ */
void scheduler_test_task_entry(void)
{
    g_test_task_running = 1;
    
    /* Loop and count ticks */
    while (g_test_task_running) {
        g_test_task_ticks++;
        
        /* Print status every 10 ticks */
        if ((g_test_task_ticks % 10) == 0) {
            serial_write("  [test-task] tick: ");
            serial_write_dec(g_test_task_ticks);
            serial_write_line("");
        }
        
        /* Voluntary yield to scheduler */
        task_yield();
    }
}

/* ============================================================
   Scheduler Test API
   ============================================================ */
int scheduler_test_start(void)
{
    if (g_test_task_running) {
        return -1;  /* Already running */
    }
    
    g_test_task_ticks = 0;
    g_test_task_pid = task_create(scheduler_test_task_entry, 4096, 1);
    
    if (g_test_task_pid < 0) {
        return -1;
    }
    
    task_yield();
    return g_test_task_pid;
}

int scheduler_test_stop(void)
{
    if (!g_test_task_running) {
        return -1;
    }
    
    g_test_task_running = 0;
    return 0;
}

uint32_t scheduler_test_get_ticks(void)
{
    return g_test_task_ticks;
}

int scheduler_test_is_running(void)
{
    return g_test_task_running;
}
