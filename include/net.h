/*
 * NebulaOS Network Headers
 */

#ifndef NET_H
#define NET_H

#include <stdint.h>
#include <stddef.h>

// Network configuration
typedef struct {
    uint32_t ip_addr;
    uint32_t netmask;
    uint32_t gateway;
    uint8_t mac_addr[6];
} network_config_t;

// Function prototypes
int network_init(void);
int network_send_packet(const uint8_t* data, size_t len, uint32_t dest_ip);
int network_receive_packet(uint8_t* buffer, size_t max_len);
const network_config_t* network_get_config(void);

#endif