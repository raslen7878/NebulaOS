/*
 * Null File Network Thread Handler
 * Background network operations for loading code
 */

#ifndef NULL_NET_THREAD_H
#define NULL_NET_THREAD_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Network thread state
typedef struct {
    bool is_running;
    uint32_t thread_id;
    uint32_t bytes_downloaded;
    uint32_t total_size;
    int status; // 0: idle, 1: downloading, -1: error
    char error_msg[256];
} net_thread_state_t;

// Function prototypes
int null_net_thread_init(void);
int null_net_thread_download(const char* url, uint8_t* buffer, size_t max_size);
void null_net_thread_stop(void);
net_thread_state_t* null_net_thread_get_state(void);

#endif