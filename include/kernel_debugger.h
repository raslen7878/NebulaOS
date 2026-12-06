/*
 *  NebulaOS Kernel Debugger Header
 *
 *  تعريفات أداة تصحيح الأخطاء في النواة
 */

#ifndef KERNEL_DEBUGGER_H
#define KERNEL_DEBUGGER_H

#include "types.h"
#include "regs.h"

/* Debugger functions */
void kernel_debugger_init(void);
void kernel_debugger_enter(struct regs *r);
void kernel_debugger_process_command(const char *command);
int kernel_debugger_is_active(void);

#endif /* KERNEL_DEBUGGER_H */