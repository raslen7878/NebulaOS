/*
 * IP Protocol Header
 */

#ifndef IP_H
#define IP_H

#include <stdint.h>
#include <stddef.h>

// IP header
typedef struct {
    uint8_t version_ihl;
    uint8_t tos;
    uint16_t total_len;
    uint16_t id;
    uint16_t flags_frag;
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    uint32_t src_ip;
    uint32_t dest_ip;
    uint8_t data[];
} ip_header_t;

// IP packet structure
typedef struct {
    uint8_t version;
    uint8_t ihl;
    uint8_t tos;
    uint16_t total_len;
    uint16_t id;
    uint8_t flags;
    uint16_t frag_offset;
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    uint32_t src_ip;
    uint32_t dest_ip;
    uint8_t data[1500]; // Max payload
} ip_packet_t;

// IP protocols
#define IP_PROTO_ICMP 1
#define IP_PROTO_TCP 6
#define IP_PROTO_UDP 17

// Function prototypes
void ip_init(void);
int ip_send_packet_stack(ip_packet_t* packet);
int ip_receive_packet_stack(ip_packet_t* packet);

#endif