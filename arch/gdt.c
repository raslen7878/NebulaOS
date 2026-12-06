/* NebulaOS x86 Global Descriptor Table setup. */

#include "../include/types.h"

typedef struct {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed)) gdt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) gdt_ptr_t;

extern void gdt_flush(gdt_ptr_t *ptr);

static gdt_entry_t g_gdt[5];
static gdt_ptr_t g_gdt_ptr;

static void gdt_set_entry(int index, uint32_t base, uint32_t limit,
                          uint8_t access, uint8_t granularity)
{
    g_gdt[index].base_low = (uint16_t)(base & 0xFFFF);
    g_gdt[index].base_middle = (uint8_t)((base >> 16) & 0xFF);
    g_gdt[index].base_high = (uint8_t)((base >> 24) & 0xFF);
    g_gdt[index].limit_low = (uint16_t)(limit & 0xFFFF);
    g_gdt[index].granularity = (uint8_t)(((limit >> 16) & 0x0F) | (granularity & 0xF0));
    g_gdt[index].access = access;
}

void gdt_init(void)
{
    g_gdt_ptr.limit = (uint16_t)(sizeof(g_gdt) - 1);
    g_gdt_ptr.base = (uint32_t)g_gdt;

    gdt_set_entry(0, 0, 0, 0, 0);
    gdt_set_entry(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);
    gdt_set_entry(2, 0, 0xFFFFFFFF, 0x92, 0xCF);
    gdt_set_entry(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);
    gdt_set_entry(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);

    gdt_flush(&g_gdt_ptr);
}
