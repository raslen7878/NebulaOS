#include "window.h"
#include "fb_primitives.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdio.h>

window_t *window_create(int x, int y, int w, int h, const char *title)
{
    window_t *win = malloc(sizeof(window_t));
    if (!win) return NULL;
    win->x = x; win->y = y; win->w = w; win->h = h; win->next = NULL; win->visible = 1;
    strncpy(win->title, title?title:"window", sizeof(win->title)-1);
    win->title[sizeof(win->title)-1] = '\0';
    size_t sz = (size_t)w * (size_t)h * (fb_get_bpp()/8);
    win->pix = malloc(sz);
    if (!win->pix) { free(win); return NULL; }
    /* initialize window pixels with a nice default: body + titlebar */
    int bytespp = fb_get_bpp()/8;
    uint32_t body_color = 0xFFCCCCCC; /* light gray */
    uint32_t title_color = 0xFF2B4A63; /* dark blue */
    uint32_t *row = (uint32_t*)win->pix;
    for (int yy = 0; yy < h; ++yy) {
        for (int xx = 0; xx < w; ++xx) {
            uint32_t c = (yy < 22) ? title_color : body_color;
            row[yy * w + xx] = c;
        }
    }
    return win;
}

void window_destroy(window_t *w)
{
    if (!w) return;
    if (w->pix) free(w->pix);
    free(w);
}

void blit_window_onto_back(window_t *w)
{
    if (!w || !w->visible) return;
    uint8_t *back = fb_get_backbuffer();
    if (!back) return;
    int bytespp = fb_get_bpp()/8;
    for (int yy = 0; yy < w->h; ++yy) {
        int by = w->y + yy;
        if (by < 0 || by >= fb_get_height()) continue;
        uint8_t *dst = back + (size_t)by * fb_get_pitch() + (size_t)w->x * bytespp;
        uint8_t *src = w->pix + (size_t)yy * (size_t)w->w * bytespp;
        memcpy(dst, src, (size_t)w->w * bytespp);
    }
}

void compose_scene_and_present(window_t *zlist_head, uint32_t clear_color)
{
    fb_clear_background(clear_color);
        /* draw wallpaper if loaded, otherwise clear background */
        if (1) {
            /* fb_draw_wallpaper checks wp_loaded internally */
            fb_draw_wallpaper();
        } else {
            fb_clear_background(clear_color);
        }

        /* draw a taskbar at the bottom (40 px) with a slightly different color */
        fb_draw_taskbar(0x00151B2D, 40);
    /* draw clock in the taskbar */
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    char timestr[6] = "00:00";
    if (lt) {
        int hh = lt->tm_hour;
        int mm = lt->tm_min;
        timestr[0] = '0' + (hh / 10) % 10;
        timestr[1] = '0' + (hh % 10);
        timestr[2] = ':';
        timestr[3] = '0' + (mm / 10) % 10;
        timestr[4] = '0' + (mm % 10);
        timestr[5] = '\0';
    }
    fb_draw_string(8, fb_get_height() - 30, timestr, 0xFFDDEEFF);

    /* blit windows in z-order */
    window_t *cur = zlist_head;
    while (cur) {
        blit_window_onto_back(cur);
        cur = cur->next;
    }
}
