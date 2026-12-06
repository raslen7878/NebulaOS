/*
 *  NebulaOS Complete System Calls Header
 *
 *  تعريفات استدعاءات النظام الكاملة
 */

#ifndef SYSCALLS_COMPLETE_H
#define SYSCALLS_COMPLETE_H

#include "types.h"
#include "regs.h"

/* System call dispatcher */
void syscall_dispatch(struct regs *r);

#endif /* SYSCALLS_COMPLETE_H */