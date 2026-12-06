/* Minimal ethernet/stub implementations */
#include "network/net_stack.h"
#include <string.h>

int ethernet_init(void)
{
    return 0;
}

int ethernet_send(const void* data, unsigned int len)
{
    (void)data; (void)len;
    return 0;
}

int ethernet_receive(void* buffer, unsigned int maxlen)
{
    (void)buffer; (void)maxlen;
    return 0;
}
