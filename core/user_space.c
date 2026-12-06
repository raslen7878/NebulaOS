/*
 *  NebulaOS User Space Implementation
 *
 *  تنفيذ فضاء المستخدم مع فصل kernel/user mode
 */

#include "user_space.h"
#include "process.h"
#include "vmm.h"
#include "system.h"
#include "string.h"
#include "vgacon.h"
#include "sys/syscall.h"

/* ============================================================
   User Space Constants
   ============================================================ */
#define USER_STACK_SIZE     (64 * 1024)      /* 64KB user stack */
#define USER_HEAP_SIZE      (256 * 1024)     /* 256KB user heap */
#define USER_CODE_START     0x400000         /* 4MB user code start */
#define USER_STACK_START    0xBFFFF000       /* User stack top */
#define USER_HEAP_START     0x60000000       /* User heap start */

/* ============================================================
   user_space_init - تهيئة فضاء المستخدم
   ============================================================ */
int user_space_init(void)
{
    static int g_user_space_initialized = 0;

    if (g_user_space_initialized) {
        return 0;
    }

    /* تهيئة جداول الصفحات للمستخدم */
    /* إعداد memory mapping للـ user space */

    vgacon_print("Initializing User Space...\n");
    g_user_space_initialized = 1;
    return 0;
}

/* ============================================================
   user_process_create - إنشاء عملية مستخدم
   ============================================================ */
int user_process_create(const char *filename, void *entry_point)
{
    process_t *proc = NULL;
    int pid;
    int slot;
    void *saved_dir;

    (void)filename;

    /* تخصيص عملية جديدة */
    pid = process_create((void (*)(void))entry_point, USER_STACK_SIZE);
    if (pid < 0) return -1;

    for (slot = 0; slot < MAX_PROCESSES; slot++) {
        if (g_processes[slot].pid == pid) {
            proc = &g_processes[slot];
            break;
        }
    }

    if (!proc) {
        return -1;
    }

    if (!proc->page_directory) {
        proc->page_directory = vmm_create_page_directory();
        if (!proc->page_directory) {
            process_terminate(pid);
            return -1;
        }
    }

    saved_dir = vmm_get_current_page_directory();
    vmm_switch_page_directory((page_directory_t *)proc->page_directory);

    /* إعداد user space memory layout */
    proc->user_code_start = USER_CODE_START;
    proc->user_stack_start = USER_STACK_START;
    proc->user_heap_start = USER_HEAP_START;
    proc->user_heap_ptr = USER_HEAP_START;

    /* تخصيص صفحات للـ user space */
    if (vmm_alloc_user_pages(proc->user_code_start, 1024) < 0) { /* 4MB code */
        process_terminate(pid);
        if (saved_dir) vmm_switch_page_directory((page_directory_t *)saved_dir);
        return -1;
    }

    if (vmm_alloc_user_pages(proc->user_stack_start - USER_STACK_SIZE, 16) < 0) { /* 64KB stack */
        process_terminate(pid);
        if (saved_dir) vmm_switch_page_directory((page_directory_t *)saved_dir);
        return -1;
    }

    /* نسخ الكود إلى user space */
    if (entry_point) {
        memcpy((void*)proc->user_code_start, entry_point, 4096); /* Placeholder */
    }

    /* إعداد user mode context */
    proc->regs.cs = 0x1B;    /* User code segment */
    proc->regs.ds = 0x23;    /* User data segment */
    proc->regs.es = 0x23;
    proc->regs.fs = 0x23;
    proc->regs.gs = 0x23;
    proc->regs.ss = 0x23;    /* User stack segment */

    proc->regs.esp = USER_STACK_START;  /* User stack pointer */
    proc->regs.eip = proc->user_code_start; /* User code entry */

    /* Set IOPL to 3 for user mode */
    proc->regs.eflags = 0x202; /* IF = 1 */

    proc->is_user_process = 1;
    proc->is_kernel_process = 0;

    if (saved_dir) {
        vmm_switch_page_directory((page_directory_t *)saved_dir);
    }

    vgacon_print("Created user process PID: ");
    vgacon_print_int(pid);
    vgacon_print("\n");

    return pid;
}

/* ============================================================
   user_switch_to_user_mode - التبديل للوضع المستخدم
   ============================================================ */
void user_switch_to_user_mode(process_t *proc)
{
    /* تحميل user space page directory */
    vmm_switch_to_user_space(proc);

    /* التبديل للـ user mode عبر IRET */
    __asm__ volatile(
        "mov %0, %%esp\n"
        "pushl %1\n"    /* User SS */
        "pushl %2\n"    /* User ESP */
        "pushl %3\n"    /* User EFLAGS */
        "pushl %4\n"    /* User CS */
        "pushl %5\n"    /* User EIP */
        "iret\n"
        :
        : "r"(proc->regs.esp),
          "r"(proc->regs.ss),
          "r"(proc->regs.esp),
          "r"(proc->regs.eflags),
          "r"(proc->regs.cs),
          "r"(proc->regs.eip)
    );
}

/* ============================================================
   user_syscall_handler - معالج استدعاءات النظام من المستخدم
   ============================================================ */
void user_syscall_handler(struct regs *r)
{
    /* التحقق من صحة المعاملات من user space */
    if (!user_validate_pointer((void *)r->ebx) ||
        !user_validate_pointer((void *)r->ecx) ||
        !user_validate_pointer((void *)r->edx)) {
        /* Invalid user pointer - kill process */
        process_terminate(g_current_process);
        return;
    }

    /* معالجة الـ syscall */
    syscall_handler((uint32_t *)r);
}

/* ============================================================
   user_validate_pointer - التحقق من صحة مؤشر المستخدم
   ============================================================ */
int user_validate_pointer(void *ptr)
{
    uint32_t addr = (uint32_t)ptr;

    /* التحقق من أن العنوان في user space */
    if (addr >= KERNEL_SPACE_START) {
        return 0; /* Kernel space - invalid for user */
    }

    /* التحقق من وجود الصفحة */
    if (!vmm_is_page_mapped(addr)) {
        return 0; /* Page not mapped */
    }

    return 1; /* Valid */
}

/* ============================================================
   user_allocate_heap - تخصيص ذاكرة في heap المستخدم
   ============================================================ */
void* user_allocate_heap(size_t size)
{
    process_t *proc = &g_processes[g_current_process];

    if (!proc->is_user_process) return NULL;

    /* تخصيص من user heap */
    if (proc->user_heap_ptr + size > proc->user_heap_start + USER_HEAP_SIZE) {
        return NULL; /* Out of heap space */
    }

    void *ptr = (void*)proc->user_heap_ptr;
    proc->user_heap_ptr += size;

    return ptr;
}

/* ============================================================
   user_copy_from_user - نسخ من user space
   ============================================================ */
int user_copy_from_user(void *kernel_dest, const void *user_src, size_t size)
{
    if (!user_validate_pointer((void*)user_src) ||
        !user_validate_pointer((void*)user_src + size - 1)) {
        return -1; /* Invalid user pointer */
    }

    memcpy(kernel_dest, user_src, size);
    return 0;
}

/* ============================================================
   user_copy_to_user - نسخ إلى user space
   ============================================================ */
int user_copy_to_user(void *user_dest, const void *kernel_src, size_t size)
{
    if (!user_validate_pointer(user_dest) ||
        !user_validate_pointer(user_dest + size - 1)) {
        return -1; /* Invalid user pointer */
    }

    memcpy(user_dest, kernel_src, size);
    return 0;
}
