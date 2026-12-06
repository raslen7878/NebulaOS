/*
 *  NebulaOS Virtual Memory Management
 *
 *  نظام الذاكرة الافتراضية مع الـ paging
 *  يوفر حماية الذاكرة وعزل العمليات
 */

#ifndef NEBULA_VMM_H
#define NEBULA_VMM_H

#include "types.h"

struct process_t;

/* ============================================================
   Page Table Structures
   ============================================================ */

#define PAGE_SIZE           4096    /* 4KB pages */
#define PAGE_SHIFT          12
#define PAGE_MASK           (~(PAGE_SIZE - 1))

/* Page Directory Entry */
typedef struct {
    uint32_t present        : 1;    /* Page present in memory */
    uint32_t rw             : 1;    /* Read/write permissions */
    uint32_t user           : 1;    /* User/supervisor level */
    uint32_t write_through  : 1;    /* Write-through caching */
    uint32_t cache_disabled : 1;    /* Cache disabled */
    uint32_t accessed       : 1;    /* Page accessed */
    uint32_t dirty          : 1;    /* Page modified */
    uint32_t page_size      : 1;    /* 0 = 4KB, 1 = 4MB */
    uint32_t global         : 1;    /* Global page */
    uint32_t available      : 3;    /* Available for OS use */
    uint32_t frame_addr     : 20;   /* Physical frame address */
} __attribute__((packed)) page_dir_entry_t;

/* Page Table Entry */
typedef struct {
    uint32_t present        : 1;    /* Page present in memory */
    uint32_t rw             : 1;    /* Read/write permissions */
    uint32_t user           : 1;    /* User/supervisor level */
    uint32_t write_through  : 1;    /* Write-through caching */
    uint32_t cache_disabled : 1;    /* Cache disabled */
    uint32_t accessed       : 1;    /* Page accessed */
    uint32_t dirty          : 1;    /* Page modified */
    uint32_t zero           : 1;    /* Always zero */
    uint32_t global         : 1;    /* Global page */
    uint32_t available      : 3;    /* Available for OS use */
    uint32_t frame_addr     : 20;   /* Physical frame address */
} __attribute__((packed)) page_table_entry_t;

/* Page Directory (1024 entries = 4MB address space coverage) */
typedef struct {
    page_dir_entry_t entries[1024];
} page_directory_t;

/* Page Table (1024 entries = 4MB) */
typedef struct {
    page_table_entry_t entries[1024];
} page_table_t;

/* ============================================================
   Memory Region Types
   ============================================================ */

#define REGION_CODE         0x01    /* Executable code */
#define REGION_DATA         0x02    /* Data segment */
#define REGION_STACK        0x04    /* Stack */
#define REGION_HEAP         0x08    /* Heap */
#define REGION_SHARED       0x10    /* Shared memory */
#define REGION_IO           0x20    /* I/O mapped */

typedef struct {
    uint32_t virtual_addr;          /* Virtual base address */
    uint32_t physical_addr;         /* Physical base address */
    uint32_t size;                  /* Region size in bytes */
    uint32_t flags;                 /* Region flags */
    uint32_t permissions;           /* Access permissions */
    int      mapped;                /* Is region mapped? */
} memory_region_t;

/* ============================================================
   Virtual Memory Manager API
   ============================================================ */

/* Initialization */
int vmm_init(void);

/* Page Directory Management */
page_directory_t *vmm_create_page_directory(void);
void vmm_destroy_page_directory(page_directory_t *dir);
void vmm_switch_page_directory(page_directory_t *dir);

/* Memory Mapping */
int vmm_map_page(uint32_t virtual_addr, uint32_t physical_addr, uint32_t flags);
int vmm_unmap_page(uint32_t virtual_addr);
int vmm_map_region(uint32_t virtual_addr, uint32_t physical_addr, uint32_t size, uint32_t flags);
int vmm_unmap_region(uint32_t virtual_addr, uint32_t size);

/* Memory Allocation */
uint32_t vmm_alloc_pages(uint32_t num_pages);
void vmm_free_pages(uint32_t addr, uint32_t num_pages);
uint32_t vmm_alloc_region(uint32_t size, uint32_t flags);

/* Address Translation */
uint32_t vmm_virtual_to_physical(uint32_t virtual_addr);
uint32_t vmm_get_page_flags(uint32_t virtual_addr);

/* Memory Protection */
int vmm_set_page_permissions(uint32_t virtual_addr, uint32_t permissions);
int vmm_protect_region(uint32_t virtual_addr, uint32_t size, uint32_t permissions);

/* Page Fault Handling */
void vmm_page_fault_handler(uint32_t fault_addr, uint32_t error_code);

/* Statistics and Debugging */
void vmm_print_page_directory(page_directory_t *dir);
void vmm_print_memory_map(void);
uint32_t vmm_get_used_pages(void);
uint32_t vmm_get_free_pages(void);

/* Process Memory Management */
int vmm_create_process_address_space(int pid);
int vmm_destroy_process_address_space(int pid);
int vmm_clone_address_space(int parent_pid, int child_pid);

/* Kernel Memory Management */
uint32_t vmm_kmalloc(uint32_t size);
void vmm_kfree(uint32_t addr);
void *vmm_get_current_page_directory(void);
int vmm_alloc_user_pages(uint32_t virtual_addr, uint32_t num_pages);
void vmm_switch_to_user_space(struct process_t *proc);
int vmm_is_page_mapped(uint32_t addr);
int vmm_is_page_mapped_for_process(struct process_t *proc, uint32_t addr);
int vmm_is_page_writable_for_process(struct process_t *proc, uint32_t addr);
int vmm_alloc_page_on_demand(struct process_t *proc, uint32_t addr);
int vmm_swap_in_page(struct process_t *proc, uint32_t addr);
void *vmm_clone_page_directory(void *page_directory);
int vmm_share_page(struct process_t *src_proc, struct process_t *dst_proc, uint32_t addr);
int vmm_set_page_protection(struct process_t *proc, uint32_t addr, int protection);

/* ============================================================
   Constants and Limits
   ============================================================ */

#define MAX_PAGE_DIRECTORIES    64      /* Maximum processes */
#define MAX_MEMORY_REGIONS     128     /* Per process */
#define KERNEL_VIRTUAL_BASE    0xC0000000  /* 3GB */
#define USER_VIRTUAL_BASE      0x00000000  /* User space starts at 0 */

#define VMM_FLAG_PRESENT       (1 << 0)
#define VMM_FLAG_RW            (1 << 1)
#define VMM_FLAG_USER          (1 << 2)
#define VMM_FLAG_WRITE_THROUGH (1 << 3)
#define VMM_FLAG_CACHE_DISABLE (1 << 4)
#define VMM_FLAG_ACCESSED      (1 << 5)
#define VMM_FLAG_DIRTY         (1 << 6)
#define VMM_FLAG_GLOBAL        (1 << 8)

#endif /* NEBULA_VMM_H */
