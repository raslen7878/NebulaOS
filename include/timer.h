/*
 *  NebulaOS Timer System Header
 *
 *  تعريفات نظام المؤقتات والتوقيت
 */

#ifndef TIMER_H
#define TIMER_H

#include "types.h"

/* Timer functions */
void timer_init(void);
uint32_t timer_get_ticks(void);
uint32_t timer_get_seconds(void);
uint32_t timer_get_milliseconds(void);
int timer_add_timer(uint32_t expires, uint32_t interval,
                   void (*function)(void *data), void *data);
int timer_del_timer(void (*function)(void *data), void *data);
int timer_modify_timer(void (*function)(void *data), void *data,
                      uint32_t new_expires, uint32_t new_interval);
void timer_handler(void *ignored);
void timer_sleep(uint32_t milliseconds);
void timer_udelay(uint32_t microseconds);
int timer_get_timer_count(void);
void timer_list_timers(void);
uint32_t timer_get_frequency(void);
uint32_t timer_get_uptime(void);
void timer_reset(void);

#endif /* TIMER_H */