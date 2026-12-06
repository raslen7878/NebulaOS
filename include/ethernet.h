/*
 * Ethernet Driver Header
 */

#ifndef ETHERNET_H
#define ETHERNET_H

#include <stdint.h>
#include <stddef.h>

// Ethernet frame header
typedef struct {
    uint8_t dest_mac[6];
    uint8_t src_mac[6];
    uint16_t ethertype;
} ethernet_header_t;

// Ethertypes
#define ETHERTYPE_IP 0x0800
#define ETHERTYPE_ARP 0x0806

// Function prototypes
int ethernet_init(void);
int ethernet_send(const uint8_t* data, size_t len);
int ethernet_receive(uint8_t* buffer, size_t max_len);

#endif