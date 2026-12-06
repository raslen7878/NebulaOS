/*
 *  NebulaOS GDT + IDT + IRQ Assembly Stubs
 *
 *  إدارة المقاطعات وجداول الوصف
 */

.global gdt_flush
.global idt_load
.global irq_handler_0
.global irq_handler_1
.global irq_handler_32

/* ============================================================
   GDT Flush (من x86 specification)
   ============================================================ */
gdt_flush:
    mov 4(%esp), %eax     /* pointer to GDT pointer */
    lgdt (%eax)           /* load GDT */

    /* reload segment registers */
    mov $0x10, %ax        /* data segment selector (index 2 * 8) */
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    /* far jump to reload CS */
    ljmp $0x08, $.flush_cs
.flush_cs:
    ret

/* ============================================================
   IDT Load
   ============================================================ */
idt_load:
    mov 4(%esp), %eax
    lidt (%eax)
    ret

/* ============================================================
   IRQ Handler Stubs
   ============================================================ */

/* IRQ0 - PIT Timer */
irq_handler_0:
    push $0               /* error code */
    push $32              /* IRQ number (0 + 32) */
    jmp irq_common_stub

/* IRQ1 - Keyboard */
irq_handler_1:
    push $0
    push $33
    jmp irq_common_stub

/* IRQ32 - System call (placeholder) */
irq_handler_32:
    push $0
    push $64
    jmp irq_common_stub

/* ============================================================
   Common IRQ Stub
   ============================================================ */
irq_common_stub:
    pusha                 /* push all general registers */

    mov %ds, %ax
    push %eax             /* save segment registers */

    mov $0x10, %ax        /* kernel data segment */
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    push %esp             /* pass esp_t* to C handler */
    call irq_handler      /* call C handler */
    add $4, %esp          /* clean up argument */

    pop %eax              /* restore segments */
    mov %eax, %ds
    mov %eax, %es
    mov %eax, %fs
    mov %eax, %gs
    mov %eax, %ss

    popa                  /* restore registers */
    add $8, %esp          /* clean up error code + irq num */

    iret                  /* return from interrupt */
