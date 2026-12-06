/*
 *  NebulaOS ELF Loader Header
 */

#ifndef NEBULA_ELF_H
#define NEBULA_ELF_H

#include "../types.h"

/* ============================================================
   ELF Info Structure
   ============================================================ */
typedef struct {
    uint32_t entry;     /* Entry point */
    uint16_t type;      /* 2=EXEC, 3=DYN */
    uint16_t machine;   /* 3=x86 */
    uint16_t phnum;     /* Program headers */
    uint16_t shnum;     /* Section headers */
} elf_info_t;

/* ============================================================
   API
   ============================================================ */

/* تحميل ملف ELF */
int elf_load(const char *path, uint32_t *entry_point);

/* الحصول على معلومات ELF */
int elf_get_info(const char *path, elf_info_t *info);

/* تحميل وتشغيل كمهمة جديدة */
int elf_execute(const char *path);

/* عرض الأقسام */
int elf_list_sections(const char *path);

#endif /* NEBULA_ELF_H */
