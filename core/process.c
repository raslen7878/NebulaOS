/*
 *  NebulaOS Process Management Implementation
 *
 *  تنفيذ إدارة العمليات - Process Creation, Scheduling, Termination
 */

#include "process.h"
#include "system.h"
#include "string.h"
#include "sched/scheduler.h"
#include "storage.h"
#include "loader/elf.h"
#include "vmm.h"

static void process_idle_entry(void)
{
    while (1) {
        process_schedule();
    }
}

static process_t *process_find_by_pid(int pid)
{
    int i;

    for (i = 0; i < MAX_PROCESSES; i++) {
        if (g_processes[i].state != PROCESS_UNUSED && g_processes[i].pid == pid) {
            return &g_processes[i];
        }
    }

    return NULL;
}

/* ============================================================
   Global Process Table
   ============================================================ */
process_t g_processes[MAX_PROCESSES];
int g_process_count = 0;
int g_current_process = -1;
static int g_next_pid = 1;

/* ============================================================
   process_init - تهيئة نظام العمليات
   ============================================================ */
void process_init(void)
{
    int i;

    if (g_process_count > 0 && g_current_process >= 0) {
        process_t *current = &g_processes[g_current_process];
        if (!current->page_directory) {
            current->page_directory = vmm_get_current_page_directory();
        }
        current->is_kernel_process = true;
        return;
    }

    /* تهيئة جدول العمليات */
    for (i = 0; i < MAX_PROCESSES; i++) {
        memset(&g_processes[i], 0, sizeof(process_t));
        g_processes[i].state = PROCESS_UNUSED;
        g_processes[i].pid = 0;
    }

    g_process_count = 0;
    g_current_process = -1;
    g_next_pid = 1;

    /* إنشاء عملية init (PID 1) */
    process_create(NULL, DEFAULT_STACK_SIZE);
    g_processes[0].pid = 1;
    g_processes[0].ppid = 0;
    g_processes[0].state = PROCESS_RUNNING;
    g_processes[0].page_directory = vmm_get_current_page_directory();
    g_processes[0].is_kernel_process = true;
    g_current_process = 0;
    g_process_count = 1;
}

/* ============================================================
   process_find_free_slot - إيجاد مكان فارغ في جدول العمليات
   ============================================================ */
static int process_find_free_slot(void)
{
    int i;
    for (i = 0; i < MAX_PROCESSES; i++) {
        if (g_processes[i].state == PROCESS_UNUSED)
            return i;
    }
    return -1;
}

/* ============================================================
   process_allocate_pid - تخصيص PID جديد
   ============================================================ */
static int process_allocate_pid(void)
{
    int pid = g_next_pid++;
    if (g_next_pid < 1) g_next_pid = 1; /* تجنب PID 0 */
    return pid;
}

/* ============================================================
   process_setup_stack - إعداد stack للعملية الجديدة
   ============================================================ */
static uint32_t process_setup_stack(uint32_t stack_base, uint32_t stack_size, void (*entry)(void))
{
    uint32_t *sp = (uint32_t *)(stack_base + stack_size);
    uint32_t esp_value;

    if (!entry) {
        entry = process_idle_entry;
    }

    /* CPU context عند interrupt */
    *--sp = 0x202;              /* EFLAGS (interrupts enabled) */
    *--sp = 0x08;               /* CS (kernel code segment) */
    *--sp = (uint32_t)entry;    /* EIP (entry point) */

    /* General purpose registers */
    *--sp = 0;  /* eax */
    *--sp = 0;  /* ecx */
    *--sp = 0;  /* edx */
    *--sp = 0;  /* ebx */
    esp_value = (uint32_t)sp + sizeof(uint32_t);
    *--sp = esp_value;  /* esp */
    *--sp = 0;  /* ebp */
    *--sp = 0;  /* esi */
    *--sp = 0;  /* edi */

    /* Segment registers */
    *--sp = 0x10;  /* ds */
    *--sp = 0x10;  /* es */
    *--sp = 0x10;  /* fs */
    *--sp = 0x10;  /* gs */

    return (uint32_t)sp;
}

/* ============================================================
   process_create - إنشاء عملية جديدة
   ============================================================ */
int process_create(void (*entry)(void), uint32_t stack_size)
{
    int slot, pid;
    process_t *proc;
    void *stack_mem;

    /* إيجاد مكان فارغ */
    slot = process_find_free_slot();
    if (slot < 0)
        return -1; /* لا توجد أماكن متاحة */

    /* تخصيص PID */
    pid = process_allocate_pid();

    /* تخصيص ذاكرة للstack */
    stack_mem = kmalloc(stack_size);
    if (!stack_mem)
        return -2; /* فشل في تخصيص الذاكرة */

    /* إعداد العملية */
    proc = &g_processes[slot];
    memset(proc, 0, sizeof(process_t));

    proc->pid = pid;
    proc->ppid = (g_current_process >= 0) ? g_processes[g_current_process].pid : 0;
    proc->state = PROCESS_READY;
    proc->priority = 1;
    proc->start_time = timer_get_ticks();

    /* إعداد الذاكرة */
    proc->stack_base = (uint32_t)stack_mem;
    proc->stack_size = stack_size;
    proc->esp = process_setup_stack(proc->stack_base, proc->stack_size, entry);
    proc->eip = (uint32_t)(entry ? entry : process_idle_entry);
    proc->ebp = proc->esp;
    proc->page_directory = NULL;
    proc->is_user_process = false;
    proc->is_kernel_process = true;
    proc->user_code_start = 0;
    proc->user_stack_start = 0;
    proc->user_heap_start = 0;
    proc->user_heap_ptr = 0;
    memset(&proc->regs, 0, sizeof(proc->regs));
    proc->regs.eip = proc->eip;
    proc->regs.esp = proc->esp;
    proc->regs.ebp = proc->ebp;
    proc->regs.cs = 0x08;
    proc->regs.ds = 0x10;
    proc->regs.es = 0x10;
    proc->regs.fs = 0x10;
    proc->regs.gs = 0x10;
    proc->regs.ss = 0x10;
    proc->regs.eflags = 0x202;

    /* إعداد الملفات المفتوحة */
    memset(proc->open_files, -1, sizeof(proc->open_files));
    proc->cwd_fd = -1; /* root directory */

    /* ربط بالعملية الأب */
    if (g_current_process >= 0) {
        proc->parent = &g_processes[g_current_process];
        /* إضافة إلى قائمة الأبناء (تبسيط) */
        proc->next_sibling = g_processes[g_current_process].children;
        g_processes[g_current_process].children = proc;
    }

    g_process_count++;

    return pid;
}

/* ============================================================
   process_exit - إنهاء عملية
   ============================================================ */
void process_exit(int exit_code)
{
    if (g_current_process < 0)
        return;

    process_t *proc = &g_processes[g_current_process];

    /* تحديث حالة العملية */
    proc->state = PROCESS_ZOMBIE;
    proc->exit_code = exit_code;

    /* إغلاق جميع الملفات المفتوحة */
    int i;
    for (i = 0; i < MAX_OPEN_FILES; i++) {
        if (proc->open_files[i] >= 0) {
            storage_close_file(proc->open_files[i]);
            proc->open_files[i] = -1;
        }
    }

    /* تحرير الذاكرة */
    if (proc->stack_base) {
        kfree((void *)proc->stack_base);
    }
    if (proc->heap_start) {
        /* تحرير heap (تبسيط) */
        kfree((void *)proc->heap_start);
    }

    /* إشعار العملية الأب */
    if (proc->parent && proc->parent->state == PROCESS_SLEEPING) {
        proc->parent->state = PROCESS_READY;
    }

    /* تبديل إلى عملية أخرى */
    process_schedule();
}

/* ============================================================
   process_wait - انتظار انتهاء عملية ابن
   ============================================================ */
int process_wait(int pid)
{
    if (g_current_process < 0)
        return -1;

    process_t *parent = &g_processes[g_current_process];

    while (1) {
        /* البحث عن عمليات ابن في حالة zombie */
        int i;
        for (i = 0; i < MAX_PROCESSES; i++) {
            process_t *child = &g_processes[i];
            if (child->state == PROCESS_ZOMBIE &&
                child->ppid == parent->pid &&
                (pid == -1 || child->pid == pid)) {

                /* تنظيف العملية */
                int exit_code = child->exit_code;
                memset(child, 0, sizeof(process_t));
                child->state = PROCESS_UNUSED;
                g_process_count--;

                return exit_code;
            }
        }

        /* لا توجد عمليات ابن منتهية، انتظار */
        parent->state = PROCESS_SLEEPING;
        process_schedule();

        /* إعادة التحقق بعد الاستيقاظ */
    }

    return -1;
}

/* ============================================================
   process_getpid - الحصول على PID الحالي
   ============================================================ */
int process_getpid(void)
{
    if (g_current_process < 0)
        return 0;
    return g_processes[g_current_process].pid;
}

/* ============================================================
   process_getppid - الحصول على PPID
   ============================================================ */
int process_getppid(void)
{
    if (g_current_process < 0)
        return 0;
    return g_processes[g_current_process].ppid;
}

/* ============================================================
   process_switch_context - تبديل السياق
   ============================================================ */
void process_switch_context(process_t *old_proc, process_t *new_proc)
{
    if (!old_proc || !new_proc)
        return;

    /* حفظ السياق الحالي */
    asm volatile (
        "pusha\n"
        "push %%ds\n"
        "push %%es\n"
        "push %%fs\n"
        "push %%gs\n"
        : : : "memory"
    );

    /* حفظ ESP */
    asm volatile ("mov %%esp, %0" : "=r"(old_proc->esp));

    /* استعادة ESP الجديد */
    asm volatile ("mov %0, %%esp" : : "r"(new_proc->esp));

    /* استعادة السياق */
    asm volatile (
        "pop %%gs\n"
        "pop %%fs\n"
        "pop %%es\n"
        "pop %%ds\n"
        "popa\n"
        : : : "memory"
    );
}

/* ============================================================
   process_schedule - جدولة العمليات
   ============================================================ */
void process_schedule(void)
{
    if (g_process_count <= 1)
        return;

    process_t *current = (g_current_process >= 0) ? &g_processes[g_current_process] : NULL;

    /* إيجاد العملية التالية الجاهزة */
    int next_idx = (g_current_process + 1) % MAX_PROCESSES;
    int start_idx = next_idx;

    do {
        if (g_processes[next_idx].state == PROCESS_READY) {
            /* تبديل السياق */
            if (current) {
                current->state = PROCESS_READY;
            }
            g_processes[next_idx].state = PROCESS_RUNNING;
            g_current_process = next_idx;

            if (current) {
                process_switch_context(current, &g_processes[next_idx]);
            }
            return;
        }
        next_idx = (next_idx + 1) % MAX_PROCESSES;
    } while (next_idx != start_idx);

    /* لا توجد عمليات جاهزة، العودة للعملية الحالية */
}

/* ============================================================
   process_print_info - طباعة معلومات العمليات
   ============================================================ */
void process_print_info(void)
{
    int i;
    char buf[256];
    
    /* Use sprintf-like function or direct printing */
    for (i = 0; i < MAX_PROCESSES; i++) {
        if (g_processes[i].state != PROCESS_UNUSED) {
            const char *state_str;
            switch (g_processes[i].state) {
                case PROCESS_READY: state_str = "READY"; break;
                case PROCESS_RUNNING: state_str = "RUNNING"; break;
                case PROCESS_SLEEPING: state_str = "SLEEPING"; break;
                case PROCESS_ZOMBIE: state_str = "ZOMBIE"; break;
                case PROCESS_STOPPED: state_str = "STOPPED"; break;
                default: state_str = "UNKNOWN"; break;
            }

            /* Simple output without printf */
            /* In a real implementation, you'd format this properly */
        }
    }
}

/* ============================================================
   System Call Implementations
   ============================================================ */

/* process_fork - إنشاء عملية ابن */
int process_fork(void)
{
    int child_pid;
    process_t *parent;
    process_t *child;

    if (g_current_process < 0) {
        return -1;
    }

    parent = &g_processes[g_current_process];
    child_pid = process_create((void (*)(void))parent->eip,
                               parent->stack_size ? parent->stack_size : DEFAULT_STACK_SIZE);
    if (child_pid < 0) {
        return -1;
    }

    child = process_find_by_pid(child_pid);
    if (!child) {
        return -1;
    }

    child->code_start = parent->code_start;
    child->code_size = parent->code_size;
    child->heap_size = parent->heap_size;
    child->eip = parent->eip;
    child->ebp = parent->ebp;

    if (parent->stack_base && child->stack_base && parent->stack_size == child->stack_size) {
        memcpy((void *)child->stack_base, (const void *)parent->stack_base, parent->stack_size);
        child->esp = child->stack_base + (parent->esp - parent->stack_base);
        child->ebp = child->stack_base + (parent->ebp - parent->stack_base);
    }

    if (parent->heap_start && parent->heap_size) {
        void *heap_copy = kmalloc(parent->heap_size);
        if (heap_copy) {
            memcpy(heap_copy, (const void *)parent->heap_start, parent->heap_size);
            child->heap_start = (uint32_t)heap_copy;
        } else {
            child->heap_start = 0;
            child->heap_size = 0;
        }
    }

    memcpy(child->open_files, parent->open_files, sizeof(parent->open_files));
    child->cwd_fd = parent->cwd_fd;

    return child_pid;
}

/* sys_exit - إنهاء العملية */
void sys_exit(int status)
{
    process_exit(status);
}

/* sys_wait - انتظار العمليات الأبناء */
int sys_wait(int *status)
{
    int pid = process_wait(-1);
    if (status && pid >= 0) {
        /* إيجاد العملية للحصول على exit code */
        int i;
        for (i = 0; i < MAX_PROCESSES; i++) {
            if (g_processes[i].pid == pid && g_processes[i].state == PROCESS_ZOMBIE) {
                *status = g_processes[i].exit_code;
                break;
            }
        }
    }
    return pid;
}

/* sys_getpid - الحصول على PID */
int sys_getpid(void)
{
    return process_getpid();
}

/* sys_getppid - الحصول على PPID */
int sys_getppid(void)
{
    return process_getppid();
}

/* process_execve - تنفيذ برنامج جديد (تبسيط) */
int process_execve(const char *filename, char *const argv[], char *const envp[])
{
    uint32_t entry_point;
    void *new_stack;
    process_t *proc;

    (void)argv;
    (void)envp;

    if (g_current_process < 0 || !filename) {
        return -1;
    }

    if (elf_load(filename, &entry_point) < 0) {
        return -1;
    }

    proc = &g_processes[g_current_process];
    new_stack = kmalloc(proc->stack_size ? proc->stack_size : DEFAULT_STACK_SIZE);
    if (!new_stack) {
        return -1;
    }

    if (proc->stack_base) {
        kfree((void *)proc->stack_base);
    }

    proc->stack_base = (uint32_t)new_stack;
    proc->stack_size = proc->stack_size ? proc->stack_size : DEFAULT_STACK_SIZE;
    proc->esp = process_setup_stack(proc->stack_base, proc->stack_size, (void (*)(void))entry_point);
    proc->ebp = proc->esp;
    proc->eip = entry_point;
    proc->code_start = entry_point;
    proc->code_size = 0;
    proc->state = PROCESS_RUNNING;
    proc->regs.eip = proc->eip;
    proc->regs.esp = proc->esp;
    proc->regs.ebp = proc->ebp;

    return 0;
}

void process_terminate(int pid)
{
    process_t *proc = process_find_by_pid(pid);

    if (!proc) {
        return;
    }

    if (g_current_process >= 0 && &g_processes[g_current_process] == proc) {
        process_exit(-1);
        return;
    }

    proc->state = PROCESS_ZOMBIE;
    proc->exit_code = -1;
}

int process_waitpid(int pid, int *status, int options)
{
    int exit_code;
    (void)options;

    exit_code = process_wait(pid);
    if (status && exit_code >= 0) {
        *status = exit_code;
    }

    return exit_code;
}

int process_kill(int pid, int sig)
{
    process_t *proc = process_find_by_pid(pid);

    (void)sig;

    if (!proc) {
        return -1;
    }

    if (proc->state == PROCESS_UNUSED || proc->state == PROCESS_ZOMBIE) {
        return -1;
    }

    proc->state = PROCESS_ZOMBIE;
    proc->exit_code = -1;
    return 0;
}
