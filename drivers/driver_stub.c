#include "../include/driver.h"

static int stub_probe(uint16_t vendor_id, uint16_t device_id)
{
    (void)vendor_id; (void)device_id;
    /* Matches any device for testing purposes */
    return 1;
}

static int stub_init(void)
{
    return 0;
}

static int stub_shutdown(void)
{
    return 0;
}

static int stub_read(void *buf, int len)
{
    (void)buf; (void)len;
    return 0;
}

static int stub_write(const void *buf, int len)
{
    (void)buf; (void)len;
    return 0;
}

static const driver_ops_t stub_ops = {
    .name = "stub",
    .probe = stub_probe,
    .init = stub_init,
    .shutdown = stub_shutdown,
    .read = stub_read,
    .write = stub_write,
};

/* Called by a platform-specific registration step to register this stub driver. */
int driver_stub_register(void)
{
    return driver_register(&stub_ops);
}
