/*
 *  NebulaOS Linker Script
 *
 *  يحدد أماكن الأقسام في الذاكرة
 *  يُحمل عند 0x100000 (1MB)
 */

OUTPUT_FORMAT("elf32-i386")
OUTPUT_ARCH("i386")
ENTRY(_start)

SECTIONS
{
    . = 0x100000;

    /* Boot stub - includes multiboot header */
    .text.boot : {
        *(.multiboot)
        *(.text.boot)
    }

    /* كود */
    .text : {
        *(.text)
    }

    /* بيانات قراءة فقط */
    .rodata : {
        *(.rodata)
        *(.rodata.*)
    }

    /* بيانات قراءة/كتابة */
    .data : {
        *(.data)
    }

    /* بيانات غير مهيئة */
    .bss : {
        __bss_start = .;
        *(.bss)
        *(COMMON)
        __bss_end = .;
    }

    _end = .;
}
