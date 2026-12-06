#ifndef NEBULA_NVIDIA_FB_H
#define NEBULA_NVIDIA_FB_H

#include "types.h"

int nvidia_fb_init(void);
void nvidia_fb_clear(uint32_t color);
void nvidia_fb_draw_pixel(uint32_t x, uint32_t y, uint32_t color);
void nvidia_fb_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void nvidia_fb_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void nvidia_fb_draw_line(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color);
void nvidia_fb_draw_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);
void nvidia_fb_fill_circle(uint32_t cx, uint32_t cy, uint32_t radius, uint32_t color);
void nvidia_fb_draw_char(uint32_t x, uint32_t y, char c, uint32_t color);
void nvidia_fb_draw_string(uint32_t x, uint32_t y, const char *s, uint32_t color);
void nvidia_fb_demo_scene(void);
/* Present backbuffer to physical framebuffer (double-buffering) */
void nvidia_fb_present(void);

#endif
