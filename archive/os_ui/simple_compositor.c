#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <string.h>
#include "fb_primitives.h"
#include "window.h"

int main(int argc, char **argv)
{
    /* try to open /dev/fb0 and mmap it, else run as simulator-only */
    int fbfd = open("/dev/fb0", O_RDWR);
    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (fbfd >= 0) {
        if (ioctl(fbfd, FBIOGET_FSCREENINFO, &finfo) < 0) { close(fbfd); fbfd = -1; }
        if (ioctl(fbfd, FBIOGET_VSCREENINFO, &vinfo) < 0) { close(fbfd); fbfd = -1; }
    }

    int width = fbfd>=0? vinfo.xres : 800;
    int height = fbfd>=0? vinfo.yres : 480;
    int pitch = fbfd>=0? finfo.line_length : width*4;
    int bpp = fbfd>=0? vinfo.bits_per_pixel : 32;

    if (fb_primitives_init(width, height, pitch, bpp) != 0) {
        fprintf(stderr, "fb_primitives_init failed\n");
        return 1;
    }

    /* create a demo window list */
    window_t *a = window_create(30, 40, 300, 200, "Term");
    window_t *b = window_create(200, 80, 320, 240, "Editor");
    a->next = b;

    /* main loop: compose and present by writing to fb or msync */
    while (1) {
        compose_scene_and_present(a, 0x000F1620);
        static int sc_dbg = 0;
        if (!sc_dbg) {
            uint8_t *bb = fb_get_backbuffer();
            int bpp = fb_get_bpp();
            int pitch = fb_get_pitch();
            fprintf(stderr, "DEBUG(simple_compositor): bpp=%d pitch=%d first4=%02x %02x %02x %02x\n",
                    bpp, pitch, bb[0], bb[1], bb[2], bb[3]);
            sc_dbg = 1;
        }
        if (fbfd >= 0) {
            /* try to mmap and msync */
            void *fbp = mmap(NULL, pitch*height, PROT_READ|PROT_WRITE, MAP_SHARED, fbfd, 0);
            if (fbp != MAP_FAILED) {
                memcpy(fbp, fb_get_backbuffer(), pitch*height);
                msync(fbp, pitch*height, MS_SYNC);
                munmap(fbp, pitch*height);
            } else {
                /* fallback write */
                ssize_t w = write(fbfd, fb_get_backbuffer(), pitch*height);
                (void)w;
            }
        } else {
            /* no framebuffer; sleep as simulator is used separately */
            sleep(1);
        }
    }

    window_destroy(a);
    window_destroy(b);
    fb_primitives_shutdown();
    if (fbfd >= 0) close(fbfd);
    return 0;
}
