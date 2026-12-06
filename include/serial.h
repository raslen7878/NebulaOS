/*
 *  NebulaOS Serial Console
 */

#ifndef NEBULA_SERIAL_H
#define NEBULA_SERIAL_H

#include "types.h"

int serial_init(void);
int serial_is_ready(void);
void serial_putchar(char c);
void serial_write(const char *str);
void serial_write_line(const char *str);
void serial_write_hex(uint32_t value);
void serial_write_dec(uint32_t value);
int serial_has_input(void);
int serial_getchar_nonblock(char *c);

#endif /* NEBULA_SERIAL_H */
