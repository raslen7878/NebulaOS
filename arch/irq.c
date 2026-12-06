/*
 *  NebulaOS IRQ Handler
 *
 *  المعالجة العامة للمقاطعات - تستدعى من irq_common_stub
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/io.h"
#include "../include/serial.h"

/* ============================================================
   registers pushed by pusha + segments
   ============================================================ */
typedef struct {
    uint32_t ds;                /* data segment */
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;  /* pusha */
    uint32_t int_no, err_code;  /* interrupt number + error code */
    uint32_t eip, cs, eflags, useresp, ss;  /* pushed by CPU */
} __attribute__((packed)) registers_t;

/* ============================================================
   External: PIC EOI
   ============================================================ */
extern void pic_send_eoi(uint8_t irq);

/* ============================================================
   IRQ Handler Pointers
   ============================================================ */
typedef void (*irq_handler_t)(registers_t *);
static irq_handler_t irq_routines[16] = {0};

/* ============================================================
   irq_register_handler - تسجيل معالجة IRQ
   ============================================================ */
void irq_register_handler(uint8_t irq, irq_handler_t handler)
{
    if (irq < 16)
        irq_routines[irq] = handler;
}

/* ============================================================
   irq_handler - المعالجة العامة (تستدعى من ASM)
   ============================================================ */
void irq_handler(registers_t *regs)
{
    uint8_t irq = regs->int_no - 32;

    /* استدعاء المعالجة المسجلة */
    if (irq_routines[irq] != 0)
        irq_routines[irq](regs);

    /* إرسال EOI إلى PIC */
    if (irq >= 16) {
        /* spurious interrupt */
        return;
    }
    pic_send_eoi(irq);
}

/* ============================================================
   Exception Handler
   ============================================================ */
static const char *exception_messages[] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Into Detected Overflow",
    "Out of Bounds",
    "Invalid Opcode",
    "No Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Bad TSS",
    "Segment Not Present",
    "Stack Fault",
    "General Protection Fault",
    "Page Fault",
    "Unknown Interrupt",
    "Coprocessor Fault",
    "Alignment Check",
    "Machine Check"
};

void exception_handler(registers_t *regs)
{
    serial_write("[exception] int=");
    serial_write_dec(regs->int_no);
    serial_write(" err=");
    serial_write_hex(regs->err_code);
    serial_write(" eip=");
    serial_write_hex(regs->eip);
    serial_write("\n");

    vgacon_clear();
    vgacon_set_cursor(2, 10);
    vgacon_print("========================================");
    vgacon_set_cursor(3, 10);
    vgacon_print("  *** CPU EXCEPTION DETECTED ***");
    vgacon_set_cursor(4, 10);
    vgacon_print("========================================");
    vgacon_set_cursor(6, 10);

    if (regs->int_no < 19)
        vgacon_print(exception_messages[regs->int_no]);
    else
        vgacon_print("Unknown Exception");

    vgacon_set_cursor(8, 10);
    vgacon_print("EIP: ");

    /* طباعة EIP بشكل بسيط */
    uint32_t eip = regs->eip;
    int i;
    for (i = 7; i >= 0; i--) {
        uint8_t nibble = (eip >> (i * 4)) & 0xF;
        vgacon_set_cursor(8, 15 + (7 - i));
        vgacon_putchar(nibble < 10 ? nibble + '0' : nibble - 10 + 'A');
    }

    vgacon_set_cursor(10, 10);
    vgacon_print("System halted.");

    /* halt */
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
