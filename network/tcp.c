/* Minimal TCP stub */
#include "network/net_stack.h"

int tcp_init(void)
{
    return 0;
}

int tcp_send(int sock, const void* data, unsigned int len)
{
    (void)sock; (void)data; (void)len;
    return 0;
}
