/*
 *  NebulaOS Syscalls
 *
 *  واجهة النظام - System Call Interface
 *  مستخرج من linux/arch/x86/entry/syscalls/syscall_32.tbl + linux/kernel/sys.c
 */

#include "../include/sys/syscall.h"
#include "../include/system.h"
#include "../include/fs.h"
#include "../include/vgacon.h"
#include "../include/sched/scheduler.h"
#include "../include/process.h"
#include "../include/ipc.h"

#define NULL ((void*)0)

/* ============================================================
   Syscall Numbers (من syscall_32.tbl)
   ============================================================ */
#define SYS_exit        1
#define SYS_fork        2
#define SYS_read        3
#define SYS_write       4
#define SYS_open        5
#define SYS_close       6
#define SYS_getpid      20
#define SYS_getppid     64
#define SYS_wait        7
#define SYS_execve      11
#define SYS_pipe        42
#define SYS_shmget      29
#define SYS_shmat       30
#define SYS_shmdt       31
#define SYS_shmctl      32
#define SYS_msgget      33
#define SYS_msgsnd      34
#define SYS_msgrcv      35
#define SYS_msgctl      36
#define SYS_semget      37
#define SYS_semop       38
#define SYS_semctl      39
#define SYS_time        13
#define SYS_gettimeofday 78
#define SYS_brk         45
#define SYS_uname       122

/* ============================================================
   Syscall Handler
   ============================================================ */
typedef int (*syscall_fn_t)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static syscall_fn_t syscall_table[MAX_SYSCALLS];

/* ============================================================
   Implementation Functions
   ============================================================ */

/* SYS_write - كتابة إلى stdout */
static int sys_write(uint32_t fd, uint32_t buf, uint32_t count, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;

    if (fd == 1) {  /* stdout */
        return vgacon_write((const char *)buf, count);
    }

    return -1;  /* fd غير معروف */
}

/* SYS_read - قراءة من stdin */
static int sys_read(uint32_t fd, uint32_t buf, uint32_t count, uint32_t a3, uint32_t a4)
{
    (void)fd; (void)buf; (void)count; (void)a3; (void)a4;
    /* في الواقع: قراءة من keyboard buffer */
    return 0;
}

/* SYS_exit - إنهاء عملية */
static int sys_exit(uint32_t status, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a1; (void)a2; (void)a3; (void)a4;
    process_exit((int)status);
    return 0;
}

/* SYS_getpid - الحصول على PID */
static int sys_getpid(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return process_getpid();
}

/* SYS_fork - إنشاء عملية ابن */
static int sys_fork(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return process_fork();
}

/* SYS_getppid - الحصول على PPID */
static int sys_getppid(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return process_getppid();
}

/* SYS_wait - انتظار العمليات الأبناء */
static int sys_wait(uint32_t status_ptr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    int exit_code;
    (void)a1; (void)a2; (void)a3; (void)a4;
    exit_code = process_wait(-1);
    if ((int *)status_ptr && exit_code >= 0) {
        *(int *)status_ptr = exit_code;
    }
    return exit_code;
}

/* SYS_execve - تنفيذ برنامج جديد */
static int sys_execve(uint32_t filename, uint32_t argv, uint32_t envp, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return process_execve((const char *)filename, (char *const *)argv, (char *const *)envp);
}

/* SYS_pipe - إنشاء pipe */
static int sys_pipe(uint32_t pipefd_ptr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a1; (void)a2; (void)a3; (void)a4;
    return ipc_pipe((int *)pipefd_ptr);
}

/* SYS_shmget - إنشاء أو الحصول على shared memory segment */
static int sys_shmget(uint32_t key, uint32_t size, uint32_t shmflg, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return ipc_shmget(key, size, shmflg);
}

/* SYS_shmat - ربط shared memory segment */
static int sys_shmat(uint32_t shmid, uint32_t shmaddr, uint32_t shmflg, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return (int)ipc_shmat(shmid, (const void *)shmaddr, shmflg);
}

/* SYS_shmdt - إلغاء ربط shared memory segment */
static int sys_shmdt(uint32_t shmaddr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a1; (void)a2; (void)a3; (void)a4;
    return ipc_shmdt((const void *)shmaddr);
}

/* SYS_shmctl - التحكم في shared memory segment */
static int sys_shmctl(uint32_t shmid, uint32_t cmd, uint32_t buf, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return ipc_shmctl(shmid, cmd, (void *)buf);
}

/* SYS_msgget - إنشاء أو الحصول على message queue */
static int sys_msgget(uint32_t key, uint32_t msgflg, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a2; (void)a3; (void)a4;
    return ipc_msgget(key, msgflg);
}

/* SYS_msgsnd - إرسال رسالة */
static int sys_msgsnd(uint32_t msqid, uint32_t msgp, uint32_t msgsz, uint32_t msgflg, uint32_t a4)
{
    (void)a4;
    return ipc_msgsnd(msqid, (const void *)msgp, msgsz, msgflg);
}

/* SYS_msgrcv - استقبال رسالة */
static int sys_msgrcv(uint32_t msqid, uint32_t msgp, uint32_t msgsz, uint32_t msgtyp, uint32_t msgflg)
{
    return ipc_msgrcv(msqid, (void *)msgp, msgsz, (long)msgtyp, msgflg);
}

/* SYS_msgctl - التحكم في message queue */
static int sys_msgctl(uint32_t msqid, uint32_t cmd, uint32_t buf, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return ipc_msgctl(msqid, cmd, (void *)buf);
}

/* SYS_semget - إنشاء أو الحصول على semaphore */
static int sys_semget(uint32_t key, uint32_t nsems, uint32_t semflg, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return ipc_semget(key, nsems, semflg);
}

/* SYS_semop - عمليات semaphore */
static int sys_semop(uint32_t semid, uint32_t sops, uint32_t nsops, uint32_t a3, uint32_t a4)
{
    (void)a3; (void)a4;
    return ipc_semop(semid, (void *)sops, nsops);
}

/* SYS_semctl - التحكم في semaphore */
static int sys_semctl(uint32_t semid, uint32_t semnum, uint32_t cmd, uint32_t arg, uint32_t a4)
{
    (void)a4;
    return ipc_semctl(semid, semnum, cmd, (void *)arg);
}

/* SYS_time - الوقت الحالي */
static int sys_time(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return timer_get_seconds();
}

/* SYS_brk - تغيير heap */
static int sys_brk(uint32_t new_brk, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    /* في الواقع: تعديل heap pointer */
    (void)new_brk; (void)a1; (void)a2; (void)a3; (void)a4;
    return -1;  /* غير منفذ حالياً */
}

/* ============================================================
   syscall_handler - معالج المقاطعة 0x80
   ============================================================ */
void syscall_handler(uint32_t *regs)
{
    uint32_t sys_nr = regs[0];  /* eax */

    if (sys_nr >= MAX_SYSCALLS || syscall_table[sys_nr] == NULL) {
        regs[0] = -1;  /* invalid syscall */
        return;
    }

    /* استدعاء syscall */
    syscall_fn_t fn = syscall_table[sys_nr];
    regs[0] = fn(regs[1], regs[2], regs[3], regs[4], regs[5]);
    /* eax = return value */
}

/* ============================================================
   syscall_init - تهيئة جدول syscalls
   ============================================================ */
void syscall_init(void)
{
    int i;

    /* مسح الجدول */
    for (i = 0; i < MAX_SYSCALLS; i++)
        syscall_table[i] = NULL;

    /* تسجيل syscalls */
    syscall_table[SYS_exit]       = sys_exit;
    syscall_table[SYS_fork]       = sys_fork;
    syscall_table[SYS_read]       = sys_read;
    syscall_table[SYS_write]      = sys_write;
    syscall_table[SYS_getpid]     = sys_getpid;
    syscall_table[SYS_getppid]    = sys_getppid;
    syscall_table[SYS_wait]       = sys_wait;
    syscall_table[SYS_execve]     = sys_execve;
    syscall_table[SYS_pipe]       = sys_pipe;
    syscall_table[SYS_shmget]     = sys_shmget;
    syscall_table[SYS_shmat]      = sys_shmat;
    syscall_table[SYS_shmdt]      = sys_shmdt;
    syscall_table[SYS_shmctl]     = sys_shmctl;
    syscall_table[SYS_msgget]     = sys_msgget;
    syscall_table[SYS_msgsnd]     = sys_msgsnd;
    syscall_table[SYS_msgrcv]     = sys_msgrcv;
    syscall_table[SYS_msgctl]     = sys_msgctl;
    syscall_table[SYS_semget]     = sys_semget;
    syscall_table[SYS_semop]      = sys_semop;
    syscall_table[SYS_semctl]     = sys_semctl;
    syscall_table[SYS_brk]        = sys_brk;
    syscall_table[SYS_time]       = sys_time;
}

/* ============================================================
   syscall_register - تسجيل syscall مخصص
   ============================================================ */
void syscall_register(int num, syscall_fn_t fn)
{
    if (num >= 0 && num < MAX_SYSCALLS)
        syscall_table[num] = fn;
}
