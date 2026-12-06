#ifndef WINDOW_H
#define WINDOW_H

#include <stdint.h>

typedef struct window {
    int x, y;
    int w, h;
    char title[64];
    uint8_t *pix; /* own pixel buffer */
    struct window *next; /* z-list */
    int visible;
} window_t;

window_t *window_create(int x, int y, int w, int h, const char *title);
void window_destroy(window_t *w);
void blit_window_onto_back(window_t *w);
void compose_scene_and_present(window_t *zlist_head, uint32_t clear_color);

#endif /* WINDOW_H */
