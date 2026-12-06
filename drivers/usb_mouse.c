/*
 * NebulaOS USB Mouse Driver
 *
 * Minimal USB mouse abstraction matching the actual host input device:
 *   USB OPTICAL MOUSE
 *   Vendor: 0000
 *   Product: 3825
 *
 * This provides a simple device definition and state machine for the OS UI.
 */

#include "../include/usb_mouse.h"
#include "../include/string.h"

static usb_mouse_t g_usb_mouse = {
    .vendor_id = USB_MOUSE_VENDOR_ID,
    .product_id = USB_MOUSE_PRODUCT_ID,
    .name = "USB OPTICAL MOUSE",
    .connected = false,
    .left_button = false,
    .right_button = false,
    .middle_button = false,
    .last_dx = 0,
    .last_dy = 0,
};

int usb_mouse_init(void)
{
    g_usb_mouse.connected = true;
    g_usb_mouse.left_button = false;
    g_usb_mouse.right_button = false;
    g_usb_mouse.middle_button = false;
    g_usb_mouse.last_dx = 0;
    g_usb_mouse.last_dy = 0;
    return 0;
}

int usb_mouse_probe(void)
{
    if (!g_usb_mouse.connected) {
        return -1;
    }
    return 0;
}

const char *usb_mouse_get_name(void)
{
    return g_usb_mouse.name;
}

uint16_t usb_mouse_get_vendor_id(void)
{
    return g_usb_mouse.vendor_id;
}

uint16_t usb_mouse_get_product_id(void)
{
    return g_usb_mouse.product_id;
}

void usb_mouse_set_packet(int dx, int dy, bool left, bool right, bool middle)
{
    g_usb_mouse.last_dx = dx;
    g_usb_mouse.last_dy = dy;
    g_usb_mouse.left_button = left;
    g_usb_mouse.right_button = right;
    g_usb_mouse.middle_button = middle;
}

int usb_mouse_read_packet(int *dx, int *dy, bool *left, bool *right, bool *middle)
{
    if (!g_usb_mouse.connected) {
        return -1;
    }

    if (dx) {
        *dx = g_usb_mouse.last_dx;
    }
    if (dy) {
        *dy = g_usb_mouse.last_dy;
    }
    if (left) {
        *left = g_usb_mouse.left_button;
    }
    if (right) {
        *right = g_usb_mouse.right_button;
    }
    if (middle) {
        *middle = g_usb_mouse.middle_button;
    }

    g_usb_mouse.last_dx = 0;
    g_usb_mouse.last_dy = 0;
    return 0;
}
