/*
 *  NebulaOS Process Management
 *
 *  إدارة العمليات - Process Control Block + Lifecycle Management
 *  مستخرج من linux/kernel/fork.c + linux/kernel/exit.c
 */

#ifndef NEBULA_PROCESS_H
#define NEBULA_PROCESS_H

#include "types.h"
#include "sched/scheduler.h"

/* ============================================================
   Process States (بناءً على Linux)
   ============================================================ */
#define PROCESS_UNUSED      0
#define PROCESS_READY       1
#define PROCESS_RUNNING     2
#define PROCESS_SLEEPING    3
#define PROCESS_ZOMBIE      4
#define PROCESS_STOPPED     5

/* ============================================================
   Process Limits
   ============================================================ */
#define MAX_PROCESSES       64
#define MAX_OPEN_FILES      16
#define DEFAULT_STACK_SIZE  (64*1024)  /* 64KB */

/* ============================================================
   Process Control Block (PCB)
   ============================================================ */
typedef struct process_t {
    /* Basic Information */
    int         pid;                    /* Process ID */
    int         ppid;                   /* Parent Process ID */
    int         state;                  /* Process state */
    int         exit_code;              /* Exit code */

    /* Scheduling */
    int         priority;               /* Priority level */
    uint32_t    ticks_run;              /* CPU time used */

    /* Memory Management */
    uint32_t    code_start;             /* Code segment start */
    uint32_t    code_size;              /* Code segment size */
    uint32_t    heap_start;             /* Heap start address */
    uint32_t    heap_size;              /* Current heap size */
    uint32_t    stack_base;             /* Stack base address */
    uint32_t    stack_size;             /* Stack size */

    /* File Management */
    int         open_files[MAX_OPEN_FILES]; /* Open file descriptors */
    int         cwd_fd;                 /* Current working directory */

    /* Context */
    uint32_t    esp;                    /* Stack pointer */
    uint32_t    ebp;                    /* Base pointer */
    uint32_t    eip;                    /* Instruction pointer */

    /* Timing */
    uint32_t    start_time;             /* Process start time */
    uint32_t    user_time;              /* Time in user mode */
    uint32_t    kernel_time;            /* Time in kernel mode */

    /* Address Space */
    void       *page_directory;         /* Process page directory */
    bool        is_user_process;        /* Runs in user mode */
    bool        is_kernel_process;      /* Runs in kernel mode */
    uint32_t    user_code_start;        /* User code base */
    uint32_t    user_stack_start;       /* User stack top */
    uint32_t    user_heap_start;        /* User heap base */
    uint32_t    user_heap_ptr;          /* User heap current break */
    regs_t      regs;                   /* Saved CPU register frame */

    /* Process Tree */
    struct process_t *parent;           /* Parent process */
    struct process_t *children;         /* Child processes list */
    struct process_t *next_sibling;     /* Next sibling */

} process_t;

/* ============================================================
   Global Process Table
   ============================================================ */
extern process_t g_processes[MAX_PROCESSES];
extern int g_process_count;
extern int g_current_process;

/* ============================================================
   Process Management API
   ============================================================ */

/* تهيئة نظام العمليات */
void process_init(void);

/* إنشاء عملية جديدة */
int process_create(void (*entry)(void), uint32_t stack_size);
int process_fork(void);
int process_execve(const char *filename, char *const argv[], char *const envp[]);

/* إنهاء عملية */
void process_exit(int exit_code);
void process_terminate(int pid);

/* انتظار انتهاء عملية ابن */
int process_wait(int pid);
int process_waitpid(int pid, int *status, int options);

/* الحصول على PID الحالي */
int process_getpid(void);

/* الحصول على PPID */
int process_getppid(void);

/* تبديل السياق */
void process_switch_context(process_t *old_proc, process_t *new_proc);

/* جدولة العمليات */
void process_schedule(void);

/* طباعة معلومات العمليات */
void process_print_info(void);
int process_kill(int pid, int sig);

#endif /* NEBULA_PROCESS_H */
