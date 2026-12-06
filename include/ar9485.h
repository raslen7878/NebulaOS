/*
 * NebulaOS AR9485 Minimal Wireless NIC Driver Definition
 *
 * This is a minimal, project-compatible driver shell for the
 * Qualcomm Atheros AR9485 wireless adapter.
 */

#ifndef NEBULA_AR9485_H
#define NEBULA_AR9485_H

#include "types.h"

#define AR9485_VENDOR_ID   0x168c
#define AR9485_DEVICE_ID   0x0032

#define AR9485_MAC_LEN     6
#define AR9485_TX_BUF_SIZE 1500
#define AR9485_RX_BUF_SIZE 1500

typedef struct {
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t mac[AR9485_MAC_LEN];
    bool initialized;
    bool link_up;
    uint32_t tx_packets;
    uint32_t rx_packets;
} ar9485_device_t;

int ar9485_init(void);
int ar9485_reset(void);
int ar9485_read_mac(uint8_t mac[AR9485_MAC_LEN]);
int ar9485_send(const uint8_t *data, uint32_t len);
int ar9485_receive(uint8_t *buffer, uint32_t max_len);
void ar9485_irq_handler(void);
bool ar9485_is_present(void);

#endif /* NEBULA_AR9485_H */
