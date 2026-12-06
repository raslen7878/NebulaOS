/* Minimal IP stack stubs */
#include "network/net_stack.h"
#include <stdint.h>

int ip_init(void)
{
    return 0;
}

int ip_send(uint32_t dst_ip, const void* data, unsigned int len)
{
    (void)dst_ip; (void)data; (void)len;
    return 0;
}
