/*
 *  NebulaOS Context Switch Assembly
 *
 *  تبديل المهام - حفظ واستعادة السياق
 */

.global context_switch

/* ============================================================
   context_switch(uint32_t *old_sp, uint32_t *new_sp)
   
   [esp+4]  = old stack pointer (address to save to)
   [esp+8]  = new stack pointer (address to load from)
   ============================================================ */
context_switch:
    push %ebp
    mov %esp, %ebp

    /* حفظ السياق الحالي على stack */
    pushf               /* EFLAGS */
    push %eax
    push %ebx
    push %ecx
    push %edx
    push %esi
    push %edi
    push %ebp

    /* حفظ esp في old_sp */
    mov 8(%ebp), %eax   /* old_sp address */
    mov %esp, (%eax)    /* *old_sp = current esp */

    /* تحميل esp الجديد */
    mov 12(%ebp), %esp  /* new_sp */

    /* استعادة السياق الجديد */
    pop %ebp
    pop %edi
    pop %esi
    pop %edx
    pop %ecx
    pop %ebx
    pop %eax
    popf                /* EFLAGS */

    pop %ebp
    ret
