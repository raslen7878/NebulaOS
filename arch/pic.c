/*
 *  NebulaOS PIC - 8259A Programmable Interrupt Controller
 *
 *  إعادة توجيه IRQs من 0-15 إلى 0x20-0x2F
 *  لتتجنب التعارض مع CPU exceptions (0-31)
 */

#include "../include/types.h"
#include "../include/io.h"

/* ============================================================
   PIC Ports (من 8259A datasheet)
   ============================================================ */
#define PIC1_CMD    0x20
#define PIC1_DATA   0x21
#define PIC2_CMD    0xA0
#define PIC2_DATA   0xA1

/* ICW4 mode */
#define ICW4_8086   0x01

/* ============================================================
   pic_remap - إعادة توجيه IRQs
   (من OSDev wiki - PIC remapping)
   ============================================================ */
void pic_remap(void)
{
    /* ICW1: Initialization command + cascaded mode + ICW4 needed */
    outb(0x11, PIC1_CMD);
    outb(0x11, PIC2_CMD);

    /* ICW2: Vector offsets */
    outb(0x20, PIC1_DATA);   /* IRQ0-7 → 0x20-0x27 */
    outb(0x28, PIC2_DATA);   /* IRQ8-15 → 0x28-0x2F */

    /* ICW3: Tell Master PIC about slave at IRQ2 */
    outb(0x04, PIC1_DATA);
    /* ICW3: Tell Slave PIC its cascade identity */
    outb(0x02, PIC2_DATA);

    /* ICW4: 8086 mode */
    outb(ICW4_8086, PIC1_DATA);
    outb(ICW4_8086, PIC2_DATA);

    /* Mask all IRQs initially */
    outb(0xFF, PIC1_DATA);
    outb(0xFF, PIC2_DATA);
}

/* ============================================================
   pic_enable_irq - تفعيل IRQ معين
   ============================================================ */
void pic_enable_irq(uint8_t irq)
{
    uint16_t port;

    if (irq < 8)
        port = PIC1_DATA;
    else {
        port = PIC2_DATA;
        irq -= 8;
    }

    uint8_t mask = inb(port);
    outb(mask & ~(1 << irq), port);
}

/* ============================================================
   pic_send_eoi - إرسال End Of Interrupt
   ============================================================ */
void pic_send_eoi(uint8_t irq)
{
    if (irq >= 8)
        outb(0x20, PIC2_CMD);   /* EOI to slave */
    outb(0x20, PIC1_CMD);       /* EOI to master */
}

/* ============================================================
   pic_init - تهيئة PIC
   ============================================================ */
void pic_init(void)
{
    pic_remap();
}
