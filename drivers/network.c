/*
 * NebulaOS Network Driver Implementation
 * Basic TCP/IP stack for x86
 */

#include "../include/network.h"
#include "../include/vgacon.h"
#include "../include/io.h"
#include "../include/string.h"

/* Network interface */
static net_interface_t g_net_iface;
static arp_entry_t g_arp_cache[NET_ARP_CACHE_SIZE];

/* Network card I/O ports */
#define NE2000_BASE    0x300
#define NE2000_DATA    (NE2000_BASE + 0x10)
#define NE2000_CMD     (NE2000_BASE + 0x00)
#define NE2000_STATUS  (NE2000_BASE + 0x00)
#define NE2000_CONFIG  (NE2000_BASE + 0x06)

/* Network card commands */
#define NE2000_CMD_STOP      0x21
#define NE2000_CMD_START     0x22
#define NE2000_CMD_TX        0x26
#define NE2000_CMD_RX        0x0A

/* ============================================================
   Network initialization
   ============================================================ */
int net_init(void)
{
    int i;
    
    /* Initialize ARP cache */
    for (i = 0; i < NET_ARP_CACHE_SIZE; i++) {
        g_arp_cache[i].valid = false;
    }
    
    /* Initialize network interface */
    g_net_iface.ip = net_aton("192.168.1.100");
    g_net_iface.netmask = net_aton("255.255.255.0");
    g_net_iface.gateway = net_aton("192.168.1.1");
    g_net_iface.up = false;
    
    /* Set default MAC address */
    g_net_iface.mac[0] = 0x52;
    g_net_iface.mac[1] = 0x54;
    g_net_iface.mac[2] = 0x00;
    g_net_iface.mac[3] = 0x12;
    g_net_iface.mac[4] = 0x34;
    g_net_iface.mac[5] = 0x56;
    
    /* Initialize network card */
    outb(NE2000_CMD, NE2000_CMD_STOP);
    outb(NE2000_CONFIG, 0x49);  /* Page 0, DMA */
    outb(NE2000_CMD, NE2000_CMD_START);
    
    g_net_iface.up = true;
    
    vgacon_print("Network: Initialized (192.168.1.100)\n");
    return 0;
}

/* ============================================================
   Network interface management
   ============================================================ */
int net_set_interface(net_interface_t *iface)
{
    g_net_iface = *iface;
    return 0;
}

int net_get_interface(net_interface_t *iface)
{
    *iface = g_net_iface;
    return 0;
}

/* ============================================================
   Packet transmission and reception
   ============================================================ */
int net_send_packet(net_packet_t *packet)
{
    if (!g_net_iface.up) {
        return -1;
    }
    
    /* Send via network card */
    outb(NE2000_CMD, NE2000_CMD_TX);
    
    /* Write packet data */
    int i;
    for (i = 0; i < packet->len; i++) {
        outb(NE2000_DATA, packet->data[i]);
    }
    
    return packet->len;
}

int net_receive_packet(net_packet_t *packet)
{
    if (!g_net_iface.up) {
        return -1;
    }
    
    /* Check if packet available */
    uint8_t status = inb(NE2000_STATUS);
    if (!(status & 0x01)) {
        return 0;  /* No packet */
    }
    
    /* Read packet */
    packet->len = 0;
    while (packet->len < NET_MAX_PACKET_SIZE) {
        uint8_t byte = inb(NE2000_DATA);
        packet->data[packet->len++] = byte;
        
        /* Check for end of packet */
        if (packet->len >= 14) {
            uint16_t eth_type = (packet->data[12] << 8) | packet->data[13];
            if (eth_type == ETH_TYPE_IP || eth_type == ETH_TYPE_ARP) {
                break;
            }
        }
    }
    
    return packet->len;
}

/* ============================================================
   Ethernet frame handling
   ============================================================ */
int eth_send_frame(uint8_t *dest_mac, uint16_t type, uint8_t *data, uint16_t len)
{
    net_packet_t packet;
    int i;
    
    /* Build Ethernet header */
    for (i = 0; i < 6; i++) {
        packet.data[i] = dest_mac[i];        /* Destination MAC */
        packet.data[i + 6] = g_net_iface.mac[i];  /* Source MAC */
    }
    
    packet.data[12] = (type >> 8) & 0xFF;   /* Type */
    packet.data[13] = type & 0xFF;
    
    /* Copy data */
    for (i = 0; i < len; i++) {
        packet.data[14 + i] = data[i];
    }
    
    packet.len = 14 + len;
    packet.type = type;
    
    return net_send_packet(&packet);
}

int eth_receive_frame(net_packet_t *packet)
{
    int len = net_receive_packet(packet);
    if (len < 14) {
        return -1;
    }
    
    packet->type = (packet->data[12] << 8) | packet->data[13];
    return len;
}

/* ============================================================
   ARP protocol handling
   ============================================================ */
int arp_send_request(uint32_t target_ip)
{
    uint8_t packet[42];
    int i;
    
    /* Build ARP request */
    /* Ethernet header */
    for (i = 0; i < 6; i++) {
        packet[i] = 0xFF;  /* Broadcast MAC */
        packet[i + 6] = g_net_iface.mac[i];  /* Source MAC */
    }
    packet[12] = 0x08;  /* ARP type */
    packet[13] = 0x06;
    
    /* ARP header */
    packet[14] = 0x00;  /* Hardware type: Ethernet */
    packet[15] = 0x01;
    packet[16] = 0x08;  /* Protocol type: IP */
    packet[17] = 0x00;
    packet[18] = 0x06;  /* Hardware length */
    packet[19] = 0x04;  /* Protocol length */
    packet[20] = (ARP_REQUEST >> 8) & 0xFF;  /* Operation */
    packet[21] = ARP_REQUEST & 0xFF;
    
    /* Sender MAC */
    for (i = 0; i < 6; i++) {
        packet[22 + i] = g_net_iface.mac[i];
    }
    
    /* Sender IP */
    packet[28] = (g_net_iface.ip >> 24) & 0xFF;
    packet[29] = (g_net_iface.ip >> 16) & 0xFF;
    packet[30] = (g_net_iface.ip >> 8) & 0xFF;
    packet[31] = g_net_iface.ip & 0xFF;
    
    /* Target MAC (zeros for request) */
    for (i = 0; i < 6; i++) {
        packet[32 + i] = 0x00;
    }
    
    /* Target IP */
    packet[38] = (target_ip >> 24) & 0xFF;
    packet[39] = (target_ip >> 16) & 0xFF;
    packet[40] = (target_ip >> 8) & 0xFF;
    packet[41] = target_ip & 0xFF;
    
    net_packet_t arp_packet;
    arp_packet.len = 42;
    memcpy(arp_packet.data, packet, 42);
    
    return net_send_packet(&arp_packet);
}

int arp_resolve(uint32_t ip, uint8_t *mac)
{
    int i;
    
    /* Check cache first */
    for (i = 0; i < NET_ARP_CACHE_SIZE; i++) {
        if (g_arp_cache[i].valid && g_arp_cache[i].ip == ip) {
            memcpy(mac, g_arp_cache[i].mac, 6);
            return 0;
        }
    }
    
    /* Send ARP request */
    arp_send_request(ip);
    
    /* Wait for reply (simplified) */
    for (i = 0; i < 1000; i++) {
        net_packet_t packet;
        if (eth_receive_frame(&packet) > 0) {
            if (packet.type == ETH_TYPE_ARP) {
                /* Parse ARP reply */
                if (packet.data[21] == ARP_REPLY) {
                    uint32_t reply_ip = (packet.data[38] << 24) | 
                                      (packet.data[39] << 16) | 
                                      (packet.data[40] << 8) | 
                                      packet.data[41];
                    
                    if (reply_ip == ip) {
                        /* Cache the result */
                        int cache_idx = ip % NET_ARP_CACHE_SIZE;
                        g_arp_cache[cache_idx].ip = ip;
                        g_arp_cache[cache_idx].valid = true;
                        memcpy(g_arp_cache[cache_idx].mac, &packet.data[22], 6);
                        
                        memcpy(mac, &packet.data[22], 6);
                        return 0;
                    }
                }
            }
        }
    }
    
    return -1;  /* Timeout */
}

/* ============================================================
   IP protocol handling
   ============================================================ */
int ip_send_packet(uint32_t dest_ip, uint8_t protocol, uint8_t *data, uint16_t len)
{
    uint8_t packet[NET_MAX_PACKET_SIZE];
    uint8_t dest_mac[6];
    
    /* Resolve MAC address */
    if (arp_resolve(dest_ip, dest_mac) != 0) {
        return -1;
    }
    
    /* Build IP header */
    packet[0] = 0x45;  /* Version 4, Header length 5 */
    packet[1] = 0x00;  /* Type of service */
    packet[2] = (20 + len) >> 8;  /* Total length */
    packet[3] = (20 + len) & 0xFF;
    packet[4] = 0x00;  /* Identification */
    packet[5] = 0x00;
    packet[6] = 0x40;  /* Flags: Don't fragment */
    packet[7] = 0x00;  /* Fragment offset */
    packet[8] = 64;    /* TTL */
    packet[9] = protocol;  /* Protocol */
    packet[10] = 0x00; /* Header checksum (filled later) */
    packet[11] = 0x00;
    
    /* Source IP */
    packet[12] = (g_net_iface.ip >> 24) & 0xFF;
    packet[13] = (g_net_iface.ip >> 16) & 0xFF;
    packet[14] = (g_net_iface.ip >> 8) & 0xFF;
    packet[15] = g_net_iface.ip & 0xFF;
    
    /* Destination IP */
    packet[16] = (dest_ip >> 24) & 0xFF;
    packet[17] = (dest_ip >> 16) & 0xFF;
    packet[18] = (dest_ip >> 8) & 0xFF;
    packet[19] = dest_ip & 0xFF;
    
    /* Calculate checksum */
    uint16_t checksum = net_checksum((uint16_t*)packet, 20);
    packet[10] = (checksum >> 8) & 0xFF;
    packet[11] = checksum & 0xFF;
    
    /* Copy data */
    int i;
    for (i = 0; i < len; i++) {
        packet[20 + i] = data[i];
    }
    
    return eth_send_frame(dest_mac, ETH_TYPE_IP, packet, 20 + len);
}

/* ============================================================
   ICMP handling
   ============================================================ */
int icmp_send_echo(uint32_t dest_ip)
{
    uint8_t icmp_data[8];
    
    /* Build ICMP echo request */
    icmp_data[0] = 8;   /* Type: Echo request */
    icmp_data[1] = 0;   /* Code */
    icmp_data[2] = 0;   /* Checksum */
    icmp_data[3] = 0;   /* Checksum */
    icmp_data[4] = 0;   /* Identifier */
    icmp_data[5] = 1;
    icmp_data[6] = 0;   /* Sequence number */
    icmp_data[7] = 1;
    
    /* Calculate checksum */
    uint16_t checksum = net_checksum((uint16_t*)icmp_data, 8);
    icmp_data[2] = (checksum >> 8) & 0xFF;
    icmp_data[3] = checksum & 0xFF;
    
    return ip_send_packet(dest_ip, IP_PROTO_ICMP, icmp_data, 8);
}

/* ============================================================
   ICMP receive helper
   ============================================================ */
static uint32_t g_last_icmp_src = 0;

int icmp_receive_packet(net_packet_t *packet)
{
    net_packet_t eth_pkt;
    int len = eth_receive_frame(&eth_pkt);
    if (len <= 0) return -1;
    if (eth_pkt.type != ETH_TYPE_IP) return -1;

    /* IP header starts after 14 bytes Ethernet header */
    uint8_t *ip = eth_pkt.data + 14;
    if ((ip[0] & 0xF0) != 0x40) return -1;
    if (ip[9] != IP_PROTO_ICMP) return -1;

    /* Source IP */
    g_last_icmp_src = (ip[12] << 24) | (ip[13] << 16) | (ip[14] << 8) | ip[15];

    uint16_t ip_len = (ip[2] << 8) | ip[3];
    uint16_t icmp_len = ip_len - 20;
    if (icmp_len > NET_MAX_PACKET_SIZE) icmp_len = NET_MAX_PACKET_SIZE;
    memcpy(packet->data, ip + 20, icmp_len);
    packet->len = icmp_len;
    return 0;
}

uint32_t icmp_last_src(void)
{
    return g_last_icmp_src;
}

/* ============================================================
   Network utilities
   ============================================================ */
uint32_t net_aton(const char *ip_str)
{
    uint32_t ip = 0;
    int octet = 0;
    int i = 0;
    
    while (*ip_str && i < 4) {
        if (*ip_str == '.') {
            ip = (ip << 8) | octet;
            octet = 0;
            i++;
        } else {
            octet = octet * 10 + (*ip_str - '0');
        }
        ip_str++;
    }
    ip = (ip << 8) | octet;
    
    return ip;
}

void net_ntoa(uint32_t ip, char *ip_str)
{
    int octet1 = (ip >> 24) & 0xFF;
    int octet2 = (ip >> 16) & 0xFF;
    int octet3 = (ip >> 8) & 0xFF;
    int octet4 = ip & 0xFF;
    
    /* Simple conversion */
    ip_str[0] = (octet1 / 100) + '0';
    ip_str[1] = ((octet1 % 100) / 10) + '0';
    ip_str[2] = (octet1 % 10) + '0';
    ip_str[3] = '.';
    ip_str[4] = (octet2 / 100) + '0';
    ip_str[5] = ((octet2 % 100) / 10) + '0';
    ip_str[6] = (octet2 % 10) + '0';
    ip_str[7] = '.';
    ip_str[8] = (octet3 / 100) + '0';
    ip_str[9] = ((octet3 % 100) / 10) + '0';
    ip_str[10] = (octet3 % 10) + '0';
    ip_str[11] = '.';
    ip_str[12] = (octet4 / 100) + '0';
    ip_str[13] = ((octet4 % 100) / 10) + '0';
    ip_str[14] = (octet4 % 10) + '0';
    ip_str[15] = '\0';
}

uint16_t net_checksum(uint16_t *data, uint16_t len)
{
    uint32_t sum = 0;
    
    while (len > 1) {
        sum += *data++;
        len -= 2;
    }
    
    if (len > 0) {
        sum += *(uint8_t*)data;
    }
    
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    return (uint16_t)(~sum);
}
