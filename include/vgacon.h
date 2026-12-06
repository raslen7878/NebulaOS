/*
 *  NebulaOS VGA Console Header
 *
 *  واجهة درايفر VGA Text Mode
 */

#ifndef NEBULA_VGACON_H
#define NEBULA_VGACON_H

#include "types.h"

/* ============================================================
   VGA Console API
   ============================================================ */

/* تهيئة VGA console */
int vgacon_init(void);

/* كتابة حرف واحد */
int vgacon_putchar(char c);

/* كتابة buffer كامل */
int vgacon_write(const char *buf, int count);

/* كتابة string */
int vgacon_print(const char *str);
void vgacon_print_int(int num);
void vgacon_print_hex(uint32_t num);
void vgacon_print_hex_byte(uint8_t num);

/* مسح الشاشة */
int vgacon_clear(void);

/* تحريك المؤشر */
int vgacon_set_cursor(int row, int col);

/* تمرير الشاشة */
int vgacon_scroll(int lines);

/* إظهار/إخفاء الشاشة */
int vgacon_blank(int blank);

#endif /* NEBULA_VGACON_H */
