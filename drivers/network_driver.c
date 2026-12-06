#include "../include/driver.h"
#include "../include/network.h"

/* Optional register function called by driver_manager if present */
int driver_network_register(void) __attribute__((weak));

static int net_probe(uint16_t vendor_id, uint16_t device_id)
{
    (void)vendor_id; (void)device_id;
    /* For now assume the environment (QEMU) provides a compatible NIC */
    return 1;
}

static int net_init_wrapper(void)
{
    /* Log to serial only to avoid duplicate VGA output (vgacon is shown on screen) */
    serial_write_line("[drivers] net_init_wrapper: calling net_init()");
    int ret = net_init();
    if (ret == 0) {
        serial_write_line("[drivers] net_init_wrapper: net_init() returned 0");
    } else {
        serial_write_line("[drivers] net_init_wrapper: net_init() failed");
    }
    return ret;
}

static int net_shutdown(void)
{
    return 0;
}

static const driver_ops_t net_ops = {
    .name = "ne2000",
    .probe = net_probe,
    .init = net_init_wrapper,
    .shutdown = net_shutdown,
    .read = 0,
    .write = 0,
};

int driver_network_register(void)
{
    return driver_register(&net_ops);
}
