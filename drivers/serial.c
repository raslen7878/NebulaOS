/*
 *  NebulaOS Serial Console Driver (COM1)
 */

#include "../include/serial.h"
#include "../include/io.h"

#define COM1_PORT 0x3F8

static int g_serial_ready = 0;

static int serial_transmit_empty(void)
{
    return inb(COM1_PORT + 5) & 0x20;
}

int serial_has_input(void)
{
    if (!g_serial_ready) {
        return 0;
    }

    return inb(COM1_PORT + 5) & 0x01;
}

int serial_init(void)
{
    outb(0x00, COM1_PORT + 1);
    outb(0x80, COM1_PORT + 3);
    outb(0x03, COM1_PORT + 0);
    outb(0x00, COM1_PORT + 1);
    outb(0x03, COM1_PORT + 3);
    outb(0xC7, COM1_PORT + 2);
    outb(0x0B, COM1_PORT + 4);
    g_serial_ready = 1;
    return 0;
}

int serial_is_ready(void)
{
    return g_serial_ready;
}

void serial_putchar(char c)
{
    if (!g_serial_ready) {
        return;
    }

    if (c == '\n') {
        serial_putchar('\r');
    }

    while (!serial_transmit_empty()) {
    }

    outb((uint8_t)c, COM1_PORT);
}

void serial_write(const char *str)
{
    if (!str) {
        return;
    }

    while (*str) {
        serial_putchar(*str++);
    }
}

void serial_write_line(const char *str)
{
    serial_write(str);
    serial_putchar('\n');
}

void serial_write_hex(uint32_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    int shift;

    serial_write("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        serial_putchar(digits[(value >> shift) & 0xF]);
    }
}

void serial_write_dec(uint32_t value)
{
    char buffer[16];
    int index = 0;

    if (value == 0) {
        serial_putchar('0');
        return;
    }

    while (value > 0 && index < (int)sizeof(buffer)) {
        buffer[index++] = (char)('0' + (value % 10));
        value /= 10;
    }

    while (index > 0) {
        serial_putchar(buffer[--index]);
    }
}

int serial_getchar_nonblock(char *c)
{
    uint8_t value;

    if (!c || !serial_has_input()) {
        return 0;
    }

    value = inb(COM1_PORT);
    if (value == '\r') {
        value = '\n';
    }

    *c = (char)value;
    return 1;
}
