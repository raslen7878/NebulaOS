/*
 * net_firewall.h - Firmware-Level Network Firewall
 * 
 * Revolutionary: Packet filtering at firmware level BEFORE OS loads
 * Deep packet inspection + troll responses for attackers
 * 
 * Features:
 * - Deep packet inspection
 * - Port scan detection
 * - SYN flood protection
 * - Fake port responses
 * - Troll responses for attackers
 * - IP blacklisting
 * - Protocol anomaly detection
 */

#ifndef HWTBL_NET_FIREWALL_H
#define HWTBL_NET_FIREWALL_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define NETFW_MAGIC             0x4E455446  /* "NETF" */
#define NETFW_MAX_RULES         64
#define NETFW_MAX_BLACKLIST     256
#define NETFW_MAX_FAKE_PORTS    32
#define NETFW_PACKET_BUFFER     1514       /* Ethernet MTU */

/* ===========================
 * Firewall Actions
 * =========================== */
typedef enum {
    NETFW_ACTION_ALLOW = 0,
    NETFW_ACTION_DENY = 1,
    NETFW_ACTION_TROLL = 2,      /* Send troll response */
    NETFW_ACTION_SLOW_DOWN = 3,  /* Artificially delay responses */
    NETFW_ACTION_FAKE = 4,       /* Send fake service response */
    NETFW_ACTION_LOG = 5         /* Log and allow */
} netfw_action_t;

/* ===========================
 * Rule Definition
 * =========================== */
typedef struct {
    uint32_t rule_id;
    uint8_t  protocol;            /* TCP/UDP/ICMP */
    uint16_t src_port;
    uint16_t dst_port;
    uint32_t src_ip;
    uint32_t dst_ip;
    uint8_t  action;              /* netfw_action_t */
    uint8_t  priority;            /* 0-255 (255 = highest) */
    uint32_t match_count;
    uint32_t last_match_time_ms;
    bool     active;
    bool     is_troll_rule;
    uint8_t  reserved[2];
} __attribute__((packed)) netfw_rule_t;

/* ===========================
 * Blacklist Entry
 * =========================== */
typedef struct {
    uint32_t ip_address;
    uint32_t block_count;
    uint32_t first_seen_ms;
    uint32_t last_seen_ms;
    uint8_t  reason;
    uint8_t  reserved[3];
} __attribute__((packed)) netfw_blacklist_entry_t;

/* ===========================
 * Fake Port Service
 * =========================== */
typedef struct {
    uint16_t port;
    uint8_t  protocol;
    bool     open;                /* Pretend port is open */
    bool     slow_response;
    uint32_t response_delay_ms;  /* Artificial delay */
    char     fake_banner[64];     /* Fake service banner */
} __attribute__((packed)) netfw_fake_port_t;

/* ===========================
 * Packet Structure
 * =========================== */
typedef struct {
    uint32_t src_ip;
    uint32_t dst_ip;
    uint16_t src_port;
    uint16_t dst_port;
    uint8_t  protocol;
    uint8_t  flags;               /* TCP flags */
    uint16_t size;
    uint8_t  payload[NETFW_PACKET_BUFFER];
    uint32_t timestamp_ms;
} __attribute__((packed)) netfw_packet_t;

/* ===========================
 * Firewall Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Rules */
    netfw_rule_t rules[NETFW_MAX_RULES];
    uint32_t rule_count;
    
    /* Blacklist */
    netfw_blacklist_entry_t blacklist[NETFW_MAX_BLACKLIST];
    uint32_t blacklist_count;
    
    /* Fake ports */
    netfw_fake_port_t fake_ports[NETFW_MAX_FAKE_PORTS];
    uint32_t fake_port_count;
    
    /* Statistics */
    uint32_t total_packets;
    uint32_t allowed_packets;
    uint32_t denied_packets;
    uint32_t troll_responses_sent;
    uint32_t attacks_detected;
    uint32_t port_scans_detected;
    uint32_t syn_floods_detected;
    uint32_t ips_blacklisted;
    
    /* Current packet */
    netfw_packet_t current_packet;
    bool     packet_pending;
    
    /* Status */
    bool     active;
    bool     deep_inspection_enabled;
    uint32_t uptime_ms;
    
    uint32_t reserved[16];
} __attribute__((packed)) net_firewall_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize network firewall */
int net_firewall_init(net_firewall_t *fw);

/* Add firewall rule */
int net_firewall_add_rule(net_firewall_t *fw, const netfw_rule_t *rule);

/* Add IP to blacklist */
int net_firewall_blacklist_ip(net_firewall_t *fw, uint32_t ip, uint8_t reason);

/* Add fake port service */
int net_firewall_add_fake_port(net_firewall_t *fw, const netfw_fake_port_t *port);

/* Process incoming packet */
int net_firewall_process_packet(net_firewall_t *fw, const netfw_packet_t *pkt);

/* Detect port scan */
bool net_firewall_detect_port_scan(net_firewall_t *fw, uint32_t src_ip);

/* Detect SYN flood */
bool net_firewall_detect_syn_flood(net_firewall_t *fw, uint32_t src_ip);

/* Send troll response to attacker */
int net_firewall_send_troll_response(net_firewall_t *fw, uint32_t dst_ip);

/* Send fake service banner */
int net_firewall_send_fake_banner(net_firewall_t *fw, uint32_t dst_ip, uint16_t port);

/* Get statistics */
int net_firewall_get_stats(const net_firewall_t *fw,
                            uint32_t *total, uint32_t *denied,
                            uint32_t *trolled, uint32_t *attacks);

/* Print firewall status */
void net_firewall_print_status(const net_firewall_t *fw);

#endif /* HWTBL_NET_FIREWALL_H */
