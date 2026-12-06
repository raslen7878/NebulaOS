/*
 *  NebulaOS Memory Protection Implementation
 *
 *  تنفيذ حماية الذاكرة بين العمليات
 */

#include "memory_protection.h"
#include "vmm.h"
#include "process.h"
#include "system.h"
#include "string.h"
#include "vgacon.h"
#include "user_space.h"

/* ============================================================
   Memory Protection Constants
   ============================================================ */
#define PAGE_FAULT_ERROR_PRESENT    0x01
#define PAGE_FAULT_ERROR_WRITE      0x02
#define PAGE_FAULT_ERROR_USER       0x04
#define PAGE_FAULT_ERROR_RESERVED   0x08

/* ============================================================
   memory_protection_init - تهيئة نظام حماية الذاكرة
   ============================================================ */
int memory_protection_init(void)
{
    static int g_memory_protection_initialized = 0;

    if (g_memory_protection_initialized) {
        return 0;
    }

    /* تهيئة جداول الصفحات مع حماية */
    /* إعداد page fault handler */

    vgacon_print("Initializing Memory Protection...\n");
    g_memory_protection_initialized = 1;
    return 0;
}

/* ============================================================
   memory_protect_process - حماية ذاكرة عملية
   ============================================================ */
int memory_protect_process(int pid)
{
    process_t *proc;

    if (pid < 0 || pid >= MAX_PROCESSES) return -1;
    proc = &g_processes[pid];

    if (proc->state == PROCESS_UNUSED) return -1;

    if (!proc->page_directory) {
        proc->page_directory = vmm_create_page_directory();
        if (!proc->page_directory) return -1;
    }

    return 0;
}

/* ============================================================
   memory_validate_access - التحقق من صحة الوصول للذاكرة
   ============================================================ */
int memory_validate_access(void *addr, size_t size, int write)
{
    process_t *proc = &g_processes[g_current_process];
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = start_addr + size;

    /* التحقق من حدود العناوين */
    if (start_addr >= KERNEL_SPACE_START && !proc->is_kernel_process) {
        return 0; /* User process trying to access kernel space */
    }

    /* التحقق من وجود الصفحات */
    for (uint32_t addr_check = start_addr; addr_check < end_addr; addr_check += PAGE_SIZE) {
        if (!vmm_is_page_mapped_for_process(proc, addr_check)) {
            return 0; /* Page not mapped */
        }

        /* التحقق من صلاحيات الكتابة */
        if (write && !vmm_is_page_writable_for_process(proc, addr_check)) {
            return 0; /* No write permission */
        }
    }

    return 1; /* Access valid */
}

/* ============================================================
   memory_page_fault_handler - معالج أخطاء الصفحات
   ============================================================ */
void memory_page_fault_handler(struct regs *r, uint32_t error_code)
{
    uint32_t fault_addr;
    process_t *proc = &g_processes[g_current_process];
    (void)r;

    /* قراءة عنوان الخطأ */
    __asm__ volatile("mov %%cr2, %0" : "=r"(fault_addr));

    /* تحليل سبب الخطأ */
    if (!(error_code & PAGE_FAULT_ERROR_PRESENT)) {
        /* Page not present */
        if (fault_addr >= KERNEL_SPACE_START) {
            vgacon_print("Kernel Page Fault at: 0x");
            vgacon_print_hex(fault_addr);
            while (1) { }
        } else {
            if (memory_handle_user_page_fault(proc, fault_addr)) {
                return; /* Handled successfully */
            }
        }
    } else if (error_code & PAGE_FAULT_ERROR_WRITE) {
        /* Write to read-only page */
        if (error_code & PAGE_FAULT_ERROR_USER) {
            /* User process trying to write to protected page */
            vgacon_print("User write protection violation at: 0x");
            vgacon_print_hex(fault_addr);
            process_terminate(g_current_process);
            return;
        }
    }

    /* Unhandled page fault */
    vgacon_print("Unhandled Page Fault at: 0x");
    vgacon_print_hex(fault_addr);
    vgacon_print(" Error: 0x");
    vgacon_print_hex(error_code);

    if (proc->is_user_process) {
        process_terminate(g_current_process);
    } else {
        while (1) { }
    }
}

/* ============================================================
   memory_handle_user_page_fault - معالجة خطأ صفحة مستخدم
   ============================================================ */
int memory_handle_user_page_fault(process_t *proc, uint32_t addr)
{
    /* محاولة تخصيص صفحة جديدة */
    if (vmm_alloc_page_on_demand(proc, addr)) {
        return 1; /* Success */
    }

    /* محاولة تحميل صفحة من swap */
    if (vmm_swap_in_page(proc, addr)) {
        return 1; /* Success */
    }

    return 0; /* Could not handle */
}

/* ============================================================
   memory_isolate_processes - عزل العمليات عن بعضها
   ============================================================ */
int memory_isolate_processes(int pid1, int pid2)
{
    process_t *proc1, *proc2;

    if (pid1 < 0 || pid1 >= MAX_PROCESSES ||
        pid2 < 0 || pid2 >= MAX_PROCESSES) return -1;

    proc1 = &g_processes[pid1];
    proc2 = &g_processes[pid2];

    if (proc1->state == PROCESS_UNUSED ||
        proc2->state == PROCESS_UNUSED) return -1;

    /* التأكد من أن كل عملية لها page directory منفصل */
    if (proc1->page_directory == proc2->page_directory) {
        /* إنشاء page directory منفصل للعملية الثانية */
        proc2->page_directory = vmm_clone_page_directory(proc1->page_directory);
        if (!proc2->page_directory) return -1;
    }

    return 0;
}

/* ============================================================
   memory_share_region - مشاركة منطقة ذاكرة بين عمليتين
   ============================================================ */
int memory_share_region(int pid1, int pid2, void *addr, size_t size)
{
    process_t *proc1, *proc2;
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = start_addr + size;

    if (pid1 < 0 || pid1 >= MAX_PROCESSES ||
        pid2 < 0 || pid2 >= MAX_PROCESSES) return -1;

    proc1 = &g_processes[pid1];
    proc2 = &g_processes[pid2];

    if (proc1->state == PROCESS_UNUSED ||
        proc2->state == PROCESS_UNUSED) return -1;

    /* مشاركة الصفحات بين العمليتين */
    for (uint32_t addr_check = start_addr; addr_check < end_addr; addr_check += PAGE_SIZE) {
        if (!vmm_share_page(proc1, proc2, addr_check)) {
            return -1; /* Failed to share page */
        }
    }

    return 0;
}

/* ============================================================
   memory_protect_region - حماية منطقة ذاكرة
   ============================================================ */
int memory_protect_region(void *addr, size_t size, int protection)
{
    process_t *proc = &g_processes[g_current_process];
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = start_addr + size;

    /* تطبيق الحماية على المنطقة */
    for (uint32_t addr_check = start_addr; addr_check < end_addr; addr_check += PAGE_SIZE) {
        if (!vmm_set_page_protection(proc, addr_check, protection)) {
            return -1; /* Failed to set protection */
        }
    }

    return 0;
}
