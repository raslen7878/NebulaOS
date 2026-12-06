/*
 *  NebulaOS Virtual Terminal Header
 *
 *  واجهة VT100 Terminal Emulator
 */

#ifndef NEBULA_VT_H
#define NEBULA_VT_H

#include "types.h"

/* ============================================================
   VT100 Constants (مستخرج من vt.c)
   ============================================================ */
#define NPAR 16  /* أقصى عدد معاملات في CSI sequence */

/* ============================================================
   VT Terminal API
   ============================================================ */

/* تهيئة VT */
int vt_init(void);

/* كتابة حرف مع معالجة escape sequences */
int vt_putchar(char c);

/* كتابة buffer كامل */
int vt_write(const char *buf, int count);

/* مسح الشاشة */
int vt_clear(void);

#endif /* NEBULA_VT_H */
