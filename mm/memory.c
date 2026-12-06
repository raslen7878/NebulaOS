/* NebulaOS early kernel heap. */

#include "../include/types.h"
#include "../include/string.h"

#define KERNEL_HEAP_SIZE (8 * 1024 * 1024)
#define HEAP_ALIGNMENT 16

static uint8_t g_kernel_heap[KERNEL_HEAP_SIZE];
static uint32_t g_heap_offset;
static uint32_t g_total_alloc;
static uint32_t g_total_free;
static uint32_t g_heap_size;

static uint32_t align_size(uint32_t size)
{
    return (size + HEAP_ALIGNMENT - 1) & ~(HEAP_ALIGNMENT - 1);
}

void memory_init(void)
{
    g_heap_offset = 0;
    g_total_alloc = 0;
    g_total_free = KERNEL_HEAP_SIZE;
    g_heap_size = KERNEL_HEAP_SIZE;
    memset(g_kernel_heap, 0, sizeof(g_kernel_heap));
}

void *kmalloc(uint32_t size)
{
    uint32_t aligned_size;
    void *result;

    if (size == 0) {
        return 0;
    }

    aligned_size = align_size(size);
    if (aligned_size > g_heap_size - g_heap_offset) {
        return 0;
    }

    result = &g_kernel_heap[g_heap_offset];
    g_heap_offset += aligned_size;
    g_total_alloc += aligned_size;
    g_total_free = g_heap_size - g_heap_offset;
    return result;
}

void kfree(void *ptr)
{
    (void)ptr;
}

void *kcalloc(uint32_t count, uint32_t size)
{
    uint32_t total_size = count * size;
    void *ptr;

    if (count != 0 && total_size / count != size) {
        return 0;
    }

    ptr = kmalloc(total_size);
    if (ptr) {
        memset(ptr, 0, total_size);
    }
    return ptr;
}

void *krealloc(void *ptr, uint32_t new_size)
{
    void *new_ptr;

    if (!ptr) {
        return kmalloc(new_size);
    }

    new_ptr = kmalloc(new_size);
    if (new_ptr && new_size > 0) {
        memcpy(new_ptr, ptr, new_size);
    }
    return new_ptr;
}

void memory_get_usage(uint32_t *allocated, uint32_t *free_bytes, uint32_t *heap_size)
{
    if (allocated) {
        *allocated = g_total_alloc;
    }
    if (free_bytes) {
        *free_bytes = g_total_free;
    }
    if (heap_size) {
        *heap_size = g_heap_size;
    }
}
