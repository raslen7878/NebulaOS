/*
 *  NebulaOS Kernel Entry Point
 *
 *  نقطة الدخول الرئيسية للنظام
 *  يدمج الواجهة مع VT terminal و keyboard driver
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/vt.h"
#include "../include/keyboard.h"
#include "../include/string.h"
#include "../include/fs.h"
#include "../include/fs_fat32.h"
#include "../include/io.h"
#include "../include/system.h"
#include "../include/disk/ata.h"
#include "../include/process.h"
#include "../include/pit.h"
#include "../include/desktop.h"
#include "../include/mouse.h"
#include "../include/usb_mouse.h"
#include "../include/disk_fs.h"
#include "../include/multiboot.h"
#include "../include/framebuffer.h"

/* External: System Integration */
extern int nebula_system_init(void);
extern void nebula_system_status(void);
extern void file_explorer_run(void);
extern int shell_init(void);
extern void shell_run(void);
extern int user_init(void);
extern int nvidia_fb_init(void);
extern int cpu_init(void);
extern void cpu_scheduler_tick(uint32_t ticks);
extern int user_login_prompt(void);
extern int net_init(void);
extern int ext2_init(void);
extern int ext2_mount(const char *device);
extern int ai_core_init(void);
extern int security_init_all(void);
extern int ai_math_coprocessor_init(void);
extern int ultra_fast_bridge_init(void);
extern int dynamic_memory_manager_init(void);
extern int multicore_ai_scheduler_init(void);
extern int smart_power_init(void);
extern int app_manager_init(void);
extern int user_space_init(void);
extern int memory_protection_init(void);
extern void ipc_init(void);
extern void page_fault_init(void);

/* ============================================================
   Debug marker: writes straight into the last VGA text row
   (white on red) so a hang shows the last step reached,
   even on hardware without a serial port.
   ============================================================ */
static void dbg(const char *s)
{
    volatile unsigned short *v = (volatile unsigned short *)0xB8000 + 24 * 80;
    int i = 0;
    for (; s[i] && i < 80; i++)
        v[i] = (unsigned short)(unsigned char)s[i] | (0x4F << 8);
    for (; i < 80; i++)
        v[i] = ' ' | (0x4F << 8);
}

/* ============================================================
   Boot UI Drawing Functions
   ============================================================ */

static void draw_hline(int row, int start_col, int end_col, char ch, int color)
{
    char line[82];
    int len = end_col - start_col + 1;
    memset(line, ch, len);
    line[len] = '\0';
    vgacon_set_cursor(row, start_col);
    vgacon_print(line);
    (void)color;
}

static void draw_vline(int col, int start_row, int end_row, char ch, int color)
{
    int i;
    for (i = start_row; i <= end_row; i++) {
        vgacon_set_cursor(i, col);
        vgacon_putchar(ch);
    }
    (void)color;
}

static void draw_box(int top, int left, int bottom, int right, int border_color)
{
    /* الزوايا */
    vgacon_set_cursor(top, left);
    vgacon_putchar('+');
    vgacon_set_cursor(top, right);
    vgacon_putchar('+');
    vgacon_set_cursor(bottom, left);
    vgacon_putchar('+');
    vgacon_set_cursor(bottom, right);
    vgacon_putchar('+');

    /* الخطوط الأفقية */
    draw_hline(top, left + 1, right - 1, '-', border_color);
    draw_hline(bottom, left + 1, right - 1, '-', border_color);

    /* الخطوط العمودية */
    draw_vline(left, top + 1, bottom - 1, '|', border_color);
    draw_vline(right, top + 1, bottom - 1, '|', border_color);
}

static void draw_header(void)
{
    /* خط علوي */
    draw_hline(0, 0, 79, '=', LIGHT_CYAN);

    /* عنوان NebulaOS في المنتصف */
    const char *title = "<---- NebulaOS ---->";
    int title_len = strlen(title);
    int title_col = (80 - title_len) / 2;
    vgacon_set_cursor(1, title_col);
    vgacon_print(title);

    /* خط فاصل */
    draw_hline(2, 0, 79, '=', LIGHT_CYAN);
}

static void draw_progress_bar(int progress)
{
    int bar_width = 50;
    int filled = (progress * bar_width) / 100;
    int bar_start = (80 - bar_width - 2) / 2;
    int i;

    vgacon_set_cursor(4, bar_start);
    vgacon_putchar('[');

    for (i = 0; i < bar_width; i++) {
        vgacon_set_cursor(4, bar_start + 1 + i);
        if (i < filled)
            vgacon_putchar('#');
        else
            vgacon_putchar(' ');
    }

    vgacon_set_cursor(4, bar_start + bar_width + 1);
    vgacon_putchar(']');

    /* نسبة مئوية */
    char percent[6];
    percent[0] = (progress / 100) + '0';
    percent[1] = ((progress / 10) % 10) + '0';
    percent[2] = (progress % 10) + '0';
    percent[3] = '%';
    percent[4] = '\0';
    vgacon_set_cursor(4, bar_start + bar_width + 3);
    vgacon_print(percent);
}

static void draw_content_area(void)
{
    /* صندوق المحتوى */
    draw_box(7, 2, 22, 77, LIGHT_GRAY);

    /* عنوان منطقة المحتوى */
    const char *content_title = " System Console ";
    int title_col = (80 - strlen(content_title)) / 2;
    vgacon_set_cursor(7, title_col);
    vgacon_print(content_title);
}

static void draw_footer(void)
{
    draw_hline(23, 0, 79, '=', LIGHT_CYAN);
    const char *boot_text = "Boot";
    int col = (80 - strlen(boot_text)) / 2;
    vgacon_set_cursor(24, col);
    vgacon_print(boot_text);
    draw_hline(24, 0, 79, '=', LIGHT_CYAN);
}

static void delay(void);

static void boot_animation(const char *message)
{
    static const char spinner[] = { '-', '\\', '|', '/', '-', '\\', '|', '/' };
    int frame;
    int row = 10;
    int col = 20;

    for (frame = 0; frame < 12; frame++) {
        int i;
        char line[64];

        for (i = 0; i < 40; i++)
            line[i] = ' ';
        line[40] = '\0';

        vgacon_set_cursor(row, col);
        vgacon_print(line);

        vgacon_set_cursor(row, col);
        vgacon_print("Booting: ");
        vgacon_putchar(spinner[frame % (sizeof(spinner) / sizeof(spinner[0]))]);
        vgacon_print(" ");
        vgacon_print(message ? message : "NebulaOS");

        delay();
    }

    vgacon_set_cursor(row, col);
    vgacon_print("Booting: OK   NebulaOS");
}

/* ============================================================
   Delay function
   ============================================================ */
static void delay(void)
{
    volatile int i;
    for (i = 0; i < 2000000; i++)
        ;
}

/* ============================================================
   Boot Messages
   ============================================================ */
static const char *boot_messages[] = {
    "[INFO] NebulaOS kernel initializing...",
    "[INFO] Detecting hardware...",
    "[INFO] VGA console: 80x25 color text mode",
    "[INFO] VT100 terminal emulator ready",
    "[INFO] Keyboard driver initialized",
    "[OK]   Hardware detection complete",
    "[OK]   Drivers loaded successfully",
    "[OK]   System ready!",
    NULL
};

/* ============================================================
   kernel_main - نقطة الدخول الرئيسية
   ============================================================ */
void kernel_main(void)
{
    int i;

    dbg("S0: kernel_main start");
    serial_init();
    serial_write_line("[diag] serial_init ok");
    serial_write_line("[diag] kernel_main reached");

    if (multiboot_valid()) {
        serial_write_line("[diag] multiboot magic: OK");
        serial_write("[nebula] multiboot info: ");
        serial_write_hex(multiboot_info_addr());
        serial_write_line("");
    } else {
        serial_write_line("[diag] multiboot magic: INVALID");
    }

    serial_write_line("[diag] framebuffer probe start");
    dbg("S1: framebuffer_init");
    if (framebuffer_init() == 0) {
        serial_write_line("[nebula] framebuffer detected");
        serial_write("[fb] address: ");
        serial_write_hex(framebuffer_get_address());
        serial_write_line("");
        serial_write("[fb] width: ");
        serial_write_dec(framebuffer_get_width());
        serial_write_line("");
        serial_write("[fb] height: ");
        serial_write_dec(framebuffer_get_height());
        serial_write_line("");
        serial_write("[fb] pitch: ");
        serial_write_dec(framebuffer_get_pitch());
        serial_write_line("");
        serial_write("[fb] bpp: ");
        serial_write_dec(framebuffer_get_bpp());
        serial_write_line("");
        serial_write("[fb] type: ");
        serial_write_dec(framebuffer_get_type());
        serial_write_line("");
    } else {
        serial_write_line("[nebula] framebuffer unavailable");
    }

    /* ============================================================
       المرحلة 1: تهيئة النواة (GDT + IDT + IRQ + Memory)
       ============================================================ */

    /* 1. GDT - جدول الوصف العالمي */
    dbg("S2: gdt_init");
    gdt_init();
    serial_write_line("[nebula] gdt ready");

    /* 2. IDT - جدول المقاطعات */
    dbg("S3: idt_init");
    idt_init();
    serial_write_line("[nebula] idt ready");

    /* 3. PIC - إعادة توجيه المقاطعات */
    dbg("S4: pic_init");
    pic_init();
    serial_write_line("[nebula] pic ready");

    /* 4. Memory - إدارة الذاكرة */
    dbg("S5: memory_init");
    memory_init();
    serial_write_line("[nebula] memory ready");

    /* 5. CPU discovery and system core feature setup */
    dbg("S6: cpu_init");
    cpu_init();
    serial_write_line("[nebula] cpu driver ready");

    /* 6. Timer - PIT 100Hz */
    dbg("S7: pit_init");
    pit_init(100);
    pit_register_callback(cpu_scheduler_tick);
    irq_register_handler(0, pit_irq_handler);
    pic_enable_irq(0);
    serial_write_line("[nebula] pit ready");

    /* 7. Keyboard - IRQ1 */
    dbg("S8: kbd_init");
    kbd_init();
    irq_register_handler(1, keyboard_irq_handler);
    pic_enable_irq(1);
    serial_write_line("[nebula] keyboard ready");

    /* 7. ATA Disk Driver */
    dbg("S9: ata_init");
    ata_init();
    serial_write_line("[nebula] ata ready");

    /* 8. FAT32 Filesystem */
    dbg("S10: disk_fs_init");
    if (disk_fs_init() == 0) {
        char label[32];
        if (disk_fs_get_volume_label(label, sizeof(label)) == 0) {
            serial_write_line("[nebula] fat32 ready");
        } else {
            serial_write_line("[nebula] fat32 ready");
        }
    } else {
        serial_write_line("[nebula] fat32 not available (no disk) - using RAM filesystem only");
    }

    /* 8.5 RAM filesystem for shell/userland */
    dbg("S11: fs_init");
    fs_init();
    serial_write_line("[nebula] vfs ready");

    /* 9. Syscalls */
    dbg("S12: syscall_init");
    syscall_init();
    serial_write_line("[nebula] syscalls ready");

    /* 10. Scheduler */
    dbg("S13: scheduler_init");
    scheduler_init();

    /* 11. Process Management */
    dbg("S14: process_init");
    process_init();

    /* 12. IPC */
    dbg("S15: ipc_init");
    ipc_init();

    /* 13. Advanced fault handling */
    dbg("S16: page_fault_init");
    page_fault_init();
    serial_write_line("[nebula] core runtime ready");

    /* ============================================================
       المرحلة 2: واجهة الإقلاع
       ============================================================ */

    /* تهيئة VGA */
    dbg("S17: vgacon_init");
    vgacon_init();
    vgacon_clear();

    /* 2. رسم الواجهة */
    draw_header();
    draw_progress_bar(0);

    /* LOADING */
    const char *loading = "LOADING";
    int load_col = (80 - strlen(loading)) / 2;
    vgacon_set_cursor(5, load_col);
    vgacon_print(loading);

    /* منطقة المحتوى */
    draw_content_area();

    /* الفوتر */
    draw_footer();

    /* 3. تحريك شريط التحميل */
    for (i = 0; i <= 100; i += 2) {
        draw_progress_bar(i);
        delay();
    }

    /* 3.5 إظهار رسالة متحركة واضحة أن النظام ما زال يعمل أثناء الإقلاع */
    boot_animation("NebulaOS initializing");

    /* 4. كتابة رسائل الإقلاع */
    int row = 9;
    for (i = 0; boot_messages[i] != NULL; i++) {
        vgacon_set_cursor(row, 6);

        /* تلوين الرسائل */
        if (boot_messages[i][1] == 'O' && boot_messages[i][2] == 'K')
            vgacon_print(boot_messages[i]);
        else
            vgacon_print(boot_messages[i]);

        row++;
        delay();
    }

    /* 5. Initialize integrated core modules once */
dbg("A: nvidia_fb_init");
if (nvidia_fb_init() == 0) {
    serial_write_line("[nebula] framebuffer ready");
} else {
    serial_write_line("[nebula] framebuffer not available; falling back to text mode");
}

    dbg("B: nebula_system_init");
    nebula_system_init();
    serial_write_line("[nebula] integrated modules initialized");

    /* 6. Initialize user-space runtime */
    dbg("C: user_space_init");
    user_space_init();

    dbg("D: memory_protection_init");
    memory_protection_init();

    dbg("E: user_init");
    user_init();
    serial_write_line("[nebula] user runtime ready");

    /* 7. Minimal desktop layout for early UI test */
    dbg("F: usb_mouse_init");
    usb_mouse_init();

    dbg("G: usb_mouse_probe");
    if (usb_mouse_probe() == 0) {
        serial_write_line("[nebula] usb mouse ready");
    }

    dbg("H: mouse_init");
    mouse_init();

    dbg("I: desktop_render");
    desktop_render("NebulaOS works");
    serial_write_line("[nebula] desktop shell ready");

    /* تفعيل المقاطعات بعد اكتمال التهيئة الثقيلة */
    dbg("J: sti (enabling interrupts)");
    __asm__ volatile("sti");
    serial_write_line("[nebula] interrupts enabled");

    vgacon_print("\nBoot session ready. Use 'login' from the shell when needed.\n");
    serial_write_line("[nebula] boot login skipped; shell login remains available");

    /* 7. Initialize and run shell */
    dbg("K: shell_init");
    shell_init();
    serial_write_line("[nebula] shell initialized");

    dbg("L: shell_run");
    shell_run();

    /* لن نصل هنا */
    while (1) {
        __asm__ volatile("hlt");
    }
}

/* ============================================================
   Boot Stub - تم نقله إلى boot/boot.S
   ============================================================ */
