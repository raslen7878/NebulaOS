/*
 * NebulaOS Desktop UI
 *
 * Minimal desktop shell rendered in text mode with simple window objects.
 */

#include "../include/desktop.h"
#include "../include/vgacon.h"
#include "../include/mouse.h"
#include "../include/usb_mouse.h"
#include "../include/string.h"

static void draw_horizontal_line(int row, int start_col, int end_col, char ch)
{
    int col;
    for (col = start_col; col <= end_col; col++) {
        vgacon_set_cursor(row, col);
        vgacon_putchar(ch);
    }
}

static void draw_vertical_line(int col, int start_row, int end_row, char ch)
{
    int row;
    for (row = start_row; row <= end_row; row++) {
        vgacon_set_cursor(row, col);
        vgacon_putchar(ch);
    }
}

static void draw_label(int row, int col, const char *text)
{
    if (!text) return;
    vgacon_set_cursor(row, col);
    vgacon_print(text);
}

void desktop_draw_window(int top, int left, int bottom, int right, const char *title)
{
    int row;
    int col;

    for (row = top; row <= bottom; row++) {
        for (col = left; col <= right; col++) {
            vgacon_set_cursor(row, col);
            vgacon_putchar(' ');
        }
    }

    for (row = top; row <= bottom; row++) {
        vgacon_set_cursor(row, left);
        vgacon_putchar('|');
        vgacon_set_cursor(row, right);
        vgacon_putchar('|');
    }

    for (col = left; col <= right; col++) {
        vgacon_set_cursor(top, col);
        vgacon_putchar('-');
        vgacon_set_cursor(bottom, col);
        vgacon_putchar('-');
    }

    vgacon_set_cursor(top, left + 2);
    vgacon_putchar('[');
    vgacon_print(title ? title : "Window");
    vgacon_putchar(']');
}

void desktop_draw_calculator_window(void)
{
    const char *label = "Calculator";
    int top = 3, left = 4, bottom = 12, right = 24;
    int row = top + 2;

    desktop_draw_window(top, left, bottom, right, label);
    draw_label(top + 2, left + 2, "       42");
    draw_label(row + 2, left + 2, "7 8 9 /");
    draw_label(row + 3, left + 2, "4 5 6 *");
    draw_label(row + 4, left + 2, "1 2 3 -");
    draw_label(row + 5, left + 2, "0 . = +");
}

void desktop_draw_file_explorer_window(void)
{
    const char *label = "Files";
    int top = 3, left = 28, bottom = 15, right = 56;
    int row;
    const char *items[] = {"/", "/bin", "/etc", "/home", "/tmp"};

    desktop_draw_window(top, left, bottom, right, label);
    for (row = 0; row < 5; row++) {
        draw_label(top + 2 + row, left + 2, items[row]);
    }
}

void desktop_draw_system_window(void)
{
    const char *label = "System";
    int top = 16, left = 4, bottom = 22, right = 35;

    desktop_draw_window(top, left, bottom, right, label);
    draw_label(top + 2, left + 2, "NebulaOS");
    draw_label(top + 3, left + 2, "CPU: x86");
    draw_label(top + 4, left + 2, "PIT: ready");
    draw_label(top + 5, left + 2, "FS: active");
    draw_label(top + 6, left + 2, "USB: ready");
}

void desktop_draw_usb_mouse_window(void)
{
    const char *label = "USB Mouse";
    int top = 16, left = 39, bottom = 22, right = 76;
    int dx = 0;
    int dy = 0;
    bool left_btn = false;
    bool right_btn = false;
    bool middle_btn = false;

    usb_mouse_read_packet(&dx, &dy, &left_btn, &right_btn, &middle_btn);
    desktop_draw_window(top, left, bottom, right, label);
    draw_label(top + 2, left + 2, "Vendor: 0000");
    draw_label(top + 3, left + 2, "Product: 3825");
    draw_label(top + 4, left + 2, "Name: USB OPTICAL MOUSE");
    draw_label(top + 5, left + 2, "dx/dy: 0 / 0");
    draw_label(top + 6, left + 2, "Buttons: L=0 R=0 M=0");
}

void desktop_draw_background(void)
{
    int row, col;

    vgacon_clear();

    for (row = 0; row < 25; row++) {
        for (col = 0; col < 80; col++) {
            vgacon_set_cursor(row, col);
            vgacon_putchar(' ');
        }
    }

    draw_horizontal_line(0, 0, 79, '-');
    draw_horizontal_line(24, 0, 79, '=');
    draw_vertical_line(0, 0, 24, '|');
    draw_vertical_line(79, 0, 24, '|');
}

void desktop_draw_status_bar(const char *message)
{
    const char *text = message ? message : "NebulaOS desktop";
    int row = 24;
    int col = 2;

    draw_horizontal_line(row, 0, 79, '=');

    vgacon_set_cursor(row, col);
    vgacon_print(text);
    vgacon_set_cursor(row, 68);
    vgacon_print("READY");
}

void desktop_draw_center_banner(const char *message)
{
    const char *text = message ? message : "NebulaOS works";
    int len = (int)strlen(text);
    int row = 11;
    int col = (80 - len) / 2;

    if (col < 0) col = 0;

    vgacon_set_cursor(row, col);
    vgacon_print(text);

    vgacon_set_cursor(row + 1, (80 - 18) / 2);
    vgacon_print("System online");
}

void desktop_render(const char *message)
{
    int x = 40;
    int y = 12;

    desktop_draw_background();
    desktop_draw_calculator_window();
    desktop_draw_file_explorer_window();
    desktop_draw_system_window();
    desktop_draw_usb_mouse_window();
    desktop_draw_center_banner(message);
    desktop_draw_status_bar("NebulaOS Desktop");

    mouse_init();
    mouse_set_position(x, y);
    usb_mouse_set_packet(2, -1, false, false, false);
    mouse_apply_usb_packet();
    mouse_draw_cursor();
}
