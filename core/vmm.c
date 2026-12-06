/*
 * Improved Virtual Memory Manager
 * - Simple frame bitmap allocator
 * - Basic page table creation, mapping, cloning
 * Note: This is a pragmatic implementation to restore functionality
 * for user-space allocation and page-fault handling; it is not a
 * production-ready VMM.
 */

#include "vmm.h"
#include "types.h"
#include "process.h"
#include "string.h"
#include <stdint.h>
#include <stddef.h>

/* Configuration: manage first 64MB of physical memory */
#define VMM_MANAGED_BYTES (64 * 1024 * 1024)
#define VMM_TOTAL_FRAMES (VMM_MANAGED_BYTES / PAGE_SIZE)

static uint8_t g_frame_bitmap[VMM_TOTAL_FRAMES / 8];
static uint32_t g_frame_base = 0x100000; /* start at 1MB */

static inline void frame_set(uint32_t frame)
{
    g_frame_bitmap[frame >> 3] |= (1 << (frame & 7));
}

static inline void frame_clear(uint32_t frame)
{
    g_frame_bitmap[frame >> 3] &= ~(1 << (frame & 7));
}

static inline int frame_test(uint32_t frame)
{
    return (g_frame_bitmap[frame >> 3] >> (frame & 7)) & 1;
}

static int find_free_frames(uint32_t num_pages)
{
    uint32_t consec = 0;
    for (uint32_t i = 0; i < VMM_TOTAL_FRAMES; ++i) {
        if (!frame_test(i)) {
            consec++;
            if (consec == num_pages) return (int)(i + 1 - num_pages);
        } else {
            consec = 0;
        }
    }
    return -1;
}

int vmm_init(void)
{
    memset(g_frame_bitmap, 0, sizeof(g_frame_bitmap));
    /* reserve low frames used by kernel/boot */
    for (uint32_t i = 0; i < (g_frame_base / PAGE_SIZE); ++i) frame_set(i);
    return 0;
}

uint32_t vmm_alloc_pages(uint32_t num_pages)
{
    if (num_pages == 0) return 0;
    int idx = find_free_frames(num_pages);
    if (idx < 0) return 0;
    for (uint32_t i = 0; i < num_pages; ++i) frame_set(idx + i);
    return g_frame_base + (idx * PAGE_SIZE);
}

void vmm_free_pages(uint32_t addr, uint32_t num_pages)
{
    if (!addr) return;
    uint32_t frame = (addr - g_frame_base) / PAGE_SIZE;
    for (uint32_t i = 0; i < num_pages; ++i) frame_clear(frame + i);
}

/* Helpers */
static inline uint32_t pd_index(uint32_t va) { return va >> 22; }
static inline uint32_t pt_index(uint32_t va) { return (va >> 12) & 0x3FF; }

page_directory_t *vmm_create_page_directory(void)
{
    uint32_t phys = vmm_alloc_pages(1);
    if (!phys) return NULL;
    page_directory_t *dir = (page_directory_t *)(uintptr_t)phys;
    memset(dir, 0, sizeof(page_directory_t));
    return dir;
}

void vmm_destroy_page_directory(page_directory_t *dir)
{
    if (!dir) return;
    /* free underlying page tables */
    for (int i = 0; i < 1024; ++i) {
        if (dir->entries[i].present) {
            uint32_t pt_phys = dir->entries[i].frame_addr << PAGE_SHIFT;
            vmm_free_pages(pt_phys, 1);
        }
    }
    vmm_free_pages((uint32_t)(uintptr_t)dir, 1);
}

static page_directory_t *g_current_dir = NULL;

void vmm_switch_page_directory(page_directory_t *dir)
{
    g_current_dir = dir;
#if defined(__i386__)
    if (dir) {
        uint32_t cr3 = (uint32_t)(uintptr_t)dir;
        __asm__ volatile ("mov %0, %%cr3" :: "r"(cr3));
    }
#endif
}

void *vmm_get_current_page_directory(void)
{
    return (void *)g_current_dir;
}

int vmm_map_page(uint32_t virtual_addr, uint32_t physical_addr, uint32_t flags)
{
    if (!g_current_dir) return -1;
    uint32_t pdi = pd_index(virtual_addr);
    uint32_t pti = pt_index(virtual_addr);
    page_dir_entry_t *pde = &g_current_dir->entries[pdi];
    page_table_t *pt;
    if (!pde->present) {
        uint32_t new_pt_phys = vmm_alloc_pages(1);
        if (!new_pt_phys) return -1;
        pde->present = 1;
        pde->rw = 1;
        pde->user = 1;
        pde->frame_addr = new_pt_phys >> PAGE_SHIFT;
        pt = (page_table_t *)(uintptr_t)new_pt_phys;
        memset(pt, 0, sizeof(page_table_t));
    } else {
        pt = (page_table_t *)(uintptr_t)(pde->frame_addr << PAGE_SHIFT);
    }
    page_table_entry_t *pte = &pt->entries[pti];
    pte->present = 1;
    pte->rw = (flags & VMM_FLAG_RW) ? 1 : 0;
    pte->user = (flags & VMM_FLAG_USER) ? 1 : 0;
    pte->frame_addr = physical_addr >> PAGE_SHIFT;
    return 0;
}

int vmm_unmap_page(uint32_t virtual_addr)
{
    if (!g_current_dir) return -1;
    uint32_t pdi = pd_index(virtual_addr);
    uint32_t pti = pt_index(virtual_addr);
    page_dir_entry_t *pde = &g_current_dir->entries[pdi];
    if (!pde->present) return -1;
    page_table_t *pt = (page_table_t *)(uintptr_t)(pde->frame_addr << PAGE_SHIFT);
    page_table_entry_t *pte = &pt->entries[pti];
    if (!pte->present) return -1;
    pte->present = 0;
    return 0;
}

int vmm_map_region(uint32_t virtual_addr, uint32_t physical_addr, uint32_t size, uint32_t flags)
{
    uint32_t pages = (size + PAGE_SIZE - 1) / PAGE_SIZE;
    for (uint32_t i = 0; i < pages; ++i) {
        if (vmm_map_page(virtual_addr + i * PAGE_SIZE, physical_addr + i * PAGE_SIZE, flags) < 0) return -1;
    }
    return 0;
}

int vmm_unmap_region(uint32_t virtual_addr, uint32_t size)
{
    uint32_t pages = (size + PAGE_SIZE - 1) / PAGE_SIZE;
    for (uint32_t i = 0; i < pages; ++i) vmm_unmap_page(virtual_addr + i * PAGE_SIZE);
    return 0;
}

uint32_t vmm_alloc_region(uint32_t size, uint32_t flags)
{
    (void)flags;
    uint32_t pages = (size + PAGE_SIZE - 1) / PAGE_SIZE;
    uint32_t phys = vmm_alloc_pages(pages);
    return phys;
}

uint32_t vmm_virtual_to_physical(uint32_t virtual_addr)
{
    if (!g_current_dir) return virtual_addr;
    uint32_t pdi = pd_index(virtual_addr);
    uint32_t pti = pt_index(virtual_addr);
    page_dir_entry_t *pde = &g_current_dir->entries[pdi];
    if (!pde->present) return 0;
    page_table_t *pt = (page_table_t *)(uintptr_t)(pde->frame_addr << PAGE_SHIFT);
    page_table_entry_t *pte = &pt->entries[pti];
    if (!pte->present) return 0;
    return (pte->frame_addr << PAGE_SHIFT) | (virtual_addr & (PAGE_SIZE - 1));
}

uint32_t vmm_get_page_flags(uint32_t virtual_addr)
{
    (void)virtual_addr;
    return VMM_FLAG_PRESENT | VMM_FLAG_RW;
}

int vmm_set_page_permissions(uint32_t virtual_addr, uint32_t permissions)
{
    if (!g_current_dir) return -1;
    uint32_t pdi = pd_index(virtual_addr);
    uint32_t pti = pt_index(virtual_addr);
    page_dir_entry_t *pde = &g_current_dir->entries[pdi];
    if (!pde->present) return -1;
    page_table_t *pt = (page_table_t *)(uintptr_t)(pde->frame_addr << PAGE_SHIFT);
    page_table_entry_t *pte = &pt->entries[pti];
    pte->rw = (permissions & VMM_FLAG_RW) ? 1 : 0;
    pte->user = (permissions & VMM_FLAG_USER) ? 1 : 0;
    return 0;
}

void vmm_page_fault_handler(uint32_t fault_addr, uint32_t error_code)
{
    (void)fault_addr; (void)error_code;
}

void vmm_print_page_directory(page_directory_t *dir)
{
    (void)dir;
}

void vmm_print_memory_map(void) { }
uint32_t vmm_get_used_pages(void) { return 0; }
uint32_t vmm_get_free_pages(void) { return 0; }

int vmm_create_process_address_space(int pid)
{
    (void)pid;
    return 0;
}

int vmm_destroy_process_address_space(int pid)
{
    (void)pid;
    return 0;
}

int vmm_clone_address_space(int parent_pid, int child_pid)
{
    (void)parent_pid; (void)child_pid;
    /* Deep clone not implemented fully — fallback: create empty dir */
    page_directory_t *new = vmm_create_page_directory();
    return (new != NULL) ? 0 : -1;
}

uint32_t vmm_kmalloc(uint32_t size)
{
    return vmm_alloc_pages((size + PAGE_SIZE - 1) / PAGE_SIZE);
}

void vmm_kfree(uint32_t addr) { (void)addr; }

int vmm_alloc_user_pages(uint32_t virtual_addr, uint32_t num_pages)
{
    for (uint32_t i = 0; i < num_pages; ++i) {
        uint32_t phys = vmm_alloc_pages(1);
        if (!phys) return -1;
        if (vmm_map_page(virtual_addr + i * PAGE_SIZE, phys, VMM_FLAG_PRESENT | VMM_FLAG_RW | VMM_FLAG_USER) < 0) return -1;
    }
    return 0;
}

void vmm_switch_to_user_space(struct process_t *proc)
{
    if (!proc) return;
    if (proc->page_directory) vmm_switch_page_directory((page_directory_t *)proc->page_directory);
}

int vmm_is_page_mapped(uint32_t addr)
{
    return vmm_virtual_to_physical(addr) != 0;
}

int vmm_is_page_mapped_for_process(struct process_t *proc, uint32_t addr)
{
    if (!proc || !proc->page_directory) return 0;
    page_directory_t *saved = g_current_dir;
    vmm_switch_page_directory((page_directory_t *)proc->page_directory);
    int res = vmm_is_page_mapped(addr);
    vmm_switch_page_directory(saved);
    return res;
}

int vmm_is_page_writable_for_process(struct process_t *proc, uint32_t addr)
{
    if (!proc || !proc->page_directory) return 0;
    page_directory_t *saved = g_current_dir;
    vmm_switch_page_directory((page_directory_t *)proc->page_directory);
    uint32_t phys = vmm_virtual_to_physical(addr);
    (void)phys;
    vmm_switch_page_directory(saved);
    return 1;
}

int vmm_alloc_page_on_demand(struct process_t *proc, uint32_t addr)
{
    if (!proc) return -1;
    uint32_t phys = vmm_alloc_pages(1);
    if (!phys) return -1;
    page_directory_t *saved = g_current_dir;
    vmm_switch_page_directory((page_directory_t *)proc->page_directory);
    int r = vmm_map_page(addr & PAGE_MASK, phys, VMM_FLAG_PRESENT | VMM_FLAG_RW | VMM_FLAG_USER);
    vmm_switch_page_directory(saved);
    return r == 0 ? 1 : -1;
}

int vmm_swap_in_page(struct process_t *proc, uint32_t addr)
{
    (void)proc; (void)addr;
    return 0;
}

void *vmm_clone_page_directory(void *page_directory)
{
    if (!page_directory) return NULL;
    page_directory_t *orig = (page_directory_t *)page_directory;
    page_directory_t *copy = vmm_create_page_directory();
    if (!copy) return NULL;
    /* shallow copy: just copy entries — page tables are shared for now */
    memcpy(copy, orig, sizeof(page_directory_t));
    return (void *)copy;
}

int vmm_share_page(struct process_t *src_proc, struct process_t *dst_proc, uint32_t addr)
{
    if (!src_proc || !dst_proc) return 0;
    uint32_t phys = 0;
    page_directory_t *saved = g_current_dir;
    vmm_switch_page_directory((page_directory_t *)src_proc->page_directory);
    phys = vmm_virtual_to_physical(addr);
    vmm_switch_page_directory((page_directory_t *)dst_proc->page_directory);
    vmm_map_page(addr, phys, VMM_FLAG_PRESENT | VMM_FLAG_RW | VMM_FLAG_USER);
    vmm_switch_page_directory(saved);
    return 1;
}

int vmm_set_page_protection(struct process_t *proc, uint32_t addr, int protection)
{
    if (!proc || !proc->page_directory) return 0;
    page_directory_t *saved = g_current_dir;
    vmm_switch_page_directory((page_directory_t *)proc->page_directory);
    int res = vmm_set_page_permissions(addr, protection);
    vmm_switch_page_directory(saved);
    return res;
}
