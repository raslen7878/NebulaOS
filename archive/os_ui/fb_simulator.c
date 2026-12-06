#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fb_primitives.h"
#include "window.h"

/* Simple SDL-based framebuffer simulator for local preview */
int main(int argc, char **argv)
{
    int w = 800, h = 480;
    fb_primitives_init(w, h, w*4, 32);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("fb_simulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);

    /* try to load wallpaper from workspace */
    fb_set_wallpaper("wallpaper.png");

    /* try to load wallpaper from workspace */
    fb_set_wallpaper("wallpaper.png");

    /* create two demo windows */
    window_t *a = window_create(50, 60, 300, 200, "Terminal");
    window_t *b = window_create(220, 120, 300, 220, "Editor");

    /* zlist: a -> b (b top) */
    a->next = b;

    int running = 1;
    SDL_Event ev;
    int dbg_printed = 0;
    while (running) {
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
        }
        compose_scene_and_present(a, 0x000F1620);

        /* Debug: print bpp/pitch and first pixel bytes once to inspect byte order */
        if (!dbg_printed) {
            uint8_t *bb = fb_get_backbuffer();
            int bpp = fb_get_bpp();
            int pitch = fb_get_pitch();
            fprintf(stderr, "DEBUG: fb bpp=%d pitch=%d first4=%02x %02x %02x %02x\n",
                    bpp, pitch, bb[0], bb[1], bb[2], bb[3]);
            /* also print a pixel a bit inside */
            int px = 10, py = 10;
            uint8_t *p2 = bb + (size_t)py * pitch + (size_t)px * (bpp/8);
            fprintf(stderr, "DEBUG: pixel(10,10)=%02x %02x %02x %02x\n", p2[0], p2[1], p2[2], p2[3]);
            fprintf(stderr, "DEBUG: SDL texture format assumed ARGB8888\n");
            dbg_printed = 1;
        }

        SDL_UpdateTexture(tex, NULL, fb_get_backbuffer(), fb_get_pitch());
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    window_destroy(a);
    window_destroy(b);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    fb_primitives_shutdown();
    return 0;
}
