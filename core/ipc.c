/* NebulaOS in-kernel IPC primitives. */

#include "../include/ipc.h"
#include "../include/string.h"
#include "../include/system.h"

static pipe_t g_pipes[MAX_PIPES];
static shm_segment_t g_shm_segments[MAX_SHM_SEGMENTS];
static msg_queue_t g_msg_queues[MAX_MSG_QUEUES];
static semaphore_t g_semaphores[MAX_SEMAPHORES];
static int g_next_pipe_id;
static int g_next_shm_id;
static int g_next_msg_id;
static int g_next_sem_id;

static int find_pipe_by_fd(int fd)
{
    int index;
    int pipe_index = fd / 2;

    if (fd < 0 || pipe_index >= MAX_PIPES || !g_pipes[pipe_index].ref_count) {
        return -1;
    }
    for (index = 0; index < MAX_PIPES; index++) {
        if (g_pipes[index].id == pipe_index) {
            return index;
        }
    }
    return -1;
}

static int find_keyed_segment(shm_segment_t *segments, int limit, uint32_t key)
{
    int index;
    for (index = 0; index < limit; index++) {
        if (segments[index].id > 0 && segments[index].key == key) {
            return index;
        }
    }
    return -1;
}

void ipc_init(void)
{
    memset(g_pipes, 0, sizeof(g_pipes));
    memset(g_shm_segments, 0, sizeof(g_shm_segments));
    memset(g_msg_queues, 0, sizeof(g_msg_queues));
    memset(g_semaphores, 0, sizeof(g_semaphores));
    g_next_pipe_id = 0;
    g_next_shm_id = 1;
    g_next_msg_id = 1;
    g_next_sem_id = 1;
}

int ipc_pipe(int pipefd[2])
{
    int index;

    if (!pipefd) return -1;
    for (index = 0; index < MAX_PIPES; index++) {
        if (!g_pipes[index].ref_count) {
            memset(&g_pipes[index], 0, sizeof(g_pipes[index]));
            g_pipes[index].id = index;
            g_pipes[index].read_end = index * 2;
            g_pipes[index].write_end = index * 2 + 1;
            g_pipes[index].readers = 1;
            g_pipes[index].writers = 1;
            g_pipes[index].ref_count = 2;
            pipefd[0] = g_pipes[index].read_end;
            pipefd[1] = g_pipes[index].write_end;
            g_next_pipe_id++;
            return 0;
        }
    }
    return -1;
}

int ipc_pipe_read(int fd, void *buf, uint32_t count)
{
    pipe_t *pipe;
    uint32_t read_count = 0;
    int index = find_pipe_by_fd(fd);

    if (index < 0 || !buf || fd != g_pipes[index].read_end) return -1;
    pipe = &g_pipes[index];
    while (read_count < count && pipe->size > 0) {
        ((uint8_t *)buf)[read_count++] = (uint8_t)pipe->buffer[pipe->read_pos];
        pipe->read_pos = (pipe->read_pos + 1) % PIPE_SIZE;
        pipe->size--;
    }
    return (int)read_count;
}

int ipc_pipe_write(int fd, const void *buf, uint32_t count)
{
    pipe_t *pipe;
    uint32_t written = 0;
    int index = find_pipe_by_fd(fd);

    if (index < 0 || !buf || fd != g_pipes[index].write_end) return -1;
    pipe = &g_pipes[index];
    while (written < count && pipe->size < PIPE_SIZE) {
        pipe->buffer[pipe->write_pos] = ((const uint8_t *)buf)[written++];
        pipe->write_pos = (pipe->write_pos + 1) % PIPE_SIZE;
        pipe->size++;
    }
    return (int)written;
}

int ipc_pipe_close(int fd)
{
    int index = find_pipe_by_fd(fd);
    pipe_t *pipe;

    if (index < 0) return -1;
    pipe = &g_pipes[index];
    if (fd == pipe->read_end && pipe->readers > 0) pipe->readers--;
    if (fd == pipe->write_end && pipe->writers > 0) pipe->writers--;
    if (pipe->ref_count > 0) pipe->ref_count--;
    if (!pipe->ref_count) memset(pipe, 0, sizeof(*pipe));
    return 0;
}

int ipc_shmget(uint32_t key, uint32_t size, int flags)
{
    int index;
    int existing = find_keyed_segment(g_shm_segments, MAX_SHM_SEGMENTS, key);
    (void)flags;

    if (existing >= 0) return g_shm_segments[existing].id;
    if (size == 0 || size > SHM_MAX_SIZE) return -1;
    for (index = 0; index < MAX_SHM_SEGMENTS; index++) {
        if (!g_shm_segments[index].id) {
            g_shm_segments[index].addr = kmalloc(size);
            if (!g_shm_segments[index].addr) return -1;
            memset(g_shm_segments[index].addr, 0, size);
            g_shm_segments[index].id = g_next_shm_id++;
            g_shm_segments[index].key = key;
            g_shm_segments[index].size = size;
            g_shm_segments[index].ref_count = 0;
            g_shm_segments[index].creator_pid = process_getpid();
            return g_shm_segments[index].id;
        }
    }
    return -1;
}

void *ipc_shmat(int shmid, const void *shmaddr, int shmflg)
{
    int index;
    (void)shmaddr;
    (void)shmflg;
    for (index = 0; index < MAX_SHM_SEGMENTS; index++) {
        if (g_shm_segments[index].id == shmid) {
            g_shm_segments[index].ref_count++;
            return g_shm_segments[index].addr;
        }
    }
    return 0;
}

int ipc_shmdt(const void *shmaddr)
{
    int index;
    for (index = 0; index < MAX_SHM_SEGMENTS; index++) {
        if (g_shm_segments[index].id > 0 && g_shm_segments[index].addr == shmaddr) {
            if (g_shm_segments[index].ref_count > 0) g_shm_segments[index].ref_count--;
            return 0;
        }
    }
    return -1;
}

int ipc_shmctl(int shmid, int cmd, void *buf)
{
    int index;
    for (index = 0; index < MAX_SHM_SEGMENTS; index++) {
        if (g_shm_segments[index].id == shmid) {
            if (cmd == 0) {
                kfree(g_shm_segments[index].addr);
                memset(&g_shm_segments[index], 0, sizeof(g_shm_segments[index]));
                return 0;
            }
            if (buf) memcpy(buf, &g_shm_segments[index], sizeof(g_shm_segments[index]));
            return 0;
        }
    }
    return -1;
}

int ipc_msgget(uint32_t key, int msgflg)
{
    int index;
    (void)msgflg;
    for (index = 0; index < MAX_MSG_QUEUES; index++) {
        if (g_msg_queues[index].id > 0 && g_msg_queues[index].key == key) return g_msg_queues[index].id;
        if (!g_msg_queues[index].id) {
            memset(&g_msg_queues[index], 0, sizeof(g_msg_queues[index]));
            g_msg_queues[index].id = g_next_msg_id++;
            g_msg_queues[index].key = key;
            g_msg_queues[index].creator_pid = process_getpid();
            return g_msg_queues[index].id;
        }
    }
    return -1;
}

int ipc_msgsnd(int msqid, const void *msgp, uint32_t msgsz, int msgflg)
{
    int index;
    msg_queue_t *queue = 0;
    const msg_t *message = (const msg_t *)msgp;
    (void)msgflg;
    if (!message || msgsz > MSG_MAX_SIZE) return -1;
    for (index = 0; index < MAX_MSG_QUEUES; index++) if (g_msg_queues[index].id == msqid) queue = &g_msg_queues[index];
    if (!queue || queue->count >= MAX_MSGS) return -1;
    queue->messages[queue->rear].type = message->type;
    queue->messages[queue->rear].size = msgsz;
    memcpy(queue->messages[queue->rear].data, message->data, msgsz);
    queue->rear = (queue->rear + 1) % MAX_MSGS;
    queue->count++;
    return 0;
}

int ipc_msgrcv(int msqid, void *msgp, uint32_t msgsz, long msgtyp, int msgflg)
{
    int index;
    msg_queue_t *queue = 0;
    msg_t *message = (msg_t *)msgp;
    uint32_t copy_size;
    (void)msgflg;
    if (!message) return -1;
    for (index = 0; index < MAX_MSG_QUEUES; index++) if (g_msg_queues[index].id == msqid) queue = &g_msg_queues[index];
    if (!queue || queue->count == 0) return -1;
    if (msgtyp != 0 && queue->messages[queue->front].type != msgtyp) return -1;
    copy_size = queue->messages[queue->front].size < msgsz ? queue->messages[queue->front].size : msgsz;
    message->type = queue->messages[queue->front].type;
    memcpy(message->data, queue->messages[queue->front].data, copy_size);
    message->size = copy_size;
    queue->front = (queue->front + 1) % MAX_MSGS;
    queue->count--;
    return (int)copy_size;
}

int ipc_msgctl(int msqid, int cmd, void *buf)
{
    int index;
    for (index = 0; index < MAX_MSG_QUEUES; index++) {
        if (g_msg_queues[index].id == msqid) {
            if (cmd == 0) memset(&g_msg_queues[index], 0, sizeof(g_msg_queues[index]));
            else if (buf) memcpy(buf, &g_msg_queues[index], sizeof(g_msg_queues[index]));
            return 0;
        }
    }
    return -1;
}

int ipc_semget(uint32_t key, int nsems, int semflg)
{
    int index;
    (void)nsems;
    (void)semflg;
    for (index = 0; index < MAX_SEMAPHORES; index++) {
        if (g_semaphores[index].id > 0 && g_semaphores[index].key == key) return g_semaphores[index].id;
        if (!g_semaphores[index].id) {
            g_semaphores[index].id = g_next_sem_id++;
            g_semaphores[index].key = key;
            g_semaphores[index].value = 1;
            g_semaphores[index].creator_pid = process_getpid();
            return g_semaphores[index].id;
        }
    }
    return -1;
}

int ipc_semop(int semid, void *sops, uint32_t nsops)
{
    int index;
    int delta;
    if (!sops || nsops == 0) return -1;
    delta = *(int *)sops;
    for (index = 0; index < MAX_SEMAPHORES; index++) {
        if (g_semaphores[index].id == semid) {
            if (g_semaphores[index].value + delta < 0) return -1;
            g_semaphores[index].value += delta;
            return 0;
        }
    }
    return -1;
}

int ipc_semctl(int semid, int semnum, int cmd, void *arg)
{
    int index;
    (void)semnum;
    for (index = 0; index < MAX_SEMAPHORES; index++) {
        if (g_semaphores[index].id == semid) {
            if (cmd == 0) g_semaphores[index].value = arg ? *(int *)arg : 0;
            else if (cmd == 1 && arg) *(int *)arg = g_semaphores[index].value;
            else if (cmd == 2) memset(&g_semaphores[index], 0, sizeof(g_semaphores[index]));
            return 0;
        }
    }
    return -1;
}

void ipc_print_stats(void)
{
}
