/*
 *  NebulaOS VGA Console Driver
 *
 *  مستخرج من linux/drivers/video/vgacon.c مع تبسيط هائل لنظام حقيقي
 *  يتعامل مباشرة مع ذاكرة VGA 0xB8000 ومنافذ VGA I/O
 */

#include "../include/vgacon.h"
#include "../include/io.h"
#include "../include/serial.h"
#include "../include/types.h"
#include "../include/string.h"

/* ============================================================
   VGA Hardware Constants (من vgacon.c)
   ============================================================ */
#define VGA_CRT_IC      0x3D4   /* CRT Controller Index (color) */
#define VGA_CRT_DC      0x3D5   /* CRT Controller Data (color) */
#define VGA_CRT_IM      0x3B4   /* CRT Controller Index (mono) */
#define VGA_CRT_DM      0x3B5   /* CRT Controller Data (mono) */

#define VGA_MEM_COLOR   0xB8000
#define VGA_MEM_MONO    0xB0000

#define VGA_WIDTH       80
#define VGA_HEIGHT      25
#define VGA_SIZE        (VGA_WIDTH * VGA_HEIGHT)

/* VGA Attribute: 4 bits BG + 4 bits FG */
#define ATTR(fg, bg)    (((bg) << 4) | (fg))

/* ============================================================
   VGA Lock (مستخرج من vgacon.c - vga_lock)
   ============================================================ */
static volatile int vga_lock = 0;

static inline void vga_lock_io(void)
{
    while (__sync_lock_test_and_set(&vga_lock, 1))
        ;  /* spin lock بسيط */
}

static inline void vga_unlock_io(void)
{
    __sync_lock_release(&vga_lock);
}

/* ============================================================
   Internal State (مستخرج من vgacon.c)
   ============================================================ */
static unsigned long  vga_vram_base;
static unsigned int   vga_video_num_columns;
static unsigned int   vga_video_num_lines;
static bool           vga_can_do_color;
static unsigned char  vga_video_type;  /* VIDEO_TYPE_VGAC, VIDEO_TYPE_MDA, etc */

/* موقع المؤشر الحالي */
static int cursor_row = 0;
static int cursor_col = 0;
static bool serial_mirror_enabled = false;

/* ============================================================
   VGA I/O Functions (مستخرج من vgacon.c - write_vga)
   ============================================================ */

static inline void vga_write_crt(unsigned char reg, unsigned char val)
{
    vga_lock_io();
    outb(reg, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_IC : VGA_CRT_IM);
    outb(val, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_DC : VGA_CRT_DM);
    vga_unlock_io();
}

static inline unsigned char vga_read_crt(unsigned char reg)
{
    unsigned char val;
    vga_lock_io();
    outb(reg, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_IC : VGA_CRT_IM);
    val = inb(vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_DC : VGA_CRT_DM);
    vga_unlock_io();
    return val;
}

/* ============================================================
   vgacon_init (مستخرج من vgacon_startup + vgacon_init)
   ============================================================ */
int vgacon_init(void)
{
    /* افتراضياً: شاشة VGA ملونة */
    vga_vram_base = VGA_MEM_COLOR;
    vga_video_type = VIDEO_TYPE_VGAC;
    vga_video_num_columns = VGA_WIDTH;
    vga_video_num_lines = VGA_HEIGHT;
    vga_can_do_color = true;

    /* مسح VGA memory (من vgacon_switch) */
    volatile unsigned short *vga = (volatile unsigned short *)vga_vram_base;
    int i;
    for (i = 0; i < VGA_SIZE; i++) {
        vga[i] = ' ' | (ATTR(LIGHT_GRAY, BLACK) << 8);
    }

    /* إخفاء المؤشر مبدئياً */
    vgacon_set_cursor(0, 0);
    serial_mirror_enabled = serial_is_ready();

    return 0;
}

/* ============================================================
   vgacon_set_cursor (مستخرج من vgacon_cursor + vgacon_set_cursor_size)
   ============================================================ */
int vgacon_set_cursor(int row, int col)
{
    unsigned short pos = row * VGA_WIDTH + col;

    cursor_row = row;
    cursor_col = col;

    if (vga_video_type >= VIDEO_TYPE_VGAC) {
        vga_lock_io();
        /* Set cursor position - high byte */
        outb(14, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_IC : VGA_CRT_IM);
        outb((pos >> 8) & 0xFF, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_DC : VGA_CRT_DM);
        /* Set cursor position - low byte */
        outb(15, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_IC : VGA_CRT_IM);
        outb(pos & 0xFF, vga_video_type == VIDEO_TYPE_VGAC ? VGA_CRT_DC : VGA_CRT_DM);
        vga_unlock_io();
    }

    return 0;
}

/* ============================================================
   vgacon_scroll (مستخرج من vgacon_scrolldelta)
   ============================================================ */
int vgacon_scroll(int lines)
{
    volatile unsigned short *vga = (volatile unsigned short *)vga_vram_base;

    if (lines <= 0)
        return 0;

    if (lines >= VGA_HEIGHT) {
        /* مسح كامل الشاشة */
        int i;
        for (i = 0; i < VGA_SIZE; i++)
            vga[i] = ' ' | (ATTR(LIGHT_GRAY, BLACK) << 8);
    } else {
        /* تمرير لأعلى */
        int rows_to_copy = VGA_HEIGHT - lines;
        int i;

        /* نسخ الأسطر لأعلى */
        for (i = 0; i < rows_to_copy; i++) {
            int src = (i + lines) * VGA_WIDTH;
            int dst = i * VGA_WIDTH;
            int j;
            for (j = 0; j < VGA_WIDTH; j++) {
                vga[dst + j] = vga[src + j];
            }
        }

        /* مسح الأسطر السفلية */
        int start_row = rows_to_copy;
        for (i = start_row * VGA_WIDTH; i < VGA_SIZE; i++) {
            vga[i] = ' ' | (ATTR(LIGHT_GRAY, BLACK) << 8);
        }
    }

    return 0;
}

/* ============================================================
   vgacon_putchar (مستخرج من vt.c - do_con_trol + do_con_write)
   ============================================================ */
/* ============================================================
   Output capture: while active, vgacon_putchar() stores characters in a
   buffer instead of drawing them (used by the shell for "cmd > file").
   ============================================================ */
static char *capture_buf = 0;
static int capture_size = 0;
static int capture_len = 0;

void vgacon_capture_begin(char *buf, int size)
{
    capture_buf = buf;
    capture_size = size;
    capture_len = 0;
    if (buf && size > 0)
        buf[0] = '\0';
}

int vgacon_capture_end(void)
{
    int len = capture_len;
    capture_buf = 0;
    capture_size = 0;
    capture_len = 0;
    return len;
}

int vgacon_putchar(char c)
{
    volatile unsigned short *vga = (volatile unsigned short *)vga_vram_base;
    unsigned short cell;

    if (capture_buf) {
        if (capture_len < capture_size - 1) {
            capture_buf[capture_len++] = c;
            capture_buf[capture_len] = '\0';
        }
        return c;
    }

    if (serial_mirror_enabled && serial_is_ready()) {
        serial_putchar(c);
    }

    switch (c) {
    case '\n':
        cursor_row++;
        cursor_col = 0;
        break;

    case '\r':
        cursor_col = 0;
        break;

    case '\t':
        cursor_col = (cursor_col + 8) & ~7;
        if (cursor_col >= VGA_WIDTH) {
            cursor_col = 0;
            cursor_row++;
        }
        break;

    case '\b':
        if (cursor_col > 0)
            cursor_col--;
        else if (cursor_row > 0) {
            cursor_row--;
            cursor_col = VGA_WIDTH - 1;
        }
        break;

    default:
        /* حرف عادي */
        cell = (unsigned char)c | (ATTR(LIGHT_GRAY, BLACK) << 8);
        vga[cursor_row * VGA_WIDTH + cursor_col] = cell;
        cursor_col++;

        if (cursor_col >= VGA_WIDTH) {
            cursor_col = 0;
            cursor_row++;
        }
        break;
    }

    /* تمرير إذا تجاوزنا الشاشة */
    if (cursor_row >= VGA_HEIGHT) {
        vgacon_scroll(1);
        cursor_row = VGA_HEIGHT - 1;
    }

    /* تحديث المؤشر */
    vgacon_set_cursor(cursor_row, cursor_col);

    return c;
}

/* ============================================================
   vgacon_write (مستخرج من tty_io.c - tty_write)
   ============================================================ */
int vgacon_write(const char *buf, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        vgacon_putchar(buf[i]);
    }
    return count;
}

/* ============================================================
   vgacon_print (مستخرج من tty_io.c - tty_write)
   ============================================================ */
int vgacon_print(const char *str)
{
    int len = 0;
    const char *p = str;
    while (*p++) len++;

    return vgacon_write(str, len);
}

/* ============================================================
   vgacon_clear (من vgacon_blank - VESA_NO_BLANKING)
   ============================================================ */
int vgacon_clear(void)
{
    volatile unsigned short *vga = (volatile unsigned short *)vga_vram_base;
    int i;

    for (i = 0; i < VGA_SIZE; i++)
        vga[i] = ' ' | (ATTR(LIGHT_GRAY, BLACK) << 8);

    cursor_row = 0;
    cursor_col = 0;
    vgacon_set_cursor(0, 0);

    if (serial_mirror_enabled && serial_is_ready()) {
        serial_write("\n---- screen cleared ----\n");
    }

    return 0;
}

void vgacon_print_int(int num)
{
    char buffer[16];
    int index = 0;
    unsigned int value;

    if (num == 0) {
        vgacon_putchar('0');
        return;
    }

    if (num < 0) {
        vgacon_putchar('-');
        value = (unsigned int)(-num);
    } else {
        value = (unsigned int)num;
    }

    while (value > 0 && index < (int)sizeof(buffer)) {
        buffer[index++] = (char)('0' + (value % 10));
        value /= 10;
    }

    while (index > 0) {
        vgacon_putchar(buffer[--index]);
    }
}

void vgacon_print_hex(uint32_t num)
{
    int shift;
    const char *digits = "0123456789ABCDEF";

    for (shift = 28; shift >= 0; shift -= 4) {
        vgacon_putchar(digits[(num >> shift) & 0xF]);
    }
}

void vgacon_print_hex_byte(uint8_t num)
{
    const char *digits = "0123456789ABCDEF";
    vgacon_putchar(digits[(num >> 4) & 0xF]);
    vgacon_putchar(digits[num & 0xF]);
}

/* ============================================================
   vgacon_blank (مستخرج من vgacon_blank)
   ============================================================ */
int vgacon_blank(int blank)
{
    if (blank) {
        vgacon_clear();
        /* إطفاء المؤشر */
        vga_write_crt(0x0A, 0x20);  /* Cursor start: hidden */
        vga_write_crt(0x0B, 0x20);  /* Cursor end: hidden */
    } else {
        /* إعادة تشغيل المؤشر */
        vga_write_crt(0x0A, 0x0D);  /* Cursor start */
        vga_write_crt(0x0B, 0x0E);  /* Cursor end */
    }

    return 0;
}

/* ============================================================
   Aliases لـ pixel_lock و troll_screen
   ============================================================ */

/* vga_write_char(char, row, col, fg, bg) */
void vga_write_char(char c, int row, int col, int fg, int bg)
{
    vgacon_set_cursor(row, col);
    /* في الواقع نحتاج كتابة attribute مباشرة */
    vgacon_putchar(c);
    (void)fg;
    (void)bg;
}

/* vga_write_string(str, row, col, fg, bg) */
void vga_write_string(const char *str, int row, int col, int fg, int bg)
{
    vgacon_set_cursor(row, col);
    vgacon_print(str);
    (void)fg;
    (void)bg;
}

/* vga_clear_screen() */
void vga_clear_screen(void)
{
    vgacon_clear();
}
