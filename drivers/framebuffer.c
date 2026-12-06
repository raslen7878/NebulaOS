#include "../include/framebuffer.h"
#include "../include/multiboot.h"
#include "../include/serial.h"
#include "../include/string.h"

typedef struct {
    int available;
    uint32_t address;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t bpp;
    uint32_t type;
    uint8_t red_field_position;
    uint8_t red_mask_size;
    uint8_t green_field_position;
    uint8_t green_mask_size;
    uint8_t blue_field_position;
    uint8_t blue_mask_size;
} framebuffer_state_t;

static framebuffer_state_t g_framebuffer = { 0 };

static uint32_t framebuffer_pack_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    uint32_t color = 0;

    if (g_framebuffer.red_mask_size == 0 && g_framebuffer.green_mask_size == 0 && g_framebuffer.blue_mask_size == 0) {
        return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }

    if (g_framebuffer.red_mask_size > 0) {
        uint32_t red_bits = (uint32_t)(r >> (8u - g_framebuffer.red_mask_size));
        color |= (red_bits & ((1u << g_framebuffer.red_mask_size) - 1u)) << g_framebuffer.red_field_position;
    }

    if (g_framebuffer.green_mask_size > 0) {
        uint32_t green_bits = (uint32_t)(g >> (8u - g_framebuffer.green_mask_size));
        color |= (green_bits & ((1u << g_framebuffer.green_mask_size) - 1u)) << g_framebuffer.green_field_position;
    }

    if (g_framebuffer.blue_mask_size > 0) {
        uint32_t blue_bits = (uint32_t)(b >> (8u - g_framebuffer.blue_mask_size));
        color |= (blue_bits & ((1u << g_framebuffer.blue_mask_size) - 1u)) << g_framebuffer.blue_field_position;
    }

    return color;
}

static void framebuffer_demo_pattern(void)
{
    uint32_t background = framebuffer_pack_rgb(0x10, 0x12, 0x18);
    uint32_t panel_a = framebuffer_pack_rgb(0x1E, 0x7A, 0x5E);
    uint32_t panel_b = framebuffer_pack_rgb(0xFF, 0x8A, 0x00);

    framebuffer_clear(background);
    framebuffer_fill_rect(80, 80, 260, 180, panel_a);
    framebuffer_fill_rect(420, 150, 220, 150, panel_b);
}

int framebuffer_init(void)
{
    const multiboot_info_t *info = multiboot_info();

    memset(&g_framebuffer, 0, sizeof(g_framebuffer));

    if (!multiboot_valid() || !info) {
        serial_write_line("[nebula] framebuffer unavailable");
        return -1;
    }

    serial_write("[fb] flags: ");
    serial_write_hex(info->flags);
    serial_write_line("");

    if ((info->flags & MULTIBOOT_INFO_FLAG_FRAMEBUFFER) == 0U) {
        serial_write_line("[nebula] framebuffer unavailable");
        return -1;
    }

    g_framebuffer.address = (uint32_t)(info->framebuffer_addr & 0xFFFFFFFFu);
    g_framebuffer.pitch = info->framebuffer_pitch;
    g_framebuffer.width = info->framebuffer_width;
    g_framebuffer.height = info->framebuffer_height;
    g_framebuffer.bpp = info->framebuffer_bpp;
    g_framebuffer.type = info->framebuffer_type;

    if (g_framebuffer.address == 0u || g_framebuffer.width == 0u || g_framebuffer.height == 0u || g_framebuffer.pitch == 0u) {
        serial_write_line("[fb] invalid framebuffer geometry");
        return -1;
    }

    if (g_framebuffer.type != MULTIBOOT_FRAMEBUFFER_TYPE_RGB) {
        serial_write_line("[fb] unsupported framebuffer type");
        return -1;
    }

    if (g_framebuffer.bpp != 32u) {
        serial_write_line("[fb] unsupported framebuffer bpp");
        return -1;
    }

    g_framebuffer.red_field_position = info->red_field_position;
    g_framebuffer.red_mask_size = info->red_mask_size;
    g_framebuffer.green_field_position = info->green_field_position;
    g_framebuffer.green_mask_size = info->green_mask_size;
    g_framebuffer.blue_field_position = info->blue_field_position;
    g_framebuffer.blue_mask_size = info->blue_mask_size;

    if (g_framebuffer.pitch > 0x1000000u || g_framebuffer.width > 0x10000u || g_framebuffer.height > 0x10000u) {
        serial_write_line("[fb] framebuffer bounds exceed safe limits");
        return -1;
    }

    g_framebuffer.available = 1;

    framebuffer_demo_pattern();
    return 0;
}

int framebuffer_is_available(void)
{
    return g_framebuffer.available;
}

uint32_t framebuffer_get_address(void)
{
    return g_framebuffer.address;
}

uint32_t framebuffer_get_width(void)
{
    return g_framebuffer.width;
}

uint32_t framebuffer_get_height(void)
{
    return g_framebuffer.height;
}

uint32_t framebuffer_get_pitch(void)
{
    return g_framebuffer.pitch;
}

uint32_t framebuffer_get_bpp(void)
{
    return g_framebuffer.bpp;
}

uint32_t framebuffer_get_type(void)
{
    return g_framebuffer.type;
}

void framebuffer_put_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    uint8_t *pixel_addr;

    if (!g_framebuffer.available) {
        return;
    }

    if (x >= g_framebuffer.width || y >= g_framebuffer.height) {
        return;
    }

    if (g_framebuffer.bpp != 32u || g_framebuffer.pitch == 0u) {
        return;
    }

    pixel_addr = (uint8_t *)g_framebuffer.address;
    pixel_addr += (size_t)y * (size_t)g_framebuffer.pitch;
    pixel_addr += (size_t)x * 4u;

    *(volatile uint32_t *)pixel_addr = color;
}

void framebuffer_fill_rect(uint32_t x, uint32_t y,
                          uint32_t width, uint32_t height,
                          uint32_t color)
{
    uint32_t yy;
    uint32_t xx;

    if (!g_framebuffer.available) {
        return;
    }

    if (width == 0u || height == 0u) {
        return;
    }

    if (x >= g_framebuffer.width || y >= g_framebuffer.height) {
        return;
    }

    if ((x + width) > g_framebuffer.width) {
        width = g_framebuffer.width - x;
    }
    if ((y + height) > g_framebuffer.height) {
        height = g_framebuffer.height - y;
    }

    for (yy = 0; yy < height; ++yy) {
        for (xx = 0; xx < width; ++xx) {
            framebuffer_put_pixel(x + xx, y + yy, color);
        }
    }
}

void framebuffer_clear(uint32_t color)
{
    if (!g_framebuffer.available) {
        return;
    }

    framebuffer_fill_rect(0u, 0u, g_framebuffer.width, g_framebuffer.height, color);
}
