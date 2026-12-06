/*
 * NebulaOS Standard I/O Implementation
 * Basic printf and string functions
 */

#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>
#include "../include/stdio.h"
#include "../include/string.h"
#include "../include/vgacon.h"

static int append_char(char *str, size_t size, int *len, char c)
{
    if (*len + 1 < (int)size) {
        str[*len] = c;
    }
    (*len)++;
    return 1;
}

static int append_string(char *str, size_t size, int *len, const char *s)
{
    int count = 0;
    while (*s) {
        append_char(str, size, len, *s++);
        count++;
    }
    return count;
}

static void format_int(char *str, size_t size, int *len, int num)
{
    char buf[16];
    int i = 0;
    unsigned int value = (num < 0) ? -num : num;

    if (num == 0) {
        append_char(str, size, len, '0');
        return;
    }

    if (num < 0) {
        append_char(str, size, len, '-');
    }

    while (value > 0) {
        buf[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i > 0) {
        append_char(str, size, len, buf[--i]);
    }
}

static void format_hex(char *str, size_t size, int *len, int num)
{
    char buf[16];
    int i = 0;
    unsigned int value = (unsigned int)num;

    if (value == 0) {
        append_char(str, size, len, '0');
        return;
    }

    while (value > 0) {
        int digit = value % 16;
        buf[i++] = digit < 10 ? '0' + digit : 'a' + (digit - 10);
        value /= 16;
    }

    while (i > 0) {
        append_char(str, size, len, buf[--i]);
    }
}

static void format_float(char *str, size_t size, int *len, double value, int precision)
{
    if (precision < 0) precision = 6;
    if (value < 0.0) {
        append_char(str, size, len, '-');
        value = -value;
    }

    int whole = (int)value;
    format_int(str, size, len, whole);
    append_char(str, size, len, '.');

    double frac = value - whole;
    for (int i = 0; i < precision; i++) {
        frac *= 10.0;
        int digit = (int)frac;
        append_char(str, size, len, '0' + digit);
        frac -= digit;
    }
}

int vsnprintf(char *str, size_t size, const char *format, va_list args)
{
    int len = 0;

    while (*format) {
        if (*format == '%') {
            format++;
            int precision = -1;
            if (*format == '.') {
                format++;
                precision = 0;
                while (*format >= '0' && *format <= '9') {
                    precision = precision * 10 + (*format - '0');
                    format++;
                }
            }
            if (*format == 'd') {
                int num = va_arg(args, int);
                format_int(str, size, &len, num);
            } else if (*format == 's') {
                char *s = va_arg(args, char *);
                append_string(str, size, &len, s);
            } else if (*format == 'x') {
                int num = va_arg(args, int);
                format_hex(str, size, &len, num);
            } else if (*format == 'f') {
                double num = va_arg(args, double);
                format_float(str, size, &len, num, precision);
            } else if (*format == '%') {
                append_char(str, size, &len, '%');
            } else {
                append_char(str, size, &len, '%');
                append_char(str, size, &len, *format);
            }
            if (*format) format++;
        } else {
            append_char(str, size, &len, *format++);
        }
    }

    if (size > 0) {
        if (len >= (int)size) {
            str[size - 1] = '\0';
        } else {
            str[len] = '\0';
        }
    }

    return len;
}

int snprintf(char *str, size_t size, const char *format, ...)
{
    va_list args;
    int len;

    va_start(args, format);
    len = vsnprintf(str, size, format, args);
    va_end(args);

    return len;
}

int sprintf(char *str, const char *format, ...)
{
    va_list args;
    int len;

    va_start(args, format);
    len = vsnprintf(str, SIZE_MAX, format, args);
    va_end(args);

    return len;
}

int printf(const char *format, ...)
{
    va_list args;
    char buffer[256];
    int len;

    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    vgacon_print(buffer);
    return len;
}

int puts(const char *str)
{
    vgacon_print(str);
    vgacon_putchar('\n');
    return strlen(str) + 1;
}

int atoi(const char *str)
{
    int result = 0;
    int sign = 1;

    while (*str == ' ') str++;

    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }

    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }

    return sign * result;
}
