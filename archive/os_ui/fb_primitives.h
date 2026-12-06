#ifndef FB_PRIMITIVES_H
#define FB_PRIMITIVES_H

#include <stdint.h>

int fb_primitives_init(int width, int height, int pitch, int bpp);
void fb_primitives_shutdown(void);

/* getters */
uint8_t *fb_get_backbuffer(void);
int fb_get_width(void);
int fb_get_height(void);
int fb_get_pitch(void);
int fb_get_bpp(void);

/* basic drawing primitives (32bpp assumed) */
void fb_put_pixel(int x, int y, uint32_t color);
void fb_draw_hline(int x, int y, int len, uint32_t color);
void fb_draw_vline(int x, int y, int len, uint32_t color);
void fb_draw_rect(int x, int y, int w, int h, uint32_t color);
void fb_fill_rect(int x, int y, int w, int h, uint32_t color);
void fb_draw_circle(int cx, int cy, int r, uint32_t color);
void fb_fill_circle(int cx, int cy, int r, uint32_t color);
void fb_draw_char(int x, int y, char c, uint32_t color);
void fb_draw_string(int x, int y, const char *s, uint32_t color);

/* clear entire backbuffer to a single color */
void fb_clear_background(uint32_t color);

/* draw a taskbar at the bottom of the backbuffer
    color: 0x00RRGGBB, height: pixels tall (e.g. 40) */
void fb_draw_taskbar(uint32_t color, int height);

/* Wallpaper support: load image from disk and draw scaled to backbuffer.
    Call `fb_set_wallpaper(path)` once (returns 0 on success), then composer
    will use the wallpaper when composing. */
int fb_set_wallpaper(const char *path);
void fb_draw_wallpaper(void);

#endif /* FB_PRIMITIVES_H */
