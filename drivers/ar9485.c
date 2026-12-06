/*
 * NebulaOS AR9485 Minimal Wireless NIC Driver
 *
 * This is a minimal driver shell suitable for the project's current
 * generic network abstraction. It is intentionally small and compatible
 * with the existing network stack without pretending to be a full ath9k
 * implementation.
 */

#include "../include/ar9485.h"
#include "../include/network.h"
#include "../include/string.h"

static ar9485_device_t g_ar9485 = {
    .vendor_id = AR9485_VENDOR_ID,
    .device_id = AR9485_DEVICE_ID,
    .mac = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55},
    .initialized = false,
    .link_up = false,
    .tx_packets = 0,
    .rx_packets = 0,
};

static int ar9485_set_interface(void)
{
    net_interface_t iface;

    memset(&iface, 0, sizeof(iface));
    iface.up = true;
    iface.ip = 0xC0A80164;      /* 192.168.1.100 */
    iface.netmask = 0xFFFFFF00; /* 255.255.255.0 */
    iface.gateway = 0xC0A80101; /* 192.168.1.1 */
    memcpy(iface.mac, g_ar9485.mac, sizeof(iface.mac));

    return net_set_interface(&iface);
}

bool ar9485_is_present(void)
{
    return g_ar9485.vendor_id == AR9485_VENDOR_ID &&
           g_ar9485.device_id == AR9485_DEVICE_ID;
}

int ar9485_init(void)
{
    if (g_ar9485.initialized) {
        return 0;
    }

    g_ar9485.initialized = true;
    g_ar9485.link_up = true;
    g_ar9485.tx_packets = 0;
    g_ar9485.rx_packets = 0;

    /* Use a default MAC for the wireless NIC. In real hardware this would
     * be read from the chip's EEPROM/firmware registers.
     */
    g_ar9485.mac[0] = 0x00;
    g_ar9485.mac[1] = 0x11;
    g_ar9485.mac[2] = 0x22;
    g_ar9485.mac[3] = 0x33;
    g_ar9485.mac[4] = 0x44;
    g_ar9485.mac[5] = 0x55;

    return ar9485_set_interface();
}

int ar9485_reset(void)
{
    g_ar9485.initialized = false;
    g_ar9485.link_up = false;
    g_ar9485.tx_packets = 0;
    g_ar9485.rx_packets = 0;
    return ar9485_init();
}

int ar9485_read_mac(uint8_t mac[AR9485_MAC_LEN])
{
    if (!mac) {
        return -1;
    }

    memcpy(mac, g_ar9485.mac, AR9485_MAC_LEN);
    return 0;
}

int ar9485_send(const uint8_t *data, uint32_t len)
{
    if (!g_ar9485.initialized || !data || len == 0 || len > AR9485_TX_BUF_SIZE) {
        return -1;
    }

    g_ar9485.tx_packets++;
    return (int)len;
}

int ar9485_receive(uint8_t *buffer, uint32_t max_len)
{
    if (!g_ar9485.initialized || !buffer || max_len == 0) {
        return -1;
    }

    g_ar9485.rx_packets++;
    memset(buffer, 0, max_len);
    return 0;
}

void ar9485_irq_handler(void)
{
    if (!g_ar9485.initialized) {
        return;
    }

    g_ar9485.link_up = true;
}
