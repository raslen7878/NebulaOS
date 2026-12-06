/*
 *  NebulaOS ELF Loader
 *
 *  تحميل وتشغيل ملفات ELF
 *  مستخرج من linux/fs/binfmt_elf.c
 */

#include "../include/loader/elf.h"
#include "../include/system.h"
#include "../include/fs.h"
#include "../include/fs_fat32.h"
#include "../include/disk/ata.h"
#include "../include/string.h"
#include "../include/process.h"
#include "../include/vgacon.h"

/* ============================================================
   ELF Structures (من ELF spec)
   ============================================================ */

/* ELF Header */
typedef struct {
    uint8_t  e_ident[16];    /* ELF magic + info */
    uint16_t e_type;         /* 2=EXEC, 3=DYN */
    uint16_t e_machine;      /* 3=x86 */
    uint32_t e_version;
    uint32_t e_entry;        /* Entry point */
    uint32_t e_phoff;        /* Program header offset */
    uint32_t e_shoff;        /* Section header offset */
    uint32_t e_flags;
    uint16_t e_ehsize;       /* ELF header size */
    uint16_t e_phentsize;    /* Program header entry size */
    uint16_t e_phnum;        /* Number of program headers */
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} __attribute__((packed)) elf32_ehdr_t;

/* Program Header */
typedef struct {
    uint32_t p_type;         /* 1=LOAD, 2=DYNAMIC, 3=INTERP */
    uint32_t p_offset;       /* Offset in file */
    uint32_t p_vaddr;        /* Virtual address */
    uint32_t p_paddr;
    uint32_t p_filesz;       /* Size in file */
    uint32_t p_memsz;        /* Size in memory */
    uint32_t p_flags;        /* 1=X, 2=W, 4=R */
    uint32_t p_align;
} __attribute__((packed)) elf32_phdr_t;

/* Section Header */
typedef struct {
    uint32_t sh_name;
    uint32_t sh_type;
    uint32_t sh_flags;
    uint32_t sh_addr;
    uint32_t sh_offset;
    uint32_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint32_t sh_addralign;
    uint32_t sh_entsize;
} __attribute__((packed)) elf32_shdr_t;

/* ============================================================
   ELF Constants
   ============================================================ */
#define ELF_MAGIC       0x464C457F  /* "\x7FELF" */
#define ELF_TYPE_EXEC   2
#define ELF_TYPE_DYN    3
#define ELF_MACHINE_X86 3

#define PT_LOAD         1   /* Loadable segment */
#define PT_DYNAMIC      2   /* Dynamic linking */
#define PT_INTERP       3   /* Interpreter */

#define PF_X            1   /* Execute */
#define PF_W            2   /* Write */
#define PF_R            4   /* Read */

/* ============================================================
   Global State
   ============================================================ */
static uint8_t g_elf_buffer[65536];  /* 64KB buffer for ELF file */

/* ============================================================
   Helper: التحقق من ELF validity
   ============================================================ */
static int elf_validate(elf32_ehdr_t *hdr)
{
    /* Magic number */
    if (*(uint32_t *)hdr->e_ident != ELF_MAGIC)
        return -1;

    /* 32-bit ELF */
    if (hdr->e_ident[4] != 1)  /* EI_CLASS */
        return -2;

    /* x86 architecture */
    if (hdr->e_machine != ELF_MACHINE_X86)
        return -3;

    /* Executable or shared object */
    if (hdr->e_type != ELF_TYPE_EXEC && hdr->e_type != ELF_TYPE_DYN)
        return -4;

    return 0;
}

/* ============================================================
   Helper: تحميل segment إلى الذاكرة
   ============================================================ */
static int elf_load_segment(uint32_t file_offset, uint32_t file_size,
                             uint32_t mem_addr, uint32_t mem_size)
{
    /* حساب موقع القطاع في الملف */
    uint32_t *dest = (uint32_t *)mem_addr;
    uint32_t *src = (uint32_t *)(g_elf_buffer + file_offset);

    /* نسخ البيانات من الملف */
    uint32_t copy_size = file_size;
    if (copy_size > mem_size)
        copy_size = mem_size;

    memcpy(dest, src, copy_size);

    /* ملء الباقي بصفر (.bss) */
    if (mem_size > copy_size) {
        uint8_t *bss_start = (uint8_t *)dest + copy_size;
        memset(bss_start, 0, mem_size - copy_size);
    }

    return 0;
}

/* ============================================================
   elf_load - تحميل ملف ELF
   (مستخرج من binfmt_elf.c - load_elf_binary)
   ============================================================ */
int elf_load(const char *path, uint32_t *entry_point)
{
    elf32_ehdr_t *hdr;
    int ret;
    int i;

    /* قراءة الملف من القرص */
    ret = fat32_read_file(path, (char *)g_elf_buffer, sizeof(g_elf_buffer));
    if (ret < 0)
        return -1;  /* ملف غير موجود */

    hdr = (elf32_ehdr_t *)g_elf_buffer;

    /* التحقق من ELF */
    ret = elf_validate(hdr);
    if (ret < 0)
        return ret;

    /* تحميل program headers */
    elf32_phdr_t *phdrs = (elf32_phdr_t *)(g_elf_buffer + hdr->e_phoff);

    for (i = 0; i < hdr->e_phnum; i++) {
        elf32_phdr_t *phdr = &phdrs[i];

        /* تحميل القطاعات القابلة للتحميل فقط */
        if (phdr->p_type == PT_LOAD) {
            ret = elf_load_segment(phdr->p_offset, phdr->p_filesz,
                                   phdr->p_vaddr, phdr->p_memsz);
            if (ret < 0)
                return ret;
        }
    }

    /* إعادة entry point */
    if (entry_point)
        *entry_point = hdr->e_entry;

    return 0;
}

/* ============================================================
   elf_get_info - الحصول على معلومات ملف ELF
   ============================================================ */
int elf_get_info(const char *path, elf_info_t *info)
{
    elf32_ehdr_t *hdr;
    int ret;

    ret = fat32_read_file(path, (char *)g_elf_buffer, sizeof(g_elf_buffer));
    if (ret < 0)
        return -1;

    hdr = (elf32_ehdr_t *)g_elf_buffer;

    if (elf_validate(hdr) < 0)
        return -2;

    info->entry = hdr->e_entry;
    info->type = hdr->e_type;
    info->machine = hdr->e_machine;
    info->phnum = hdr->e_phnum;

    return 0;
}

/* ============================================================
   elf_execute - تحميل وتشغيل ملف ELF كمهمة جديدة
   ============================================================ */
int elf_execute(const char *path)
{
    uint32_t entry;
    int ret;

    /* تحميل ELF */
    ret = elf_load(path, &entry);
    if (ret < 0)
        return ret;

    return process_create((void (*)(void))entry, DEFAULT_STACK_SIZE);
}

/* ============================================================
   elf_list_sections - عرض أقسام ملف ELF
   ============================================================ */
int elf_list_sections(const char *path)
{
    elf32_ehdr_t *hdr;
    elf32_shdr_t *shdrs;
    int ret;
    int i;

    ret = fat32_read_file(path, (char *)g_elf_buffer, sizeof(g_elf_buffer));
    if (ret < 0)
        return -1;

    hdr = (elf32_ehdr_t *)g_elf_buffer;

    if (elf_validate(hdr) < 0)
        return -2;

    /* قراءة section headers */
    shdrs = (elf32_shdr_t *)(g_elf_buffer + hdr->e_shoff);

    /* طباعة المعلومات */
    vgacon_set_cursor(10, 10);
    vgacon_print("ELF Sections:");
    
    int row = 12;
    for (i = 0; i < hdr->e_shnum; i++) {
        vgacon_set_cursor(row, 12);

        const char *type_str;
        switch (shdrs[i].sh_type) {
            case 0: type_str = "NULL"; break;
            case 1: type_str = "PROGBITS"; break;
            case 2: type_str = "SYMTAB"; break;
            case 3: type_str = "STRTAB"; break;
            case 8: type_str = "NOBITS"; break;
            default: type_str = "OTHER"; break;
        }

        /* طباعة بسيطة */
        vgacon_print(type_str);
        row++;
    }

    return hdr->e_shnum;
}
