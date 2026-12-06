/*
 *  NebulaOS File Explorer
 *
 *  مستكشف الملفات - واجهة نصية لاستعراض وإدارة الملفات
 *  يستخدم fs_readdir من linux/fs/readdir.c
 */

#include "../include/fs.h"
#include "../include/vt.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/keyboard.h"
#include "../include/io.h"

/* ============================================================
   Constants
   ============================================================ */
#define FE_HEADER_ROW   2
#define FE_CONTENT_ROW  4
#define FE_CONTENT_END  21
#define FE_FOOTER_ROW   23
#define FE_LEFT_MARGIN  4
#define FE_RIGHT_MARGIN 76

/* ============================================================
   State
   ============================================================ */
static char current_path[256] = "/";
static fs_dirent_t entries[FS_DIRENT_MAX];
static int entry_count = 0;
static int selected_index = 0;
static int scroll_offset = 0;
static bool running = true;

/* ============================================================
   Helper: طباعة نص في موقع
   ============================================================ */
static void print_at(int row, int col, const char *str, int fg, int bg)
{
    vgacon_set_cursor(row, col);
    vgacon_print(str);
    (void)fg;
    (void)bg;
}

/* ============================================================
   Helper: رسم خط أفقي
   ============================================================ */
static void draw_hline(int row, int start, int end, char ch)
{
    int i;
    for (i = start; i <= end; i++) {
        vgacon_set_cursor(row, i);
        vgacon_putchar(ch);
    }
}

/* ============================================================
   Helper: رسم صندوق
   ============================================================ */
static void draw_box(int top, int left, int bottom, int right)
{
    int i;

    /* الزوايا */
    vgacon_set_cursor(top, left); vgacon_putchar('+');
    vgacon_set_cursor(top, right); vgacon_putchar('+');
    vgacon_set_cursor(bottom, left); vgacon_putchar('+');
    vgacon_set_cursor(bottom, right); vgacon_putchar('+');

    /* أفقي */
    draw_hline(top, left + 1, right - 1, '-');
    draw_hline(bottom, left + 1, right - 1, '-');

    /* عمودي */
    for (i = top + 1; i < bottom; i++) {
        vgacon_set_cursor(i, left); vgacon_putchar('|');
        vgacon_set_cursor(i, right); vgacon_putchar('|');
    }
}

/* ============================================================
   Helper: الحصول على أيقونة نوع الملف
   ============================================================ */
static const char *file_icon(uint8_t type)
{
    switch (type) {
    case FS_TYPE_DIR:  return "[D]";
    case FS_TYPE_LINK: return "[L]";
    default:           return "[F]";
    }
}

/* ============================================================
   Helper: حجم الملف كنص
   ============================================================ */
static void file_size_str(uint32_t size, char *buf, int buf_size)
{
    (void)buf_size;
    if (size < 1024) {
        buf[0] = size + '0';
        buf[1] = ' ';
        buf[2] = 'B';
        buf[3] = 0;
    } else if (size < 1024 * 1024) {
        buf[0] = (size / 1024) + '0';
        buf[1] = 'K';
        buf[2] = 0;
    } else {
        buf[0] = (size / (1024 * 1024)) + '0';
        buf[1] = 'M';
        buf[2] = 0;
    }
}

/* ============================================================
   تحميل محتوى المجلد الحالي
   ============================================================ */
static void load_directory(void)
{
    entry_count = fs_readdir(current_path, entries, FS_DIRENT_MAX);
    selected_index = 0;
    scroll_offset = 0;
}

/* ============================================================
   رسم رأس المستكشف
   ============================================================ */
static void draw_header(void)
{
    draw_hline(0, 0, 79, '=');

    const char *title = "<---- File Explorer ---->";
    int title_len = 0;
    while (title[title_len]) title_len++;
    int col = (80 - title_len) / 2;
    print_at(1, col, title, LIGHT_CYAN, BLACK);

    draw_hline(2, 0, 79, '=');

    /* المسار الحالي */
    char path_buf[80];
    path_buf[0] = ' ';
    path_buf[1] = 'P';
    path_buf[2] = 'a';
    path_buf[3] = 't';
    path_buf[4] = 'h';
    path_buf[5] = ':';
    path_buf[6] = ' ';
    int i;
    for (i = 0; current_path[i] && (7 + i) < 79; i++)
        path_buf[7 + i] = current_path[i];
    path_buf[7 + i] = '\0';
    print_at(3, 2, path_buf, YELLOW, BLACK);

    draw_hline(3, 0, 79, '-');
}

/* ============================================================
   رسم قائمة الملفات
   ============================================================ */
static void draw_file_list(void)
{
    int i;
    int visible_lines = FE_CONTENT_END - FE_CONTENT_ROW;
    int total_lines = entry_count;

    /* التأكد من أن العنصر المحدد مرئي */
    if (selected_index < scroll_offset)
        scroll_offset = selected_index;
    if (selected_index >= scroll_offset + visible_lines)
        scroll_offset = selected_index - visible_lines + 1;

    /* مسح منطقة المحتوى */
    int r, c;
    for (r = FE_CONTENT_ROW; r <= FE_CONTENT_END; r++) {
        for (c = FE_LEFT_MARGIN; c <= FE_RIGHT_MARGIN; c++) {
            vgacon_set_cursor(r, c);
            vgacon_putchar(' ');
        }
    }

    /* رسم الصندوق */
    draw_box(FE_CONTENT_ROW - 1, FE_LEFT_MARGIN - 1, FE_CONTENT_END + 1, FE_RIGHT_MARGIN + 1);

    /* طباعة الملفات */
    for (i = 0; i < visible_lines && (scroll_offset + i) < total_lines; i++) {
        int idx = scroll_offset + i;
        int row = FE_CONTENT_ROW + i;
        int col = FE_LEFT_MARGIN;

        fs_dirent_t *entry = &entries[idx];

        /* تحديد العنصر الحالي */
        if (idx == selected_index) {
            /* خلفية مضاءة */
            int j;
            for (j = FE_LEFT_MARGIN; j <= FE_RIGHT_MARGIN; j++) {
                vgacon_set_cursor(row, j);
                vgacon_putchar(' ');
            }
            print_at(row, col, ">>", BLACK, WHITE);
            col += 3;
        } else {
            print_at(row, col, "  ", LIGHT_GRAY, BLACK);
            col += 2;
        }

        /* أيقونة النوع */
        print_at(row, col, file_icon(entry->type), LIGHT_GREEN, BLACK);
        col += 4;

        /* اسم الملف */
        print_at(row, col, entry->name,
                 entry->type == FS_TYPE_DIR ? LIGHT_CYAN : LIGHT_GRAY, BLACK);
        col += 20;

        /* الحجم */
        if (entry->type != FS_TYPE_DIR) {
            char size_buf[8];
            file_size_str(entry->size, size_buf, 8);
            print_at(row, col, size_buf, DARK_GRAY, BLACK);
        }
    }

    /* مؤشر التمرير */
    if (total_lines > visible_lines) {
        int bar_height = FE_CONTENT_END - FE_CONTENT_ROW + 1;
        int bar_pos = (scroll_offset * bar_height) / total_lines;
        int bar_row = FE_CONTENT_ROW + bar_pos;
        vgacon_set_cursor(bar_row, FE_RIGHT_MARGIN + 1);
        vgacon_putchar('#');
    }
}

/* ============================================================
   رسم الفوتر
   ============================================================ */
static void draw_footer(void)
{
    draw_hline(FE_FOOTER_ROW, 0, 79, '=');

    const char *help = "Enter: Open  Up: ..  Arrows: Navigate  Esc: Exit";
    int len = 0;
    while (help[len]) len++;
    int col = (80 - len) / 2;
    print_at(FE_FOOTER_ROW + 1, col, help, LIGHT_GRAY, BLACK);
}

/* ============================================================
   الانتقال لمجلد أعلى
   ============================================================ */
static void go_up(void)
{
    /* إيجاد آخر / */
    int len = strlen(current_path);
    if (len <= 1)
        return;  /* نحن في الجذر */

    /* إزالة / الأخير إن وجد */
    if (current_path[len - 1] == '/')
        current_path[len - 1] = '\0';

    /* إيجاد / السابق */
    len = strlen(current_path);
    int i;
    for (i = len - 1; i >= 0; i--) {
        if (current_path[i] == '/') {
            current_path[i + 1] = '\0';
            break;
        }
    }

    if (strlen(current_path) == 0)
        strcpy(current_path, "/");

    load_directory();
}

/* ============================================================
   دخول مجلد
   ============================================================ */
static void enter_directory(const char *name)
{
    int len = strlen(current_path);

    /* إضافة / إذا لم يكن موجوداً */
    if (current_path[len - 1] != '/')
        current_path[len++] = '/';

    /* إضافة اسم المجلد */
    int i;
    for (i = 0; name[i] && (len + i) < 255; i++)
        current_path[len + i] = name[i];
    current_path[len + i] = '\0';

    load_directory();
}

/* ============================================================
   معالجة الإدخال من لوحة المفاتيح
   ============================================================ */
static void handle_input(uint8_t scancode)
{
    /* release code؟ */
    static bool release = false;
    if (scancode == 0xF0) {
        release = true;
        return;
    }
    if (release) {
        release = false;
        return;
    }

    switch (scancode) {
    case 0x48:  /* Up Arrow */
        if (selected_index > 0)
            selected_index--;
        break;

    case 0x50:  /* Down Arrow */
        if (selected_index < entry_count - 1)
            selected_index++;
        break;

    case 0x1C:  /* Enter */
        if (selected_index >= 0 && selected_index < entry_count) {
            fs_dirent_t *entry = &entries[selected_index];
            if (entry->type == FS_TYPE_DIR) {
                if (strcmp(entry->name, "..") == 0)
                    go_up();
                else if (strcmp(entry->name, ".") != 0)
                    enter_directory(entry->name);
            }
        }
        break;

    case 0x01:  /* Esc */
        running = false;
        break;

    case 0x4B:  /* Left Arrow - Go Up */
        go_up();
        break;
    }
}

/* ============================================================
   file_explorer_run - تشغيل مستكشف الملفات
   ============================================================ */
void file_explorer_run(void)
{
    /* تهيئة نظام الملفات */
    fs_init();

    /* تحميل الجذر */
    load_directory();

    /* حلقة المستكشف */
    while (running) {
        /* رسم الواجهة */
        vgacon_clear();
        draw_header();
        draw_file_list();
        draw_footer();

        /* معالجة الإدخال */
        if (inb(0x64) & 0x01) {
            uint8_t scancode = inb(0x60);
            handle_input(scancode);
        }

        /* تأخير بسيط */
        volatile int i;
        for (i = 0; i < 5000000; i++)
            ;
    }
}
