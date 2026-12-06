/*
 * NebulaOS Network Stack
 * Basic TCP/IP networking support
 */

#ifndef NEBULA_NETWORK_H
#define NEBULA_NETWORK_H

#include <types.h>

/* Network constants */
#define NET_MTU              1500
#define NET_MAX_PACKET_SIZE  1514  /* MTU + header */
#define NET_ARP_CACHE_SIZE   32

/* Ethernet frame types */
#define ETH_TYPE_IP          0x0800
#define ETH_TYPE_ARP         0x0806

/* IP protocols */
#define IP_PROTO_ICMP        1
#define IP_PROTO_TCP         6
#define IP_PROTO_UDP         17

/* ARP operation types */
#define ARP_REQUEST          1
#define ARP_REPLY            2

/* Network interface structure */
typedef struct {
    uint8_t mac[6];
    uint32_t ip;
    uint32_t netmask;
    uint32_t gateway;
    bool up;
} net_interface_t;

/* ARP cache entry */
typedef struct {
    uint32_t ip;
    uint8_t mac[6];
    bool valid;
} arp_entry_t;

/* Network packet buffer */
typedef struct {
    uint8_t data[NET_MAX_PACKET_SIZE];
    uint16_t len;
    uint16_t type;
} net_packet_t;

/* Network functions */
int net_init(void);
int net_send_packet(net_packet_t *packet);
int net_receive_packet(net_packet_t *packet);
int net_set_interface(net_interface_t *iface);
int net_get_interface(net_interface_t *iface);

/* Ethernet functions */
int eth_send_frame(uint8_t *dest_mac, uint16_t type, uint8_t *data, uint16_t len);
int eth_receive_frame(net_packet_t *packet);

/* ARP functions */
int arp_send_request(uint32_t target_ip);
int arp_send_reply(uint32_t target_ip, uint8_t *target_mac);
int arp_resolve(uint32_t ip, uint8_t *mac);

/* IP functions */
int ip_send_packet(uint32_t dest_ip, uint8_t protocol, uint8_t *data, uint16_t len);
int ip_receive_packet(net_packet_t *packet);

/* ICMP functions */
int icmp_send_echo(uint32_t dest_ip);
int icmp_receive_packet(net_packet_t *packet);
uint32_t icmp_last_src(void);

/* TCP functions */
int tcp_connect(uint32_t dest_ip, uint16_t dest_port);
int tcp_send(uint32_t dest_ip, uint16_t dest_port, uint8_t *data, uint16_t len);
int tcp_receive(net_packet_t *packet);

/* UDP functions */
int udp_send(uint32_t dest_ip, uint16_t dest_port, uint8_t *data, uint16_t len);
int udp_receive(net_packet_t *packet);

/* Network utilities */
uint32_t net_aton(const char *ip_str);
void net_ntoa(uint32_t ip, char *ip_str);
uint16_t net_checksum(uint16_t *data, uint16_t len);

#endif /* NEBULA_NETWORK_H */
