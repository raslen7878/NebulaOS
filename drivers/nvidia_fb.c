#include <stdint.h>
#include "../include/types.h"
#include "../include/io.h"
#include "../include/vgacon.h"
#include "../include/nvidia_fb.h"
#include "../include/device_manager.h"
#include "../include/string.h"

/* Forward declarations for framebuffer device ops */
int fb_dev_open(struct device *dev);
int fb_dev_close(struct device *dev);
int fb_dev_read(struct device *dev, void *buffer, size_t size);
int fb_dev_write(struct device *dev, const void *buffer, size_t size);
int fb_dev_ioctl(struct device *dev, int cmd, void *arg);

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

#define PCI_VENDOR_ID      0x00
#define PCI_DEVICE_ID      0x02
#define PCI_COMMAND        0x04
#define PCI_BAR0           0x10
#define PCI_BAR1           0x14
#define PCI_BAR2           0x18
#define PCI_BAR3           0x1C
#define PCI_BAR4           0x20
#define PCI_BAR5           0x24

#define PCI_COMMAND_MEMORY 0x0002
#define PCI_COMMAND_MASTER 0x0004

#define NVIDIA_VENDOR_ID   0x10de
#define NVIDIA_G210_ID     0x0a60

#define FB_WIDTH  1024u
#define FB_HEIGHT 768u
#define FB_BPP    32u
#define FB_PITCH  (FB_WIDTH * 4u)

#define FB_COLOR_BLACK   0x00000000u
#define FB_COLOR_RED     0x00FF0000u
#define FB_COLOR_GREEN   0x0000FF00u
#define FB_COLOR_BLUE    0x000000FFu
#define FB_COLOR_WHITE   0x00FFFFFFu

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t bpp;
    uintptr_t base;
} nvidia_fb_t;

static nvidia_fb_t g_fb = { 0 };
static uint8_t *g_backbuf = NULL;
static uint8_t *g_drawbuf = NULL; /* points to backbuf when available, else physical */

static uint32_t pci_read_config32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    uint32_t address = 0x80000000u
        | ((uint32_t)bus << 16)
        | ((uint32_t)slot << 11)
        | ((uint32_t)func << 8)
        | ((uint32_t)offset & 0xFC);

    outl(address, PCI_CONFIG_ADDRESS);
    return inl(PCI_CONFIG_DATA);
}

static void pci_write_config32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint32_t value)
{
    uint32_t address = 0x80000000u
        | ((uint32_t)bus << 16)
        | ((uint32_t)slot << 11)
        | ((uint32_t)func << 8)
        | ((uint32_t)offset & 0xFC);

    outl(address, PCI_CONFIG_ADDRESS);
    outl(value, PCI_CONFIG_DATA);
}

static bool pci_find_device(uint16_t vendor_id, uint16_t device_id,
                           uint8_t *bus_out, uint8_t *slot_out, uint8_t *func_out)
{
    for (uint16_t bus = 0; bus < 256; bus++) {
        for (uint8_t slot = 0; slot < 32; slot++) {
            for (uint8_t func = 0; func < 8; func++) {
                uint32_t v = pci_read_config32(bus, slot, func, PCI_VENDOR_ID);
                uint16_t vid = (uint16_t)(v & 0xFFFFu);
                uint16_t did = (uint16_t)((v >> 16) & 0xFFFFu);

                if (vid == 0xFFFFu)
                    continue;

                if (vid == vendor_id && did == device_id) {
                    if (bus_out) *bus_out = bus;
                    if (slot_out) *slot_out = slot;
                    if (func_out) *func_out = func;
                    return true;
                }
            }
        }
    }
    return false;
}

static uint64_t pci_bar64(uint8_t bus, uint8_t slot, uint8_t func, uint8_t reg)
{
    uint32_t lo = pci_read_config32(bus, slot, func, reg);
    uint32_t hi = pci_read_config32(bus, slot, func, reg + 4);
    return ((uint64_t)hi << 32) | lo;
}

static uint64_t pci_bar_masked(uint8_t bus, uint8_t slot, uint8_t func, uint8_t reg)
{
    uint64_t bar = pci_bar64(bus, slot, func, reg);
    return bar & ~((uint64_t)0xF);
}

static inline void fb_put_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    if (!g_fb.base)
        return;
    if (x >= g_fb.width || y >= g_fb.height)
        return;

    uint8_t *base = g_drawbuf ? g_drawbuf : (uint8_t*)g_fb.base;
    volatile uint32_t *ptr = (volatile uint32_t *)(base + (y * g_fb.pitch) + (x * 4u));
    *ptr = color;
}

static inline void fb_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    for (uint32_t yy = 0; yy < h; yy++) {
        for (uint32_t xx = 0; xx < w; xx++) {
            fb_put_pixel(x + xx, y + yy, color);
        }
    }
}

static inline uint32_t rgb32(uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static void fb_draw_hline(uint32_t x, uint32_t y, uint32_t len, uint32_t color)
{
    for (uint32_t i = 0; i < len; i++) {
        fb_put_pixel(x + i, y, color);
    }
}

static void fb_draw_vline(uint32_t x, uint32_t y, uint32_t len, uint32_t color)
{
    for (uint32_t i = 0; i < len; i++) {
        fb_put_pixel(x, y + i, color);
    }
}

static void fb_draw_circle_point(uint32_t cx, uint32_t cy, int x, int y, uint32_t color)
{
    fb_put_pixel((uint32_t)(cx + x), (uint32_t)(cy + y), color);
    fb_put_pixel((uint32_t)(cx - x), (uint32_t)(cy + y), color);
    fb_put_pixel((uint32_t)(cx + x), (uint32_t)(cy - y), color);
    fb_put_pixel((uint32_t)(cx - x), (uint32_t)(cy - y), color);
    fb_put_pixel((uint32_t)(cx + y), (uint32_t)(cy + x), color);
    fb_put_pixel((uint32_t)(cx - y), (uint32_t)(cy + x), color);
    fb_put_pixel((uint32_t)(cx + y), (uint32_t)(cy - x), color);
    fb_put_pixel((uint32_t)(cx - y), (uint32_t)(cy - x), color);
}

int nvidia_fb_init(void)
{
#ifndef NVIDIA_FB_UNSAFE
    vgacon_print("[fb] raw NVIDIA framebuffer disabled (BAR0 = GPU registers)\n");
    return -1;
#endif
    uint8_t bus = 0, slot = 0, func = 0;
    uint64_t bar0;
    uint32_t cmd;

    if (!pci_find_device(NVIDIA_VENDOR_ID, NVIDIA_G210_ID, &bus, &slot, &func)) {
        vgacon_print("[fb] NVIDIA G210 not found; framebuffer stays disabled\n");
        return -1;
    }

    cmd = pci_read_config32(bus, slot, func, PCI_COMMAND);
    cmd |= PCI_COMMAND_MEMORY | PCI_COMMAND_MASTER;
    pci_write_config32(bus, slot, func, PCI_COMMAND, cmd);

    bar0 = pci_bar_masked(bus, slot, func, PCI_BAR0);
    if (bar0 == 0 || bar0 == 0xFFFFFFFFULL) {
        vgacon_print("[fb] BAR0 invalid\n");
        return -1;
    }

    g_fb.width = FB_WIDTH;
    g_fb.height = FB_HEIGHT;
    g_fb.bpp = FB_BPP;
    g_fb.pitch = FB_PITCH;
    g_fb.base = (uintptr_t)bar0;

    /* Clear the entire framebuffer and draw a base UI layer so the GPU mode is visible. */
    nvidia_fb_clear(0x00101020u);
    nvidia_fb_demo_scene();
    vgacon_print("[fb] NVIDIA G210 framebuffer initialized\n");

    /* Register /dev/fb0 so userspace can access the framebuffer */
    device_manager_register_char_device("fb0", 29, 0);

    /* Set basic device operations (open/read/write/ioctl) */
    static device_operations_t fb_ops;
    fb_ops.open = fb_dev_open;
    fb_ops.close = fb_dev_close;
    fb_ops.read = fb_dev_read;
    fb_ops.write = fb_dev_write;
    fb_ops.ioctl = fb_dev_ioctl;
    device_manager_set_operations("fb0", &fb_ops);
    /* Allocate backbuffer for double-buffering */
    size_t buf_size = (size_t)g_fb.pitch * (size_t)g_fb.height;
    g_backbuf = (uint8_t*)kmalloc((uint32_t)buf_size);
    if (g_backbuf) {
        memset(g_backbuf, 0, buf_size);
        g_drawbuf = g_backbuf;
    } else {
        /* fallback: draw directly to physical framebuffer */
        g_drawbuf = (uint8_t*)g_fb.base;
    }

    return 0;
}

void nvidia_fb_clear(uint32_t color)
{
    fb_fill_rect(0, 0, g_fb.width, g_fb.height, color);
}

void nvidia_fb_draw_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    fb_put_pixel(x, y, color);
}

void nvidia_fb_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    fb_draw_hline(x, y, w, color);
    fb_draw_hline(x, y + h - 1, w, color);
    fb_draw_vline(x, y, h, color);
    fb_draw_vline(x + w - 1, y, h, color);
}

void nvidia_fb_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    fb_fill_rect(x, y, w, h, color);
}

void nvidia_fb_draw_line(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color)
{
    int dx = (int)x1 - (int)x0;
    int dy = (int)y1 - (int)y0;
    int steps = (dx > dy) ? dx : dy;
    if (steps == 0) {
        fb_put_pixel(x0, y0, color);
        return;
    }

    for (int i = 0; i <= steps; i++) {
        int x = x0 + (dx * i / steps);
        int y = y0 + (dy * i / steps);
        fb_put_pixel((uint32_t)x, (uint32_t)y, color);
    }
}

void nvidia_fb_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color)
{
    if (radius == 0u)
        return;

    int x = 0;
    int y = (int)radius;
    int d = 3 - (2 * (int)radius);

    while (y >= x) {
        fb_draw_circle_point(cx, cy, x, y, color);

        if (d < 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}

void nvidia_fb_fill_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color)
{
    if (radius == 0u)
        return;

    int r = (int)radius;
    for (int yy = -r; yy <= r; yy++) {
        for (int xx = -r; xx <= r; xx++) {
            int xx2 = xx * xx;
            int yy2 = yy * yy;
            if (xx2 + yy2 <= r * r) {
                fb_put_pixel((uint32_t)(cx + xx), (uint32_t)(cy + yy), color);
            }
        }
    }
}

void nvidia_fb_draw_char(uint32_t x, uint32_t y, char c, uint32_t color)
{
    static const uint8_t font5x7[95][5] = {
        {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
        {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
        {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
        {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
        {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x72,0x49,0x49,0x49,0x36},{0x18,0x14,0x12,0x7F,0x10},
        {0x62,0x51,0x49,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},
        {0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},
        {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},
        {0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},
        {0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
        {0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},
        {0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},
        {0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},
        {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},{0x03,0x04,0x78,0x04,0x03},
        {0x61,0x51,0x49,0x45,0x43},{0x00,0x00,0x7F,0x41,0x41},{0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},
        {0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40},{0x00,0x03,0x07,0x08,0x00},{0x20,0x54,0x54,0x54,0x78},
        {0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},
        {0x0C,0x52,0x52,0x52,0x3E},{0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},
        {0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00},{0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00}
    };

    unsigned char ch = (unsigned char)c;
    if (ch < 32 || ch > 126) ch = '?';
    ch -= 32;

    for (uint32_t yy = 0; yy < 7; yy++) {
        for (uint32_t xx = 0; xx < 5; xx++) {
            if (font5x7[ch][xx] & (1u << yy)) {
                fb_put_pixel(x + xx, y + yy, color);
            }
        }
    }
}

void nvidia_fb_draw_string(uint32_t x, uint32_t y, const char *s, uint32_t color)
{
    uint32_t cx = x;
    while (*s) {
        nvidia_fb_draw_char(cx, y, *s++, color);
        cx += 6;
    }
}

static void fb_draw_desktop_header(void)
{
    nvidia_fb_fill_rect(0, 0, FB_WIDTH, 32, 0x00151B2D);
    nvidia_fb_draw_string(18, 9, "NebulaOS", 0x00DDEEFF);
    nvidia_fb_draw_string(830, 9, "status: ready", 0x00A9F5A9);
}

static void fb_draw_desktop_taskbar(void)
{
    nvidia_fb_fill_rect(0, FB_HEIGHT - 42, FB_WIDTH, 42, 0x00151B2D);
    nvidia_fb_fill_rect(12, FB_HEIGHT - 30, 140, 18, 0x000F6CFF);
    nvidia_fb_draw_string(26, FB_HEIGHT - 27, "shell", 0x00FFFFFF);
    nvidia_fb_draw_string(690, FB_HEIGHT - 27, "GPU: NVIDIA G210", 0x00DDEEFF);
}

static void fb_draw_window(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *title)
{
    nvidia_fb_fill_rect(x, y, w, h, 0x001A1F2E);
    nvidia_fb_draw_rect(x, y, w, h, 0x00B8C8E8);
    nvidia_fb_fill_rect(x + 2, y + 2, w - 4, 26, 0x000C6DFF);
    nvidia_fb_draw_string(x + 12, y + 9, title, 0x00FFFFFF);

    nvidia_fb_fill_rect(x + 18, y + 52, w - 36, h - 82, 0x00101018);
    nvidia_fb_draw_rect(x + 18, y + 52, w - 36, h - 82, 0x004F5F7F);

    nvidia_fb_draw_string(x + 30, y + 72, "NebulaOS Booting", 0x00DDEEFF);
    nvidia_fb_draw_string(x + 30, y + 108, "GUI layer active", 0x00A9F5A9);
    nvidia_fb_draw_string(x + 30, y + 144, "Framebuffer: 1024x768x32", 0x00D6D9FF);

    nvidia_fb_fill_rect(x + 30, y + 185, 240, 14, 0x003399FF);
    nvidia_fb_fill_rect(x + 30, y + 185, 160, 14, 0x0000CCFF);
    nvidia_fb_draw_rect(x + 30, y + 185, 240, 14, 0x00DDEEFF);
    nvidia_fb_draw_string(x + 30, y + 210, "System status: ready", 0x00FFFFFF);

    nvidia_fb_draw_string(x + 30, y + 250, "Controls:", 0x00F0F0F0);
    nvidia_fb_draw_string(x + 30, y + 280, "- shell", 0x00B7E4FF);
    nvidia_fb_draw_string(x + 30, y + 305, "- desktop", 0x00B7E4FF);
    nvidia_fb_draw_string(x + 30, y + 330, "- apps", 0x00B7E4FF);
}

static void fb_draw_shell_window(void)
{
    uint32_t x = 115u;
    uint32_t y = 110u;
    uint32_t w = 790u;
    uint32_t h = 430u;
    const uint32_t cursor_x = x + 20u + 18u * 10u;
    const uint32_t cursor_y = y + 332u;

    nvidia_fb_fill_rect(x, y, w, h, 0x00111118);
    nvidia_fb_draw_rect(x, y, w, h, 0x00A0D7FF);
    nvidia_fb_fill_rect(x + 2u, y + 2u, w - 4u, 24u, 0x000F5F9F);
    nvidia_fb_draw_string(x + 12u, y + 8u, "shell", 0x00FFFFFF);

    nvidia_fb_draw_string(x + 20u, y + 52u, "nebula@desktop:~$ help", 0x00DDEEFF);
    nvidia_fb_draw_string(x + 20u, y + 82u, "help      list commands", 0x00B9F7B0);
    nvidia_fb_draw_string(x + 20u, y + 108u, "ls        list files", 0x00B9F7B0);
    nvidia_fb_draw_string(x + 20u, y + 134u, "uptime    show system time", 0x00B9F7B0);
    nvidia_fb_draw_string(x + 20u, y + 160u, "schedtest start scheduler test", 0x00B9F7B0);
    nvidia_fb_draw_string(x + 20u, y + 196u, "nebula@desktop:~$ uptime", 0x00DDEEFF);
    nvidia_fb_draw_string(x + 20u, y + 222u, "System uptime: 00:03:22", 0x00FFD66B);
    nvidia_fb_draw_string(x + 20u, y + 258u, "nebula@desktop:~$ ls /", 0x00DDEEFF);
    nvidia_fb_draw_string(x + 20u, y + 284u, "boot  kernel  drivers  gui  storage", 0x00A9F5A9);
    nvidia_fb_draw_string(x + 20u, y + 332u, "nebula@desktop:~$ _", 0x00DDEEFF);

    /* Cursor block for shell prompt input */
    nvidia_fb_fill_rect(cursor_x, cursor_y, 10u, 18u, 0x00FFFFFF);

    nvidia_fb_fill_rect(x + 18u, y + 360u, 450u, 18u, 0x000D1B2B);
    nvidia_fb_draw_string(x + 26u, y + 365u, "status: shell mode active", 0x00A9F5A9);
}

void nvidia_fb_demo_scene(void)
{
    nvidia_fb_clear(0x00101020u);
    fb_draw_desktop_header();
    fb_draw_window(90, 70, 840, 520, "NebulaOS Desktop");
    fb_draw_shell_window();
    fb_draw_desktop_taskbar();

    nvidia_fb_draw_string(130, 200, "GUI layer ready", 0x00DDEEFF);
    nvidia_fb_draw_string(130, 240, "Framebuffer active", 0x00A9F5A9);
    nvidia_fb_draw_string(130, 280, "Shell window enabled", 0x00F0F7FF);
}

/* Present backbuffer to physical framebuffer (simple present). Disables interrupts briefly. */
void nvidia_fb_present(void)
{
    if (!g_fb.base)
        return;

    uint8_t *src = g_drawbuf ? g_drawbuf : (uint8_t*)g_fb.base;
    uint8_t *dst = (uint8_t*)g_fb.base;
    size_t size = (size_t)g_fb.pitch * (size_t)g_fb.height;

    /* Disable interrupts to avoid concurrent draws during memcpy */
    __asm__ volatile("cli");
    memcpy(dst, src, size);
    __asm__ volatile("sti");
}

/* ============================================================
   Simple device operations to expose framebuffer via device manager
   ============================================================ */
int fb_dev_open(struct device *dev)
{
    (void)dev;
    return 0;
}

int fb_dev_close(struct device *dev)
{
    (void)dev;
    return 0;
}

int fb_dev_read(struct device *dev, void *buffer, size_t size)
{
    (void)dev;
    if (!g_fb.base)
        return -1;

    size_t total = (size_t)g_fb.pitch * (size_t)g_fb.height;
    if (size > total)
        size = total;

    memcpy(buffer, (const void *)g_fb.base, size);
    return (int)size;
}

int fb_dev_write(struct device *dev, const void *buffer, size_t size)
{
    (void)dev;
    if (!g_fb.base)
        return -1;

    size_t total = (size_t)g_fb.pitch * (size_t)g_fb.height;
    if (size > total)
        size = total;

    memcpy((void *)g_fb.base, buffer, size);
    return (int)size;
}

int fb_dev_ioctl(struct device *dev, int cmd, void *arg)
{
    (void)dev;
    (void)cmd;
    (void)arg;
    /* No ioctls implemented yet */
    return -1;
}
