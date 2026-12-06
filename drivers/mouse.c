/*
 * NebulaOS Mouse Driver
 *
 * Minimal text-mode pointer abstraction for early desktop UI testing.
 * This does not implement a full PS/2 mouse stack yet; it provides a
 * consistent mouse state interface for a desktop shell.
 */

#include "../include/mouse.h"
#include "../include/vgacon.h"
#include "../include/usb_mouse.h"
#include "../include/device_manager.h"
#include "../include/string.h"

/* Forward declarations for device operations */
int mouse_dev_open(struct device *dev);
int mouse_dev_close(struct device *dev);
int mouse_dev_read(struct device *dev, void *buffer, size_t size);
int mouse_dev_write(struct device *dev, const void *buffer, size_t size);
int mouse_dev_ioctl(struct device *dev, int cmd, void *arg);

static mouse_state_t g_mouse = {
    .x = 40,
    .y = 12,
    .dx = 0,
    .dy = 0,
    .left = false,
    .right = false,
    .middle = false,
    .visible = true,
};

static void mouse_draw_cross(int x, int y)
{
    if (x < 0 || y < 0 || x >= 80 || y >= 25) {
        return;
    }

    vgacon_set_cursor(y, x);
    vgacon_putchar('+');
}

int mouse_init(void)
{
    usb_mouse_init();
    g_mouse.x = 40;
    g_mouse.y = 12;
    g_mouse.dx = 0;
    g_mouse.dy = 0;
    g_mouse.left = false;
    g_mouse.right = false;
    g_mouse.middle = false;
    g_mouse.visible = true;

    /* Register mouse character device for userspace */
    device_manager_register_char_device("mouse", 14, 0);

    static device_operations_t mouse_ops;
    mouse_ops.open = mouse_dev_open;
    mouse_ops.close = mouse_dev_close;
    mouse_ops.read = mouse_dev_read;
    mouse_ops.write = mouse_dev_write;
    mouse_ops.ioctl = mouse_dev_ioctl;
    device_manager_set_operations("mouse", &mouse_ops);
    return 0;
}

void mouse_set_position(int x, int y)
{
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= 80) x = 79;
    if (y >= 25) y = 24;

    g_mouse.dx = x - g_mouse.x;
    g_mouse.dy = y - g_mouse.y;
    g_mouse.x = x;
    g_mouse.y = y;
}

void mouse_get_position(int *x, int *y)
{
    if (x) *x = g_mouse.x;
    if (y) *y = g_mouse.y;
}

void mouse_set_visible(bool visible)
{
    g_mouse.visible = visible;
}

void mouse_draw_cursor(void)
{
    if (!g_mouse.visible) {
        return;
    }

    mouse_draw_cross(g_mouse.x, g_mouse.y);
}

void mouse_clear_cursor(void)
{
    vgacon_set_cursor(g_mouse.y, g_mouse.x);
    vgacon_putchar(' ');
}

void mouse_apply_usb_packet(void)
{
    int dx = 0;
    int dy = 0;
    bool left = false;
    bool right = false;
    bool middle = false;

    if (usb_mouse_read_packet(&dx, &dy, &left, &right, &middle) == 0) {
        int new_x = g_mouse.x + dx;
        int new_y = g_mouse.y + dy;

        if (new_x < 0) new_x = 0;
        if (new_y < 0) new_y = 0;
        if (new_x >= 80) new_x = 79;
        if (new_y >= 25) new_y = 24;

        g_mouse.x = new_x;
        g_mouse.y = new_y;
        g_mouse.left = left;
        g_mouse.right = right;
        g_mouse.middle = middle;
    }
}

/* Simple device ops for mouse */
int mouse_dev_open(struct device *dev)
{
    (void)dev;
    return 0;
}

int mouse_dev_close(struct device *dev)
{
    (void)dev;
    return 0;
}

int mouse_dev_read(struct device *dev, void *buffer, size_t size)
{
    (void)dev;
    if (!buffer || size == 0)
        return 0;

    /* Provide x,y and buttons as three ints */
    struct {
        int x;
        int y;
        int buttons;
    } pkt;

    pkt.x = g_mouse.x;
    pkt.y = g_mouse.y;
    pkt.buttons = (g_mouse.left ? 1 : 0) | (g_mouse.right ? 2 : 0) | (g_mouse.middle ? 4 : 0);

    size_t tocopy = sizeof(pkt);
    if (size < tocopy) tocopy = size;
    memcpy(buffer, &pkt, tocopy);
    return (int)tocopy;
}

int mouse_dev_write(struct device *dev, const void *buffer, size_t size)
{
    (void)dev; (void)buffer; (void)size;
    return -1;
}

int mouse_dev_ioctl(struct device *dev, int cmd, void *arg)
{
    (void)dev; (void)cmd; (void)arg;
    return -1;
}
