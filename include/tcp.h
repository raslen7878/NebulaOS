/*
 * TCP Protocol Header
 */

#ifndef TCP_H
#define TCP_H

#include <stdint.h>
#include <stddef.h>

// TCP header
typedef struct {
    uint16_t src_port;
    uint16_t dest_port;
    uint32_t seq_num;
    uint32_t ack_num;
    uint8_t data_offset;
    uint8_t flags;
    uint16_t window;
    uint16_t checksum;
    uint16_t urgent_ptr;
    uint8_t data[];
} tcp_header_t;

// TCP flags
#define TCP_FLAG_FIN 0x01
#define TCP_FLAG_SYN 0x02
#define TCP_FLAG_RST 0x04
#define TCP_FLAG_PSH 0x08
#define TCP_FLAG_ACK 0x10
#define TCP_FLAG_URG 0x20

// TCP states
typedef enum {
    TCP_CLOSED,
    TCP_LISTEN,
    TCP_SYN_SENT,
    TCP_SYN_RECEIVED,
    TCP_ESTABLISHED,
    TCP_FIN_WAIT_1,
    TCP_FIN_WAIT_2,
    TCP_CLOSE_WAIT,
    TCP_CLOSING,
    TCP_LAST_ACK,
    TCP_TIME_WAIT
} tcp_state_t;

// TCP connection
typedef struct {
    uint32_t local_ip;
    uint32_t remote_ip;
    uint16_t local_port;
    uint16_t remote_port;
    tcp_state_t state;
    uint32_t seq_num;
    uint32_t ack_num;
} tcp_connection_t;

// Function prototypes
void tcp_init(void);
int tcp_connect(uint32_t dest_ip, uint16_t dest_port);
int tcp_send(tcp_connection_t* conn, const uint8_t* data, size_t len);
int tcp_receive(tcp_connection_t* conn, uint8_t* buffer, size_t max_len);
int tcp_close(tcp_connection_t* conn);

#endif