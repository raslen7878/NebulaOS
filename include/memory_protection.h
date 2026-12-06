/*
 *  NebulaOS Memory Protection Header
 *
 *  تعريفات حماية الذاكرة بين العمليات
 */

#ifndef MEMORY_PROTECTION_H
#define MEMORY_PROTECTION_H

#include "types.h"
#include "process.h"

/* Memory protection flags */
#define MEM_PROT_NONE       0x00
#define MEM_PROT_READ       0x01
#define MEM_PROT_WRITE      0x02
#define MEM_PROT_EXEC       0x04
#define MEM_PROT_USER       0x08

/* Memory protection functions */
int memory_protection_init(void);
int memory_protect_process(int pid);
int memory_validate_access(void *addr, size_t size, int write);
void memory_page_fault_handler(struct regs *r, uint32_t error_code);
int memory_handle_user_page_fault(process_t *proc, uint32_t addr);
int memory_isolate_processes(int pid1, int pid2);
int memory_share_region(int pid1, int pid2, void *addr, size_t size);
int memory_protect_region(void *addr, size_t size, int protection);

#endif /* MEMORY_PROTECTION_H */
