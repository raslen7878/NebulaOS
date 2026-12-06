/*
 *  NebulaOS PIT - 8254 Programmable Interval Timer
 *
 *  Timer بتردد 100Hz (كل 10ms) - IRQ0
 *  يُستخدم للـ scheduling والـ uptime
 */

#include "../include/types.h"
#include "../include/io.h"

/* ============================================================
   PIT Ports (من 8254 datasheet)
   ============================================================ */
#define PIT_CHANNEL0  0x40
#define PIT_COMMAND   0x43

/* ============================================================
   PIT Configuration
   ============================================================ */
#define PIT_FREQUENCY     1193180   /* تردد الـ PIT الأصلي */
#define TIMER_FREQUENCY   100       /* 100Hz = كل 10ms */
#define TIMER_DIVISOR     (PIT_FREQUENCY / TIMER_FREQUENCY)

/* ============================================================
   Global State
   ============================================================ */
static volatile uint32_t g_ticks = 0;        /* عدد الـ ticks */
static volatile uint32_t g_seconds = 0;      /* الثواني المنقضية */

/* ============================================================
   Handler Pointers
   ============================================================ */
typedef void (*timer_callback_t)(uint32_t);
static timer_callback_t g_callbacks[8];
static int g_callback_count = 0;

/* ============================================================
   timer_register_callback - تسجيل callback للـ timer
   ============================================================ */
void timer_register_callback(timer_callback_t cb)
{
    if (g_callback_count < 8)
        g_callbacks[g_callback_count++] = cb;
}

/* ============================================================
   timer_handler - معالجة IRQ0
   ============================================================ */
void timer_handler(void *ignored)
{
    (void)ignored;

    g_ticks++;

    /* تحديث الثواني */
    if (g_ticks % TIMER_FREQUENCY == 0)
        g_seconds++;

    /* استدعاء callbacks */
    int i;
    for (i = 0; i < g_callback_count; i++) {
        if (g_callbacks[i])
            g_callbacks[i](g_ticks);
    }
}

/* ============================================================
   timer_init - تهيئة PIT
   ============================================================ */
void timer_init(void)
{
    uint32_t divisor = TIMER_DIVISOR;

    /* إرسال أمر التهيئة: channel 0, lobyte/hibyte, rate generator */
    outb(0x36, PIT_COMMAND);

    /* إرسال divisor (low byte ثم high byte) */
    outb((uint8_t)(divisor & 0xFF), PIT_CHANNEL0);
    outb((uint8_t)((divisor >> 8) & 0xFF), PIT_CHANNEL0);

    g_ticks = 0;
    g_seconds = 0;
}

/* ============================================================
   timer_get_ticks - عدد الـ ticks
   ============================================================ */
uint32_t timer_get_ticks(void)
{
    return g_ticks;
}

/* ============================================================
   timer_get_seconds - عدد الثواني
   ============================================================ */
uint32_t timer_get_seconds(void)
{
    return g_seconds;
}
