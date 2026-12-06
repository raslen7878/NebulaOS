/*
 * NebulaOS Network Stack Implementation
 *
 * Basic TCP/IP networking with Ethernet, ARP, IP, ICMP, TCP, UDP
 * Integrated with quantum encryption for secure communications
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"
#include "../include/network.h"
#include "../include/quantum_encryption.h"

/* Network interface */
static net_interface_t g_net_interface;

/* ARP cache */
static arp_entry_t g_arp_cache[NET_ARP_CACHE_SIZE];

/* Packet buffers */
static net_packet_t g_tx_buffer;
static net_packet_t g_rx_buffer;

/* Network statistics */
static uint32_t g_packets_sent = 0;
static uint32_t g_packets_received = 0;
static uint32_t g_bytes_sent = 0;
static uint32_t g_bytes_received = 0;

/* ============================================================
   Network Initialization
   ============================================================ */
int net_init(void)
{
    vgacon_print("Initializing NebulaOS Network Stack...\n");

    /* Initialize network interface */
    memset(&g_net_interface, 0, sizeof(net_interface_t));

    /* Set default MAC address (could be read from hardware) */
    g_net_interface.mac[0] = 0x00;
    g_net_interface.mac[1] = 0x11;
    g_net_interface.mac[2] = 0x22;
    g_net_interface.mac[3] = 0x33;
    g_net_interface.mac[4] = 0x44;
    g_net_interface.mac[5] = 0x55;

    /* Set default IP (192.168.1.100) */
    g_net_interface.ip = net_aton("192.168.1.100");
    g_net_interface.netmask = net_aton("255.255.255.0");
    g_net_interface.gateway = net_aton("192.168.1.1");
    g_net_interface.up = true;

    /* Initialize ARP cache */
    memset(g_arp_cache, 0, sizeof(g_arp_cache));

    /* Initialize packet buffers */
    memset(&g_tx_buffer, 0, sizeof(net_packet_t));
    memset(&g_rx_buffer, 0, sizeof(net_packet_t));

    /* Initialize quantum encryption for network */
    quantum_encryption_init();

    vgacon_print("Network Interface: UP\n");
    char ip_str[16];
    net_ntoa(g_net_interface.ip, ip_str);
    vgacon_print("IP Address: ");
    vgacon_print(ip_str);
    vgacon_print("\n");

    vgacon_print("MAC Address: ");
    char mac_str[18];
    sprintf(mac_str, "%02x:%02x:%02x:%02x:%02x:%02x",
            g_net_interface.mac[0], g_net_interface.mac[1], g_net_interface.mac[2],
            g_net_interface.mac[3], g_net_interface.mac[4], g_net_interface.mac[5]);
    vgacon_print(mac_str);
    vgacon_print("\n");

    vgacon_print("Quantum Encryption: ENABLED\n");

    return 0;
}

/* ============================================================
   Packet Transmission
   ============================================================ */
int net_send_packet(net_packet_t *packet)
{
    if (!packet || !g_net_interface.up) return -1;

    g_packets_sent++;
    g_bytes_sent += packet->len;

    /* In real implementation, this would send to network hardware */
    /* For now, simulate successful transmission */

    vgacon_print("Packet sent: ");
    char buffer[32];
    sprintf(buffer, "%d bytes\n", packet->len);
    vgacon_print(buffer);

    return 0;
}

int net_receive_packet(net_packet_t *packet)
{
    if (!packet || !g_net_interface.up) return -1;

    /* In real implementation, this would receive from network hardware */
    /* For now, simulate no packets available */

    return -1;  /* No packets available */
}

/* ============================================================
   Interface Management
   ============================================================ */
int net_set_interface(net_interface_t *iface)
{
    if (!iface) return -1;

    memcpy(&g_net_interface, iface, sizeof(net_interface_t));
    return 0;
}

int net_get_interface(net_interface_t *iface)
{
    if (!iface) return -1;

    memcpy(iface, &g_net_interface, sizeof(net_interface_t));
    return 0;
}

/* ============================================================
   Ethernet Layer
   ============================================================ */
int eth_send_frame(uint8_t *dest_mac, uint16_t type, uint8_t *data, uint16_t len)
{
    if (!dest_mac || !data || len > NET_MTU) return -1;

    /* Build Ethernet frame */
    uint8_t *frame = g_tx_buffer.data;

    /* Destination MAC */
    memcpy(frame, dest_mac, 6);
    frame += 6;

    /* Source MAC */
    memcpy(frame, g_net_interface.mac, 6);
    frame += 6;

    /* EtherType */
    *(uint16_t *)frame = type;
    frame += 2;

    /* Payload */
    memcpy(frame, data, len);

    g_tx_buffer.len = len + 14;  /* 14 bytes header */
    g_tx_buffer.type = type;

    return net_send_packet(&g_tx_buffer);
}

int eth_receive_frame(net_packet_t *packet)
{
    if (!packet) return -1;

    int ret = net_receive_packet(packet);
    if (ret == 0) {
        /* Check if frame is for us */
        uint8_t *frame = packet->data;

        /* Check destination MAC (broadcast or our MAC) */
        if (memcmp(frame, g_net_interface.mac, 6) != 0 &&
            memcmp(frame, "\xff\xff\xff\xff\xff\xff", 6) != 0) {
            return -1;  /* Not for us */
        }

        packet->type = *(uint16_t *)(frame + 12);
        packet->len -= 14;  /* Remove header */

        /* Move payload to start of buffer */
        memmove(packet->data, packet->data + 14, packet->len);
    }

    return ret;
}

/* ============================================================
   ARP Protocol
   ============================================================ */
int arp_send_request(uint32_t target_ip)
{
    uint8_t arp_packet[28];

    /* Hardware type: Ethernet */
    *(uint16_t *)&arp_packet[0] = 0x0100;
    /* Protocol type: IP */
    *(uint16_t *)&arp_packet[2] = 0x0008;
    /* Hardware size */
    arp_packet[4] = 6;
    /* Protocol size */
    arp_packet[5] = 4;
    /* Operation: Request */
    *(uint16_t *)&arp_packet[6] = 0x0100;

    /* Sender MAC */
    memcpy(&arp_packet[8], g_net_interface.mac, 6);
    /* Sender IP */
    *(uint32_t *)&arp_packet[14] = g_net_interface.ip;
    /* Target MAC (zero) */
    memset(&arp_packet[18], 0, 6);
    /* Target IP */
    *(uint32_t *)&arp_packet[24] = target_ip;

    return eth_send_frame((uint8_t *)"\xff\xff\xff\xff\xff\xff", ETH_TYPE_ARP, arp_packet, 28);
}

int arp_send_reply(uint32_t target_ip, uint8_t *target_mac)
{
    uint8_t arp_packet[28];

    /* Hardware type: Ethernet */
    *(uint16_t *)&arp_packet[0] = 0x0100;
    /* Protocol type: IP */
    *(uint16_t *)&arp_packet[2] = 0x0008;
    /* Hardware size */
    arp_packet[4] = 6;
    /* Protocol size */
    arp_packet[5] = 4;
    /* Operation: Reply */
    *(uint16_t *)&arp_packet[6] = 0x0200;

    /* Sender MAC */
    memcpy(&arp_packet[8], g_net_interface.mac, 6);
    /* Sender IP */
    *(uint32_t *)&arp_packet[14] = g_net_interface.ip;
    /* Target MAC */
    memcpy(&arp_packet[18], target_mac, 6);
    /* Target IP */
    *(uint32_t *)&arp_packet[24] = target_ip;

    return eth_send_frame(target_mac, ETH_TYPE_ARP, arp_packet, 28);
}

int arp_resolve(uint32_t ip, uint8_t *mac)
{
    if (!mac) return -1;

    /* Check ARP cache first */
    for (int i = 0; i < NET_ARP_CACHE_SIZE; i++) {
        if (g_arp_cache[i].valid && g_arp_cache[i].ip == ip) {
            memcpy(mac, g_arp_cache[i].mac, 6);
            return 0;
        }
    }

    /* Not in cache - send ARP request */
    arp_send_request(ip);

    /* In real implementation, would wait for reply */
    /* For now, simulate gateway MAC */
    if (ip == g_net_interface.gateway) {
        mac[0] = 0x00; mac[1] = 0x11; mac[2] = 0x22;
        mac[3] = 0x33; mac[4] = 0x44; mac[5] = 0x01;
        return 0;
    }

    return -1;  /* Could not resolve */
}

/* ============================================================
   IP Protocol
   ============================================================ */
int ip_send_packet(uint32_t dest_ip, uint8_t protocol, uint8_t *data, uint16_t len)
{
    uint8_t ip_packet[NET_MAX_PACKET_SIZE];
    uint8_t dest_mac[6];

    /* Resolve destination MAC */
    if (arp_resolve(dest_ip, dest_mac) != 0) {
        return -1;
    }

    /* Build IP header */
    uint8_t *header = ip_packet;

    /* Version (4) + IHL (5) */
    header[0] = 0x45;
    /* Type of service */
    header[1] = 0;
    /* Total length */
    *(uint16_t *)&header[2] = len + 20;
    /* Identification */
    *(uint16_t *)&header[4] = 0x1234;
    /* Flags + Fragment offset */
    *(uint16_t *)&header[6] = 0;
    /* TTL */
    header[8] = 64;
    /* Protocol */
    header[9] = protocol;
    /* Checksum (calculate later) */
    *(uint16_t *)&header[10] = 0;
    /* Source IP */
    *(uint32_t *)&header[12] = g_net_interface.ip;
    /* Destination IP */
    *(uint32_t *)&header[16] = dest_ip;

    /* Calculate checksum */
    *(uint16_t *)&header[10] = net_checksum((uint16_t *)header, 20);

    /* Copy data */
    memcpy(header + 20, data, len);

    /* Apply quantum encryption if enabled */
    if (quantum_encryption_init() == 0) {
        quantum_encrypt_data(header + 20, len, NULL);  /* Use default key */
    }

    return eth_send_frame(dest_mac, ETH_TYPE_IP, ip_packet, len + 20);
}

int ip_receive_packet(net_packet_t *packet)
{
    if (!packet) return -1;

    /* Check IP header */
    uint8_t *header = packet->data;

    /* Check version */
    if ((header[0] & 0xF0) != 0x40) return -1;

    /* Check destination IP */
    uint32_t dest_ip = *(uint32_t *)&header[16];
    if (dest_ip != g_net_interface.ip && dest_ip != 0xFFFFFFFF) {
        return -1;  /* Not for us */
    }

    /* Decrypt if quantum encryption is enabled */
    uint16_t ip_len = *(uint16_t *)&header[2];
    uint16_t data_len = ip_len - 20;

    if (quantum_encryption_init() == 0) {
        quantum_decrypt_data(header + 20, data_len, NULL);
    }

    /* Move data to start of packet */
    memmove(packet->data, packet->data + 20, data_len);
    packet->len = data_len;

    return 0;
}

/* ============================================================
   ICMP Protocol
   ============================================================ */
int icmp_send_echo(uint32_t dest_ip)
{
    uint8_t icmp_packet[8];

    /* Type: Echo Request */
    icmp_packet[0] = 8;
    /* Code */
    icmp_packet[1] = 0;
    /* Checksum */
    *(uint16_t *)&icmp_packet[2] = 0;
    /* Identifier */
    *(uint16_t *)&icmp_packet[4] = 0x1234;
    /* Sequence number */
    *(uint16_t *)&icmp_packet[6] = 1;

    /* Calculate checksum */
    *(uint16_t *)&icmp_packet[2] = net_checksum((uint16_t *)icmp_packet, 8);

    return ip_send_packet(dest_ip, IP_PROTO_ICMP, icmp_packet, 8);
}

/* ============================================================
   TCP Protocol (Basic)
   ============================================================ */
int tcp_connect(uint32_t dest_ip, uint16_t dest_port)
{
    /* In real implementation, would implement full TCP handshake */
    /* For now, simulate connection */

    vgacon_print("TCP connecting to ");
    char ip_str[16];
    net_ntoa(dest_ip, ip_str);
    vgacon_print(ip_str);
    char port_str[8];
    sprintf(port_str, ":%d\n", dest_port);
    vgacon_print(port_str);

    return 0;
}

int tcp_send(uint32_t dest_ip, uint16_t dest_port, uint8_t *data, uint16_t len)
{
    /* In real implementation, would build TCP packet */
    /* For now, just send as IP packet */

    return ip_send_packet(dest_ip, IP_PROTO_TCP, data, len);
}

/* ============================================================
   UDP Protocol
   ============================================================ */
int udp_send(uint32_t dest_ip, uint16_t dest_port, uint8_t *data, uint16_t len)
{
    uint8_t udp_packet[NET_MAX_PACKET_SIZE];

    /* Build UDP header */
    uint8_t *header = udp_packet;

    /* Source port */
    *(uint16_t *)&header[0] = 12345;
    /* Destination port */
    *(uint16_t *)&header[2] = dest_port;
    /* Length */
    *(uint16_t *)&header[4] = len + 8;
    /* Checksum */
    *(uint16_t *)&header[6] = 0;  /* Skip checksum for simplicity */

    /* Copy data */
    memcpy(header + 8, data, len);

    return ip_send_packet(dest_ip, IP_PROTO_UDP, udp_packet, len + 8);
}

/* ============================================================
   Network Utilities
   ============================================================ */
uint32_t net_aton(const char *ip_str)
{
    uint32_t ip = 0;
    int octet[4];
    sscanf(ip_str, "%d.%d.%d.%d", &octet[0], &octet[1], &octet[2], &octet[3]);

    ip = (octet[0] << 24) | (octet[1] << 16) | (octet[2] << 8) | octet[3];
    return ip;
}

void net_ntoa(uint32_t ip, char *ip_str)
{
    sprintf(ip_str, "%d.%d.%d.%d",
            (ip >> 24) & 0xFF,
            (ip >> 16) & 0xFF,
            (ip >> 8) & 0xFF,
            ip & 0xFF);
}

uint16_t net_checksum(uint16_t *data, uint16_t len)
{
    uint32_t sum = 0;

    while (len > 1) {
        sum += *data++;
        len -= 2;
    }

    if (len == 1) {
        sum += *(uint8_t *)data;
    }

    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);

    return (uint16_t)~sum;
}