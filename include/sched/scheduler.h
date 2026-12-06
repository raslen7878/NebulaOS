/*
 *  NebulaOS Scheduler Header
 */

#ifndef NEBULA_SCHEDULER_H
#define NEBULA_SCHEDULER_H

#include "../types.h"

/* ============================================================
   Task States
   ============================================================ */
#define TASK_UNUSED     0
#define TASK_READY      1
#define TASK_RUNNING    2
#define TASK_SLEEPING   3
#define TASK_ZOMBIE     4

/* ============================================================
   Task Structure
   ============================================================ */
#define MAX_TASKS       64

typedef struct {
    int         pid;            /* Process ID */
    int         state;          /* Task state */
    int         priority;       /* Priority (higher = more CPU) */
    uint32_t    stack_ptr;      /* Current stack pointer */
    uint32_t    stack_base;     /* Base of stack allocation */
    uint32_t    stack_size;     /* Stack size in bytes */
    void        (*entry_point)(void);
    uint32_t    ticks_run;      /* Total ticks executed */
} task_t;

/* ============================================================
   API
   ============================================================ */

/* تهيئة المجدول */
void scheduler_init(void);

/* إنشاء مهمة جديدة */
int task_create(void (*entry)(void), uint32_t stack_size, int priority);

/* التخلي عن CPU */
void task_yield(void);

/* بدء الجدولة */
void scheduler_start(void);

/* الحصول على PID الحالي */
int task_get_current(void);

/* عدد المهام النشطة */
int task_get_count(void);

/* إيقاف/إيقاظ مهمة */
void task_sleep(int pid);
void task_wake(int pid);

/* إنهاء مهمة */
void task_exit(int pid);

/* Timer callback */
void scheduler_tick(uint32_t ticks);

/* Context Switch ASM */
void context_switch(uint32_t *old_sp, uint32_t *new_sp);

#endif /* NEBULA_SCHEDULER_H */
