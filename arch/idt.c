/* NebulaOS x86 Interrupt Descriptor Table setup. */

#include "../include/types.h"

typedef struct {
    uint16_t base_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t flags;
    uint16_t base_high;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) idt_ptr_t;

extern void idt_load(idt_ptr_t *ptr);
extern void irq_handler_0(void);
extern void irq_handler_1(void);

static idt_entry_t g_idt[256];
static idt_ptr_t g_idt_ptr;

static void idt_set_gate(uint8_t vector, uint32_t handler, uint16_t selector, uint8_t flags)
{
    g_idt[vector].base_low = (uint16_t)(handler & 0xFFFF);
    g_idt[vector].base_high = (uint16_t)((handler >> 16) & 0xFFFF);
    g_idt[vector].selector = selector;
    g_idt[vector].zero = 0;
    g_idt[vector].flags = flags;
}

void idt_init(void)
{
    int index;

    for (index = 0; index < 256; index++) {
        idt_set_gate((uint8_t)index, 0, 0, 0);
    }

    idt_set_gate(32, (uint32_t)irq_handler_0, 0x08, 0x8E);
    idt_set_gate(33, (uint32_t)irq_handler_1, 0x08, 0x8E);

    g_idt_ptr.limit = (uint16_t)(sizeof(g_idt) - 1);
    g_idt_ptr.base = (uint32_t)g_idt;
    idt_load(&g_idt_ptr);
}
