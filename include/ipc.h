/*
 *  NebulaOS Inter-Process Communication (IPC)
 *
 *  نظام التواصل بين العمليات - Pipes, Shared Memory, Message Queues
 *  مستخرج من linux/ipc/ + linux/fs/pipe.c
 */

#ifndef NEBULA_IPC_H
#define NEBULA_IPC_H

#include "types.h"
#include "process.h"

/* ============================================================
   Pipe System
   ============================================================ */
#define PIPE_SIZE       4096    /* حجم buffer الـ pipe */
#define MAX_PIPES       64      /* أقصى عدد pipes في النظام */

/* Pipe structure */
typedef struct {
    int         id;                     /* Pipe ID */
    int         read_end;               /* قراءة file descriptor */
    int         write_end;              /* كتابة file descriptor */
    uint32_t    buffer[PIPE_SIZE];      /* buffer دائري */
    uint32_t    read_pos;               /* موضع القراءة */
    uint32_t    write_pos;              /* موضع الكتابة */
    uint32_t    size;                   /* حجم البيانات الحالي */
    int         readers;                /* عدد القراء */
    int         writers;                /* عدد الكتابة */
    int         ref_count;              /* عدد المراجع */
} pipe_t;

/* ============================================================
   Shared Memory
   ============================================================ */
#define SHM_MAX_SIZE    (1024*1024)  /* 1MB أقصى حجم */
#define MAX_SHM_SEGMENTS 32          /* أقصى عدد segments */

typedef struct {
    int         id;                     /* Shared memory ID */
    uint32_t    key;                    /* مفتاح التعريف */
    void        *addr;                  /* عنوان الذاكرة */
    uint32_t    size;                   /* حجم المنطقة */
    int         ref_count;              /* عدد العمليات المستخدمة */
    int         creator_pid;            /* PID المنشئ */
} shm_segment_t;

/* ============================================================
   Message Queues
   ============================================================ */
#define MSG_MAX_SIZE    1024            /* أقصى حجم الرسالة */
#define MAX_MSG_QUEUES  32              /* أقصى عدد queues */
#define MAX_MSGS        128             /* أقصى عدد رسائل في queue */

typedef struct {
    long        type;                   /* نوع الرسالة */
    char        data[MSG_MAX_SIZE];     /* بيانات الرسالة */
    uint32_t    size;                   /* حجم البيانات */
} msg_t;

typedef struct {
    int         id;                     /* Queue ID */
    uint32_t    key;                    /* مفتاح التعريف */
    msg_t       messages[MAX_MSGS];     /* الرسائل */
    int         front;                  /* بداية الـ queue */
    int         rear;                   /* نهاية الـ queue */
    int         count;                  /* عدد الرسائل */
    int         ref_count;              /* عدد العمليات */
    int         creator_pid;            /* PID المنشئ */
} msg_queue_t;

/* ============================================================
   Semaphores
   ============================================================ */
#define MAX_SEMAPHORES  64              /* أقصى عدد semaphores */

typedef struct {
    int         id;                     /* Semaphore ID */
    uint32_t    key;                    /* مفتاح التعريف */
    int         value;                  /* قيمة الـ semaphore */
    int         ref_count;              /* عدد العمليات */
    int         creator_pid;            /* PID المنشئ */
} semaphore_t;

/* ============================================================
   IPC API
   ============================================================ */

/* Pipe Operations */
int ipc_pipe(int pipefd[2]);
int ipc_pipe_read(int fd, void *buf, uint32_t count);
int ipc_pipe_write(int fd, const void *buf, uint32_t count);
int ipc_pipe_close(int fd);

/* Shared Memory Operations */
int ipc_shmget(uint32_t key, uint32_t size, int flags);
void *ipc_shmat(int shmid, const void *shmaddr, int shmflg);
int ipc_shmdt(const void *shmaddr);
int ipc_shmctl(int shmid, int cmd, void *buf);

/* Message Queue Operations */
int ipc_msgget(uint32_t key, int msgflg);
int ipc_msgsnd(int msqid, const void *msgp, uint32_t msgsz, int msgflg);
int ipc_msgrcv(int msqid, void *msgp, uint32_t msgsz, long msgtyp, int msgflg);
int ipc_msgctl(int msqid, int cmd, void *buf);

/* Semaphore Operations */
int ipc_semget(uint32_t key, int nsems, int semflg);
int ipc_semop(int semid, void *sops, uint32_t nsops);
int ipc_semctl(int semid, int semnum, int cmd, void *arg);

/* IPC Initialization */
void ipc_init(void);

/* IPC Statistics */
void ipc_print_stats(void);

#endif /* NEBULA_IPC_H */