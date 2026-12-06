/*
 *  NebulaOS Keyboard Header
 */

#ifndef NEBULA_KEYBOARD_H
#define NEBULA_KEYBOARD_H

#include "types.h"

/* تهيئة لوحة المفاتيح */
int kbd_init(void);

/* معالجة scan code */
int kbd_handle_scancode(uint8_t scancode);

/* IRQ1 Handler */
void keyboard_irq_handler(void *ignored);

/* قراءة حرف مترجم من buffer */
int kbd_getchar_nonblock(char *out_char);

#endif /* NEBULA_KEYBOARD_H */
