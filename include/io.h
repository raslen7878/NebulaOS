/*
 *  NebulaOS I/O Port Access
 *
 *  مستخرج من linux/include/asm/io.h
 *  يوفر وصول مباشر لمنافذ I/O بـ x86
 */

#ifndef NEBULA_IO_H
#define NEBULA_IO_H

#include "types.h"

/* ============================================================
   Port I/O (مستخرج من asm/io.h)
   ============================================================ */

static inline uint8_t inb(uint16_t port)
{
    uint8_t val;
    __asm__ volatile("inb %w1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline uint16_t inw(uint16_t port)
{
    uint16_t val;
    __asm__ volatile("inw %w1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline uint32_t inl(uint16_t port)
{
    uint32_t val;
    __asm__ volatile("inl %w1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outb(uint8_t val, uint16_t port)
{
    __asm__ volatile("outb %b0, %w1" : : "a"(val), "Nd"(port));
}

static inline void outw(uint16_t val, uint16_t port)
{
    __asm__ volatile("outw %w0, %w1" : : "a"(val), "Nd"(port));
}

static inline void outl(uint32_t val, uint16_t port)
{
    __asm__ volatile("outl %0, %w1" : : "a"(val), "Nd"(port));
}

/* إبطاء بسيط بعد I/O (من io.h - outb_p) */
static inline void outb_p(uint8_t val, uint16_t port)
{
    outb(val, port);
    __asm__ volatile("jmp 1f\n1:\n");
}

/* ============================================================
   Memory I/O
   ============================================================ */

static inline void writel(uint32_t val, volatile void *addr)
{
    *(volatile uint32_t *)addr = val;
}

static inline uint32_t readl(const volatile void *addr)
{
    return *(volatile uint32_t *)addr;
}

static inline void writew(uint16_t val, volatile void *addr)
{
    *(volatile uint16_t *)addr = val;
}

static inline uint16_t readw(const volatile void *addr)
{
    return *(volatile uint16_t *)addr;
}

#endif /* NEBULA_IO_H */
