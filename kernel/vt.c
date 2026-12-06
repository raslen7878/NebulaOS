/*
 *  NebulaOS Virtual Terminal Driver
 *
 *  مستخرج من linux/drivers/tty/vt.c مع تبسيط هائل
 *  يحاكي VT100 terminal مع معالجة escape sequences
 */

#include "../include/vt.h"
#include "../include/vgacon.h"
#include "../include/string.h"

/* ============================================================
   VT100 State Machine (مستخرج من vt.c - do_con_trol)
   ============================================================ */

/* حالات parser */
#define ESnormal    0   /* وضع عادي */
#define ESesc       1   /* ESC تلقينا */
#define ESsquare    2   /* ESC [ تلقينا (CSI) */
#define ESnumber    3   /* رقم في CSI */
#define ESsemicol   4   /* فاصلة منقوطة في CSI */

/* ============================================================
   Internal State (مستخرج من vt.c - struct vc_data)
   ============================================================ */
static int state = ESnormal;      /* حالة الـ parser */
static int npar = 0;              /* عدد المعاملات */
static int par[NPAR];             /* المعاملات */
static int ques = 0;              /* هل هناك ? في CSI */

/* ============================================================
   VT100: تنفيذ أمر CSI
   (مستخرج من vt.c - csi_J, csi_K, csi_m, csi_H, csi_A, etc)
   ============================================================ */
static void execute_csi(char final_char)
{
    switch (final_char) {
    /* csi_J - مسح الشاشة */
    case 'J':
        if (par[0] == 2)
            vgacon_clear();
        break;

    /* csi_K - مسح السطر */
    case 'K':
        break;

    /* csi_m - تعيين الألوان/attributes */
    case 'm':
        if (npar == 0 || par[0] == 0) {
            /* إعادة تعيين */
            vgacon_print("\033[0m");
        } else if (par[0] == 1) {
            /* bold */
            vgacon_print("\033[1m");
        } else if (par[0] == 7) {
            /* reverse */
            vgacon_print("\033[7m");
        } else if (par[0] >= 30 && par[0] <= 37) {
            /* لون النص */
            vgacon_print("\033[30m");  /* placeholder */
        } else if (par[0] >= 40 && par[0] <= 47) {
            /* لون الخلفية */
            vgacon_print("\033[40m");  /* placeholder */
        }
        break;

    /* csi_H / csi_f - تحريك المؤشر */
    case 'H':
    case 'f':
        if (npar >= 2) {
            int row = par[0] ? par[0] - 1 : 0;
            int col = par[1] ? par[1] - 1 : 0;
            vgacon_set_cursor(row, col);
        }
        break;

    /* csi_A - تحريك لأعلى */
    case 'A':
        break;

    /* csi_B - تحريك لأسفل */
    case 'B':
        break;

    /* csi_C - تحريك لليمين */
    case 'C':
        break;

    /* csi_D - تحريك لليسار */
    case 'D':
        break;

    /* csi_S - scroll up */
    case 'S':
        if (npar >= 1 && par[0] > 0)
            vgacon_scroll(par[0]);
        break;
    }
}

/* ============================================================
   VT100 Parser (مستخرج من vt.c - do_con_write)
   ============================================================ */
int vt_putchar(char c)
{
    switch (state) {
    case ESnormal:
        if (c == 0x1b) {        /* ESC */
            state = ESesc;
            return c;
        } else if (c == '\n' || c == '\r' || c == '\t' || c == '\b') {
            vgacon_putchar(c);
            return c;
        } else if (c >= 0x20 && c < 0x7f) {
            /* حرف قابل للطباعة */
            vgacon_putchar(c);
            return c;
        }
        break;

    case ESesc:
        state = ESnormal;
        if (c == '[') {
            state = ESsquare;
            npar = 0;
            par[0] = 0;
            ques = 0;
        } else if (c == 'E') {
            /* NEL - Next Line */
            vgacon_putchar('\n');
        }
        break;

    case ESsquare:
        if (c == '?') {
            ques = 1;
            return c;
        }
        /* fallthrough */

    case ESnumber:
        if (c >= '0' && c <= '9') {
            par[npar] = par[npar] * 10 + (c - '0');
            state = ESnumber;
            return c;
        }

        if (c == ';') {
            npar++;
            if (npar < NPAR)
                par[npar] = 0;
            state = ESnumber;
            return c;
        }

        /* حرف نهائي - تنفيذ الأمر */
        state = ESnormal;
        execute_csi(c);
        break;

    case ESsemicol:
        state = ESnumber;
        if (c >= '0' && c <= '9') {
            par[npar] = c - '0';
            return c;
        }
        /* fallthrough */

    default:
        state = ESnormal;
        break;
    }

    return c;
}

/* ============================================================
   vt_write (مستخرج من tty_io.c - n_tty_write)
   ============================================================ */
int vt_write(const char *buf, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        vt_putchar(buf[i]);
    }
    return count;
}

/* ============================================================
   vt_init (مستخرج من vt.c - vt_console_init)
   ============================================================ */
int vt_init(void)
{
    state = ESnormal;
    npar = 0;
    ques = 0;

    /* تهيئة VGA */
    vgacon_init();

    return 0;
}

/* ============================================================
   vt_clear (مستخرج من vt.c - clrmem)
   ============================================================ */
int vt_clear(void)
{
    return vgacon_clear();
}
