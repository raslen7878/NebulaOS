/*
 * NebulaOS Standard I/O
 * Basic printf and string functions
 */

#ifndef NEBULA_STDIO_H
#define NEBULA_STDIO_H

#include <types.h>

/* Basic I/O functions */
int sprintf(char *str, const char *format, ...);
int snprintf(char *str, size_t size, const char *format, ...);
int printf(const char *format, ...);
int puts(const char *str);

/* String to number conversion */
int atoi(const char *str);

#endif /* NEBULA_STDIO_H */
