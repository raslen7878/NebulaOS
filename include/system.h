/*
 *  NebulaOS System Headers
 *
 *  واجهات النواة الجديدة
 */

#ifndef NEBULA_SYSTEM_H
#define NEBULA_SYSTEM_H

#include "types.h"
#include "io.h"
#include "serial.h"

/* ============================================================
   GDT
   ============================================================ */
void gdt_init(void);

/* ============================================================
   IDT
   ============================================================ */
void idt_init(void);

/* ============================================================
   PIC
   ============================================================ */
void pic_init(void);
void pic_enable_irq(uint8_t irq);
void pic_send_eoi(uint8_t irq);

/* ============================================================
   IRQ
   ============================================================ */
typedef void (*irq_handler_t)(void *);
void irq_register_handler(uint8_t irq, irq_handler_t handler);
void irq_handler(void *regs);

/* ============================================================
   Timer
   ============================================================ */
typedef void (*timer_callback_t)(uint32_t);
void timer_init(void);
void timer_handler(void *ignored);
void timer_register_callback(timer_callback_t cb);
uint32_t timer_get_ticks(void);
uint32_t timer_get_seconds(void);

/* ============================================================
   PIT Driver
   ============================================================ */
int pit_init(uint32_t hz);
void pit_reset(void);
uint32_t pit_get_ticks(void);
uint32_t pit_get_seconds(void);
bool pit_is_initialized(void);
void pit_register_callback(void (*callback)(uint32_t));
void pit_irq_handler(void *ignored);

/* ============================================================
   Memory
   ============================================================ */
void memory_init(void);
void *kmalloc(uint32_t size);
void kfree(void *ptr);
void *kcalloc(uint32_t count, uint32_t size);
void *krealloc(void *ptr, uint32_t new_size);
void memory_get_usage(uint32_t *alloc, uint32_t *free, uint32_t *heap_size);

/* ============================================================
   Keyboard
   ============================================================ */
int kbd_init(void);
int kbd_handle_scancode(uint8_t scancode);
void keyboard_irq_handler(void *ignored);

/* ============================================================
   Syscalls
   ============================================================ */
#include "sys/syscall.h"

/* ============================================================
   Scheduler
   ============================================================ */
#include "sched/scheduler.h"

/* ============================================================
   ELF Loader
   ============================================================ */
#include "loader/elf.h"

#endif /* NEBULA_SYSTEM_H */
