#include "fb_primitives.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <stdio.h>

/* Internal state */
static int FB_WIDTH = 0;
static int FB_HEIGHT = 0;
static int FB_BPP = 0;
static int FB_PITCH = 0;
static uint8_t *g_backbuf = NULL;
/* wallpaper pixels (RGB) */
static uint8_t *wp_pixels = NULL;
static int wp_w = 0, wp_h = 0, wp_channels = 0;
static int wp_loaded = 0;

int fb_primitives_init(int width, int height, int pitch, int bpp)
{
    FB_WIDTH = width;
    FB_HEIGHT = height;
    FB_PITCH = pitch;
    FB_BPP = bpp;

    size_t sz = (size_t)FB_PITCH * (size_t)FB_HEIGHT;
    g_backbuf = malloc(sz);
    if (!g_backbuf) return -1;
    memset(g_backbuf, 0, sz);
    return 0;
}

void fb_primitives_shutdown(void)
{
    if (g_backbuf) free(g_backbuf);
    g_backbuf = NULL;
}

uint8_t *fb_get_backbuffer(void) { return g_backbuf; }
int fb_get_width(void) { return FB_WIDTH; }
int fb_get_height(void) { return FB_HEIGHT; }
int fb_get_pitch(void) { return FB_PITCH; }
int fb_get_bpp(void) { return FB_BPP; }

static inline int in_bounds(int x, int y)
{
    return (x >= 0 && y >= 0 && x < FB_WIDTH && y < FB_HEIGHT);
}

void fb_put_pixel(int x, int y, uint32_t color)
{
    if (!g_backbuf) return;
    if (!in_bounds(x,y)) return;
    uint8_t *p = g_backbuf + (size_t)y * FB_PITCH + (size_t)x * (FB_BPP/8);
    *(uint32_t*)p = color;
}

void fb_draw_hline(int x, int y, int len, uint32_t color)
{
    if (!g_backbuf) return;
    if (y < 0 || y >= FB_HEIGHT) return;
    if (x < 0) { len += x; x = 0; }
    if (x + len > FB_WIDTH) len = FB_WIDTH - x;
    if (len <= 0) return;
    uint8_t *row = g_backbuf + (size_t)y * FB_PITCH + (size_t)x * (FB_BPP/8);
    uint32_t *dst = (uint32_t*)row;
    for (int i = 0; i < len; ++i) dst[i] = color;
}

void fb_draw_vline(int x, int y, int len, uint32_t color)
{
    if (!g_backbuf) return;
    if (x < 0 || x >= FB_WIDTH) return;
    if (y < 0) { len += y; y = 0; }
    if (y + len > FB_HEIGHT) len = FB_HEIGHT - y;
    if (len <= 0) return;
    for (int i = 0; i < len; ++i) fb_put_pixel(x, y + i, color);
}

void fb_draw_rect(int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0) return;
    fb_draw_hline(x, y, w, color);
    fb_draw_hline(x, y + h - 1, w, color);
    fb_draw_vline(x, y, h, color);
    fb_draw_vline(x + w - 1, y, h, color);
}

void fb_fill_rect(int x, int y, int w, int h, uint32_t color)
{
    if (!g_backbuf) return;
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > FB_WIDTH) w = FB_WIDTH - x;
    if (y + h > FB_HEIGHT) h = FB_HEIGHT - y;
    if (w <= 0 || h <= 0) return;
    size_t row_bytes = (size_t)w * (FB_BPP/8);
    uint32_t *scan = malloc(row_bytes);
    if (!scan) {
        for (int yy = 0; yy < h; ++yy) fb_draw_hline(x, y + yy, w, color);
        return;
    }
    for (size_t i = 0; i < (size_t)w; ++i) scan[i] = color;
    for (int yy = 0; yy < h; ++yy) {
        uint8_t *dst = g_backbuf + (size_t)(y + yy) * FB_PITCH + (size_t)x * (FB_BPP/8);
        memcpy(dst, scan, row_bytes);
    }
    free(scan);
}

void fb_draw_circle(int cx, int cy, int r, uint32_t color)
{
    if (!g_backbuf || r <= 0) return;
    int x = 0, y = r;
    int d = 3 - 2 * r;
    while (y >= x) {
        fb_put_pixel(cx + x, cy + y, color);
        fb_put_pixel(cx - x, cy + y, color);
        fb_put_pixel(cx + x, cy - y, color);
        fb_put_pixel(cx - x, cy - y, color);
        fb_put_pixel(cx + y, cy + x, color);
        fb_put_pixel(cx - y, cy + x, color);
        fb_put_pixel(cx + y, cy - x, color);
        fb_put_pixel(cx - y, cy - x, color);
        if (d <= 0) d = d + 4 * x + 6;
        else { d = d + 4 * (x - y) + 10; y--; }
        x++;
    }
}

void fb_fill_circle(int cx, int cy, int r, uint32_t color)
{
    if (!g_backbuf || r <= 0) return;
    for (int y = -r; y <= r; ++y) {
        int dx = (int)(sqrt((double)(r*r - y*y)));
        int x0 = cx - dx;
        int x1 = cx + dx;
        fb_draw_hline(x0, cy + y, x1 - x0 + 1, color);
    }
}

void fb_clear_background(uint32_t color)
{
    if (!g_backbuf) return;
    int bytespp = FB_BPP / 8;
    size_t pixels = (size_t)FB_WIDTH * (size_t)FB_HEIGHT;
    if (bytespp == 4) {
        uint32_t *p = (uint32_t*)g_backbuf;
        for (size_t i = 0; i < pixels; ++i) p[i] = color;
    } else {
        /* fallback: clear by bytes */
        size_t bytes = (size_t)FB_PITCH * (size_t)FB_HEIGHT;
        memset(g_backbuf, 0, bytes);
    }
}

void fb_draw_taskbar(uint32_t color, int height)
{
    if (!g_backbuf) return;
    if (height <= 0) return;
    if (height > FB_HEIGHT) height = FB_HEIGHT;
    int y = FB_HEIGHT - height;
    fb_fill_rect(0, y, FB_WIDTH, height, color);
}

int fb_set_wallpaper(const char *path)
{
    if (!path) return -1;
    if (wp_pixels) { stbi_image_free(wp_pixels); wp_pixels = NULL; }
    /* try given path, then fallbacks relative to typical locations */
    const char *candidates[] = { path, "os_ui/wallpaper.png", "./os_ui/wallpaper.png", "wallpaper.png", NULL };
    int i = 0;
    for (; candidates[i]; ++i) {
        wp_pixels = stbi_load(candidates[i], &wp_w, &wp_h, &wp_channels, 3);
        if (wp_pixels) break;
    }
    if (!wp_pixels) {
        wp_w = wp_h = wp_channels = 0;
        wp_loaded = 0;
        fprintf(stderr, "fb_set_wallpaper: failed to load '%s' or fallbacks\n", path);
        return -1;
    } else {
        fprintf(stderr, "fb_set_wallpaper: loaded '%s' -> %dx%d channels=%d\n", candidates[i], wp_w, wp_h, wp_channels);
    }
    wp_channels = 3;
    wp_loaded = 1;
    /* draw once into backbuffer scaled */
    fb_draw_wallpaper();
    return 0;
}

void fb_draw_wallpaper(void)
{
    if (!g_backbuf) return;
    if (!wp_loaded || !wp_pixels) return;
    int dst_w = FB_WIDTH;
    int dst_h = FB_HEIGHT;
    for (int y = 0; y < dst_h; ++y) {
        int src_y = (int)((long long)y * wp_h / dst_h);
        if (src_y < 0) src_y = 0;
        if (src_y >= wp_h) src_y = wp_h-1;
        for (int x = 0; x < dst_w; ++x) {
            int src_x = (int)((long long)x * wp_w / dst_w);
            if (src_x < 0) src_x = 0;
            if (src_x >= wp_w) src_x = wp_w-1;
            uint8_t *s = wp_pixels + (src_y * wp_w + src_x) * wp_channels;
            uint8_t r = s[0], g = s[1], b = s[2];
            /* use ARGB with full alpha to avoid unexpected transparent pixels */
            uint32_t color = (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
            uint8_t *p = g_backbuf + (size_t)y * FB_PITCH + (size_t)x * (FB_BPP/8);
            *(uint32_t*)p = color;
        }
    }
}

/* full 5x7 font table (from drivers/nvidia_fb.c) */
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

void fb_draw_char(int x, int y, char c, uint32_t color)
{
    if (!g_backbuf) return;
    unsigned char ch = (unsigned char)c;
    if (ch < 32 || ch > 126) ch = '?';
    ch -= 32;
    for (int yy = 0; yy < 7; yy++) {
        for (int xx = 0; xx < 5; xx++) {
            if (font5x7[ch][xx] & (1u << yy)) fb_put_pixel(x + xx, y + yy, color);
        }
    }
}

void fb_draw_string(int x, int y, const char *s, uint32_t color)
{
    int cx = x;
    while (*s) {
        fb_draw_char(cx, y, *s++, color);
        cx += 6;
    }
}
