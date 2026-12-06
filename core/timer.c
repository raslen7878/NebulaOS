/*
 *  NebulaOS Timer System
 *
 *  نظام المؤقتات والتوقيت
 */

#include "timer.h"
#include "logging.h"
#include <stddef.h>
#include "io.h"
#include "system.h"

/* ============================================================
   Timer Structure
   ============================================================ */
typedef struct timer {
    uint32_t expires;
    uint32_t interval;
    void (*function)(void *data);
    void *data;
    int active;
    struct timer *next;
} timer_t;

/* ============================================================
   Global Timer State
   ============================================================ */
#define TIMER_FREQUENCY 1000  /* 1 kHz */
#define MAX_TIMERS 64

static timer_t *g_timer_list = NULL;
static uint32_t g_jiffies = 0;
static uint32_t g_timer_ticks = 0;

/* Timer callback support */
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
   timer_init - تهيئة نظام المؤقتات
   ============================================================ */
void timer_init(void)
{
    g_timer_list = NULL;
    g_jiffies = 0;
    g_timer_ticks = 0;

    /* Set up PIT for 1 kHz */
    outb(0x43, 0x36); /* Channel 0, mode 3, binary */
    uint16_t divisor = 1193182 / TIMER_FREQUENCY;
    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);

    /* Enable timer interrupts */
    /* interrupts_enable_timer(); */

    logging_log(LOG_INFO, LOG_KERN, "Timer system initialized");
}

/* ============================================================
   timer_get_ticks - الحصول على عدد التكتيكات
   ============================================================ */
uint32_t timer_get_ticks(void)
{
    return g_jiffies;
}

/* ============================================================
   timer_get_seconds - الحصول على الوقت بالثواني
   ============================================================ */
uint32_t timer_get_seconds(void)
{
    return g_jiffies / TIMER_FREQUENCY;
}

/* ============================================================
   timer_get_milliseconds - الحصول على الوقت بالملي ثانية
   ============================================================ */
uint32_t timer_get_milliseconds(void)
{
    return g_jiffies;
}

/* ============================================================
   timer_add_timer - إضافة مؤقت
   ============================================================ */
int timer_add_timer(uint32_t expires, uint32_t interval,
                   void (*function)(void *data), void *data)
{
    timer_t *timer;
    timer_t *prev = NULL;
    timer_t *curr = g_timer_list;

    /* Allocate timer */
    timer = (timer_t*)kmalloc(sizeof(timer_t));
    if (!timer) {
        logging_log(LOG_ERR, LOG_KERN, "Failed to allocate timer");
        return -1;
    }

    /* Initialize timer */
    timer->expires = g_jiffies + expires;
    timer->interval = interval;
    timer->function = function;
    timer->data = data;
    timer->active = 1;
    timer->next = NULL;

    /* Insert in sorted order */
    while (curr && curr->expires <= timer->expires) {
        prev = curr;
        curr = curr->next;
    }

    if (prev) {
        prev->next = timer;
    } else {
        g_timer_list = timer;
    }
    timer->next = curr;

    logging_log(LOG_DEBUG, LOG_KERN, "Timer added");

    return 0;
}

/* ============================================================
   timer_del_timer - حذف مؤقت
   ============================================================ */
int timer_del_timer(void (*function)(void *data), void *data)
{
    timer_t *prev = NULL;
    timer_t *curr = g_timer_list;

    while (curr) {
        if (curr->function == function && curr->data == data) {
            if (prev) {
                prev->next = curr->next;
            } else {
                g_timer_list = curr->next;
            }

            kfree(curr);
            logging_log(LOG_DEBUG, LOG_KERN, "Timer deleted");
            return 0;
        }

        prev = curr;
        curr = curr->next;
    }

    logging_log(LOG_WARNING, LOG_KERN, "Timer not found for deletion");
    return -1;
}

/* ============================================================
   timer_modify_timer - تعديل مؤقت
   ============================================================ */
int timer_modify_timer(void (*function)(void *data), void *data,
                      uint32_t new_expires, uint32_t new_interval)
{
    timer_t *curr = g_timer_list;

    while (curr) {
        if (curr->function == function && curr->data == data) {
            curr->expires = g_jiffies + new_expires;
            curr->interval = new_interval;

            /* Re-sort the timer */
            timer_del_timer(function, data);
            return timer_add_timer(new_expires, new_interval, function, data);
        }

        curr = curr->next;
    }

    logging_log(LOG_WARNING, LOG_KERN, "Timer not found for modification");
    return -1;
}

/* ============================================================
   timer_handler - معالج المؤقت (يتم استدعاؤه من ISR)
   ============================================================ */
void timer_handler(void *ignored)
{
    timer_t *curr;
    timer_t *next;

    g_jiffies++;
    g_timer_ticks++;

    /* Call registered callbacks */
    int i;
    for (i = 0; i < g_callback_count; i++) {
        if (g_callbacks[i])
            g_callbacks[i](g_timer_ticks);
    }

    /* Check for expired timers */
    curr = g_timer_list;
    while (curr && curr->expires <= g_jiffies) {
        next = curr->next;

        /* Call timer function */
        if (curr->function) {
            curr->function(curr->data);
        }

        /* Reschedule if interval timer */
        if (curr->interval > 0 && curr->active) {
            curr->expires = g_jiffies + curr->interval;
            /* Keep in list - will be resorted later if needed */
        } else {
            /* Remove one-shot timer */
            timer_del_timer(curr->function, curr->data);
        }

        curr = next;
    }
}

/* ============================================================
   timer_sleep - نوم لفترة معينة
   ============================================================ */
void timer_sleep(uint32_t milliseconds)
{
    uint32_t start = timer_get_ticks();
    uint32_t end = start + milliseconds;

    while (timer_get_ticks() < end) {
        /* Busy wait - in real implementation, this would yield */
        __asm__ volatile("nop");
    }
}

/* ============================================================
   timer_udelay - تأخير دقيق بالميكرو ثانية
   ============================================================ */
void timer_udelay(uint32_t microseconds)
{
    uint32_t start = timer_get_ticks() * 1000; /* Convert to microseconds */
    uint32_t end = start + microseconds;

    while ((timer_get_ticks() * 1000) < end) {
        __asm__ volatile("nop");
    }
}

/* ============================================================
   timer_get_timer_count - عدد المؤقتات النشطة
   ============================================================ */
int timer_get_timer_count(void)
{
    int count = 0;
    timer_t *curr = g_timer_list;

    while (curr) {
        count++;
        curr = curr->next;
    }

    return count;
}

/* ============================================================
   timer_list_timers - عرض قائمة المؤقتات
   ============================================================ */
void timer_list_timers(void)
{
    timer_t *curr = g_timer_list;

    logging_log(LOG_INFO, LOG_KERN, "Active timers:");

    while (curr) {
        logging_vlog(LOG_INFO, LOG_KERN, "  Expires: %u, Interval: %u, Active: %d",
                    curr->expires, curr->interval, curr->active);
        curr = curr->next;
    }
}

/* ============================================================
   timer_get_frequency - تردد المؤقت
   ============================================================ */
uint32_t timer_get_frequency(void)
{
    return TIMER_FREQUENCY;
}

/* ============================================================
   timer_get_uptime - وقت التشغيل
   ============================================================ */
uint32_t timer_get_uptime(void)
{
    return g_jiffies / TIMER_FREQUENCY;
}

/* ============================================================
   timer_reset - إعادة تعيين المؤقت
   ============================================================ */
void timer_reset(void)
{
    timer_t *curr = g_timer_list;
    timer_t *next;

    /* Free all timers */
    while (curr) {
        next = curr->next;
        kfree(curr);
        curr = next;
    }

    g_timer_list = NULL;
    g_jiffies = 0;
    g_timer_ticks = 0;

    logging_log(LOG_INFO, LOG_KERN, "Timer system reset");
}