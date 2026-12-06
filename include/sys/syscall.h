#ifndef NEBULA_SYS_SYSCALL_H
#define NEBULA_SYS_SYSCALL_H

#include "../types.h"

#define MAX_SYSCALLS 256

typedef int (*syscall_fn_t)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

void syscall_init(void);
void syscall_register(int num, syscall_fn_t fn);
void syscall_handler(uint32_t *regs);

#endif /* NEBULA_SYS_SYSCALL_H */
