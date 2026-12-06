/*
 *  NebulaOS Keyboard Driver
 *
 *  مستخرج من linux/drivers/input/keyboard/atkbd.c + linux/drivers/tty/keyboard.c
 *  يتعامل مع IRQ1 ومنافذ 0x60/0x61 للوحة المفاتيح
 */

#include "../include/keyboard.h"
#include "../include/io.h"
#include "../include/vt.h"
#include "../include/types.h"
#include "../include/device_manager.h"
#include "../include/string.h"

/* ============================================================
   Hardware Constants (من atkbd.c)
   ============================================================ */
#define KBD_DATA_REG    0x60    /* منفذ بيانات لوحة المفاتيح */
#define KBD_STATUS_REG  0x64    /* منفذ حالة لوحة المفاتيح */
#define KBD_CMD_REG     0x64    /* منفذ أوامر المتحكم */

#define KBD_STATUS_OUT_BUF_FULL   0x01  /* buffer جاهز للقراءة */
#define KBD_STATUS_IN_BUF_FULL    0x02  /* buffer مشغول */

/* ============================================================
   Scan Code to ASCII conversion table
   (مستخرج من atkbd.c - atkbd_set0_keycodes)
   ============================================================ */
static unsigned char scancode_to_ascii[256] = {
    0,    /* 0x00 */
    0,    /* 0x01 ESC */
    '1',  /* 0x02 */
    '2',  /* 0x03 */
    '3',  /* 0x04 */
    '4',  /* 0x05 */
    '5',  /* 0x06 */
    '6',  /* 0x07 */
    '7',  /* 0x08 */
    '8',  /* 0x09 */
    '9',  /* 0x0A */
    '0',  /* 0x0B */
    '-',  /* 0x0C */
    '=',  /* 0x0D */
    '\b', /* 0x0E Backspace */
    '\t', /* 0x0F Tab */
    'q',  /* 0x10 */
    'w',  /* 0x11 */
    'e',  /* 0x12 */
    'r',  /* 0x13 */
    't',  /* 0x14 */
    'y',  /* 0x15 */
    'u',  /* 0x16 */
    'i',  /* 0x17 */
    'o',  /* 0x18 */
    'p',  /* 0x19 */
    '[',  /* 0x1A */
    ']',  /* 0x1B */
    '\n', /* 0x1C Enter */
    0,    /* 0x1D LCtrl */
    'a',  /* 0x1E */
    's',  /* 0x1F */
    'd',  /* 0x20 */
    'f',  /* 0x21 */
    'g',  /* 0x22 */
    'h',  /* 0x23 */
    'j',  /* 0x24 */
    'k',  /* 0x25 */
    'l',  /* 0x26 */
    ';',  /* 0x27 */
    '\'', /* 0x28 */
    '`',  /* 0x29 */
    0,    /* 0x2A LShift */
    '\\', /* 0x2B */
    'z',  /* 0x2C */
    'x',  /* 0x2D */
    'c',  /* 0x2E */
    'v',  /* 0x2F */
    'b',  /* 0x30 */
    'n',  /* 0x31 */
    'm',  /* 0x32 */
    ',',  /* 0x33 */
    '.',  /* 0x34 */
    '/',  /* 0x35 */
    0,    /* 0x36 RShift */
    0,    /* 0x37 */
    0,    /* 0x38 Alt */
    ' ',  /* 0x39 Space */
};

/* ============================================================
   Keyboard State (من keyboard.c)
   ============================================================ */
static bool shift_pressed = false;
static bool ctrl_pressed = false;
static bool caps_lock = false;
static char g_kbd_buffer[128];
static uint32_t g_kbd_head = 0;
static uint32_t g_kbd_tail = 0;

static void kbd_buffer_push(char c)
{
    uint32_t next = (g_kbd_head + 1) % sizeof(g_kbd_buffer);

    if (next == g_kbd_tail) {
        g_kbd_tail = (g_kbd_tail + 1) % sizeof(g_kbd_buffer);
    }

    g_kbd_buffer[g_kbd_head] = c;
    g_kbd_head = next;
}

static char apply_shift_symbol(char c)
{
    switch (c) {
        case '1': return '!';
        case '2': return '@';
        case '3': return '#';
        case '4': return '$';
        case '5': return '%';
        case '6': return '^';
        case '7': return '&';
        case '8': return '*';
        case '9': return '(';
        case '0': return ')';
        case '-': return '_';
        case '=': return '+';
        case '[': return '{';
        case ']': return '}';
        case ';': return ':';
        case '\'': return '"';
        case ',': return '<';
        case '.': return '>';
        case '/': return '?';
        case '\\': return '|';
        case '`': return '~';
        default: return c;
    }
}

/* ============================================================
   kbd_handle_scancode - معالجة scan code
   (مستخرج من keyboard.c - kbd_event)
   ============================================================ */
static bool release = false;

int kbd_handle_scancode(uint8_t scancode)
{
    char c;

    /* هل هذا release code؟ */
    if (scancode == 0xF0) {
        release = true;
        return 0;
    }

    /* هل هذا key release؟ */
    if (release) {
        release = false;

        /* تحديث حالة modifiers */
        if (scancode == 0x1D) ctrl_pressed = false;
        if (scancode == 0x2A || scancode == 0x36) shift_pressed = false;
        return 0;
    }

    /* key press - تحويل scancode إلى حرف */
    if (scancode > 0x39)
        return 0;

    c = (char)scancode_to_ascii[scancode];
    if (c == 0) {
        /* modifier keys */
        if (scancode == 0x1D) { ctrl_pressed = true; return 0; }
        if (scancode == 0x2A || scancode == 0x36) { shift_pressed = true; return 0; }
        if (scancode == 0x3A) { caps_lock = !caps_lock; return 0; }
        return 0;
    }

    /* تطبيق Ctrl */
    if (ctrl_pressed && c >= 'a' && c <= 'z') {
        c = c - 'a' + 1;
    }

    if (c >= 'a' && c <= 'z') {
        if (shift_pressed ^ caps_lock) {
            c = c - 'a' + 'A';
        }
    } else if (shift_pressed) {
        c = apply_shift_symbol(c);
    }

    kbd_buffer_push(c);

    return 0;
}

/* Forward declarations for device operations */
int kb_dev_open(struct device *dev);
int kb_dev_close(struct device *dev);
int kb_dev_read(struct device *dev, void *buffer, size_t size);
int kb_dev_write(struct device *dev, const void *buffer, size_t size);
int kb_dev_ioctl(struct device *dev, int cmd, void *arg);


/* ============================================================
   kbd_init - تهيئة لوحة المفاتيح
   (مستخرج من atkbd.c - atkbd_init)
   ============================================================ */
int kbd_init(void)
{
    shift_pressed = false;
    ctrl_pressed = false;
    caps_lock = false;
    release = false;
    g_kbd_head = 0;
    g_kbd_tail = 0;

    /* Register keyboard character device for userspace reads */
    device_manager_register_char_device("keyboard", 13, 0);

    static device_operations_t kb_ops;
    kb_ops.open = kb_dev_open;
    kb_ops.close = kb_dev_close;
    kb_ops.read = kb_dev_read;
    kb_ops.write = kb_dev_write;
    kb_ops.ioctl = kb_dev_ioctl;
    device_manager_set_operations("keyboard", &kb_ops);

    return 0;
}

/* Simple device ops for keyboard */
int kb_dev_open(struct device *dev)
{
    (void)dev;
    return 0;
}

int kb_dev_close(struct device *dev)
{
    (void)dev;
    return 0;
}

int kb_dev_read(struct device *dev, void *buffer, size_t size)
{
    (void)dev;
    if (!buffer || size == 0)
        return 0;

    /* Read up to size bytes from internal keyboard ring buffer */
    int copied = 0;
    char ch;
    while ((size_t)copied < size && kbd_getchar_nonblock(&ch)) {
        ((char*)buffer)[copied++] = ch;
    }
    return copied;
}

int kb_dev_write(struct device *dev, const void *buffer, size_t size)
{
    (void)dev; (void)buffer; (void)size;
    return -1;
}

int kb_dev_ioctl(struct device *dev, int cmd, void *arg)
{
    (void)dev; (void)cmd; (void)arg;
    return -1;
}

int kbd_getchar_nonblock(char *out_char)
{
    if (!out_char || g_kbd_head == g_kbd_tail) {
        return 0;
    }

    *out_char = g_kbd_buffer[g_kbd_tail];
    g_kbd_tail = (g_kbd_tail + 1) % sizeof(g_kbd_buffer);
    return 1;
}

/* ============================================================
   IRQ1 Handler (تستدعى من interrupt handler)
   ============================================================ */
void keyboard_irq_handler(void *ignored)
{
    (void)ignored;

    if (inb(KBD_STATUS_REG) & KBD_STATUS_OUT_BUF_FULL) {
        uint8_t scancode = inb(KBD_DATA_REG);
        kbd_handle_scancode(scancode);
    }
}
