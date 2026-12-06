/*
 * NebulaOS cooperative task scheduler
 */

#include "../../include/sched/scheduler.h"
#include "../../include/string.h"
#include "../../include/cpu.h"
#include "../../include/process.h"
#include "../../include/pit.h"

extern void timer_register_callback(void (*callback)(uint32_t));
extern void *kmalloc(uint32_t size);
extern void kfree(void *ptr);

static task_t g_tasks[MAX_TASKS];
static int g_task_count;
static int g_current_task = -1;
static int g_next_pid = 1;
static int g_scheduler_initialized;

static int scheduler_find_task(int pid)
{
    int index;

    for (index = 0; index < MAX_TASKS; index++) {
        if (g_tasks[index].state != TASK_UNUSED && g_tasks[index].pid == pid) {
            return index;
        }
    }

    return -1;
}

static int scheduler_find_next_ready(void)
{
    int offset;
    int start = g_current_task < 0 ? 0 : g_current_task;

    for (offset = 1; offset <= MAX_TASKS; offset++) {
        int index = (start + offset) % MAX_TASKS;

        if (g_tasks[index].state == TASK_READY) {
            return index;
        }
    }

    return -1;
}

void scheduler_init(void)
{
    if (g_scheduler_initialized) {
        return;
    }

    memset(g_tasks, 0, sizeof(g_tasks));
    g_task_count = 0;
    g_current_task = -1;
    g_next_pid = 1;
    g_scheduler_initialized = 1;

    cpu_set_scheduler_hook(scheduler_tick);
    pit_register_callback(cpu_scheduler_tick);
}

int task_create(void (*entry)(void), uint32_t stack_size, int priority)
{
    int index;

    if (!g_scheduler_initialized || !entry || stack_size == 0 || g_task_count >= MAX_TASKS) {
        return -1;
    }

    for (index = 0; index < MAX_TASKS; index++) {
        if (g_tasks[index].state == TASK_UNUSED) {
            break;
        }
    }

    if (index == MAX_TASKS) {
        return -1;
    }

    g_tasks[index].stack_base = (uint32_t)kmalloc(stack_size);
    if (!g_tasks[index].stack_base) {
        return -1;
    }

    g_tasks[index].pid = g_next_pid++;
    g_tasks[index].state = TASK_READY;
    g_tasks[index].priority = priority < 0 ? 0 : priority;
    g_tasks[index].stack_size = stack_size;
    g_tasks[index].stack_ptr = g_tasks[index].stack_base + stack_size;
    g_tasks[index].entry_point = entry;
    g_tasks[index].ticks_run = 0;
    g_task_count++;

    return g_tasks[index].pid;
}

void task_yield(void)
{
    int next_task;

    if (!g_scheduler_initialized || g_task_count == 0) {
        return;
    }

    next_task = scheduler_find_next_ready();
    if (next_task < 0) {
        return;
    }

    if (g_current_task >= 0 && g_tasks[g_current_task].state == TASK_RUNNING) {
        g_tasks[g_current_task].state = TASK_READY;
    }

    g_current_task = next_task;
    g_tasks[g_current_task].state = TASK_RUNNING;
}

void scheduler_start(void)
{
    task_yield();
}

int task_get_current(void)
{
    if (g_current_task < 0) {
        return 0;
    }

    return g_tasks[g_current_task].pid;
}

int task_get_count(void)
{
    return g_task_count;
}

void task_sleep(int pid)
{
    int index = scheduler_find_task(pid);

    if (index >= 0 && g_tasks[index].state != TASK_ZOMBIE) {
        g_tasks[index].state = TASK_SLEEPING;
        if (index == g_current_task) {
            g_current_task = -1;
        }
    }
}

void task_wake(int pid)
{
    int index = scheduler_find_task(pid);

    if (index >= 0 && g_tasks[index].state == TASK_SLEEPING) {
        g_tasks[index].state = TASK_READY;
    }
}

void task_exit(int pid)
{
    int index = scheduler_find_task(pid);

    if (index < 0) {
        return;
    }

    if (g_tasks[index].stack_base) {
        kfree((void *)g_tasks[index].stack_base);
    }

    memset(&g_tasks[index], 0, sizeof(g_tasks[index]));
    if (index == g_current_task) {
        g_current_task = -1;
    }
    if (g_task_count > 0) {
        g_task_count--;
    }
}

void scheduler_tick(uint32_t ticks)
{
    (void)ticks;

    if (g_current_task >= 0 && g_tasks[g_current_task].state == TASK_RUNNING) {
        g_tasks[g_current_task].ticks_run++;
    }

    /* Drive the active process scheduler on every timer tick so the
     * CPU hook, task scheduler, and process manager are connected as one loop.
     */
    process_schedule();
}
