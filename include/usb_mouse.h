/*
 * NebulaOS USB Optical Mouse Definition
 *
 * Minimal USB mouse identity for early input support and UI testing.
 * This is intentionally lightweight and matches the host device reported by lsusb:
 *   Bus=0003 Vendor=0000 Product=3825 Version=0111
 *   Name="USB OPTICAL MOUSE"
 */

#ifndef NEBULA_USB_MOUSE_H
#define NEBULA_USB_MOUSE_H

#include "types.h"

#define USB_MOUSE_VENDOR_ID   0x0000
#define USB_MOUSE_PRODUCT_ID  0x3825
#define USB_MOUSE_NAME_LEN    32

typedef struct {
    uint16_t vendor_id;
    uint16_t product_id;
    char name[USB_MOUSE_NAME_LEN];
    bool connected;
    bool left_button;
    bool right_button;
    bool middle_button;
    int last_dx;
    int last_dy;
} usb_mouse_t;

int usb_mouse_init(void);
int usb_mouse_probe(void);
const char *usb_mouse_get_name(void);
uint16_t usb_mouse_get_vendor_id(void);
uint16_t usb_mouse_get_product_id(void);
void usb_mouse_set_packet(int dx, int dy, bool left, bool right, bool middle);
int usb_mouse_read_packet(int *dx, int *dy, bool *left, bool *right, bool *middle);

#endif /* NEBULA_USB_MOUSE_H */
