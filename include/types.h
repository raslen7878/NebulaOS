/*
 *  NebulaOS Types - Basic Types
 */

#ifndef NEBULA_TYPES_H
#define NEBULA_TYPES_H

/* Integer types */
typedef signed char         int8_t;
typedef unsigned char       uint8_t;
typedef signed short        int16_t;
typedef unsigned short      uint16_t;
typedef signed int          int32_t;
typedef unsigned int        uint32_t;
typedef signed long long    int64_t;
typedef unsigned long long  uint64_t;

#ifndef bool
typedef int                 bool;
#endif
#ifndef true
#define true  1
#endif
#ifndef false
#define false 0
#endif

typedef uint32_t            size_t;
typedef int32_t             ssize_t;

typedef struct regs {
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t ebp;
    uint32_t esp;
    uint32_t eip;
    uint32_t cs;
    uint32_t ds;
    uint32_t es;
    uint32_t fs;
    uint32_t gs;
    uint32_t ss;
    uint32_t eflags;
} regs_t;

/* VGA card types (من vgacon.c) */
#define VIDEO_TYPE_MDA      0x10    /* Monochrome */
#define VIDEO_TYPE_CGA      0x11    /* CGA */
#define VIDEO_TYPE_EGAM     0x20    /* EGA Mono */
#define VIDEO_TYPE_EGAC     0x21    /* EGA Color */
#define VIDEO_TYPE_VGAC     0x22    /* VGA Color */

/* VGA Colors */
#define BLACK               0
#define BLUE                1
#define GREEN               2
#define CYAN                3
#define RED                 4
#define MAGENTA             5
#define BROWN               6
#define LIGHT_GRAY          7
#define DARK_GRAY           8
#define LIGHT_BLUE          9
#define LIGHT_GREEN         10
#define LIGHT_CYAN          11
#define LIGHT_RED           12
#define LIGHT_MAGENTA       13
#define YELLOW              14
#define WHITE               15

#endif /* NEBULA_TYPES_H */
