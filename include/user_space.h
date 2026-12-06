/*
 *  NebulaOS User Space Header
 *
 *  تعريفات فضاء المستخدم ووظائف kernel/user mode separation
 */

#ifndef USER_SPACE_H
#define USER_SPACE_H

#include "types.h"
#include "process.h"

/* User space memory layout */
#define USER_CODE_START     0x400000         /* 4MB user code start */
#define USER_STACK_START    0xBFFFF000       /* User stack top */
#define USER_HEAP_START     0x60000000       /* User heap start */
#define KERNEL_SPACE_START  0xC0000000       /* Kernel space start */

/* User space functions */
int user_space_init(void);
int user_process_create(const char *filename, void *entry_point);
void user_switch_to_user_mode(process_t *proc);
void user_syscall_handler(struct regs *r);
int user_validate_pointer(void *ptr);
void* user_allocate_heap(size_t size);
int user_copy_from_user(void *kernel_dest, const void *user_src, size_t size);
int user_copy_to_user(void *user_dest, const void *kernel_src, size_t size);

#endif /* USER_SPACE_H */