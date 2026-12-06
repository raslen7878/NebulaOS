/* Minimal network stack stubs */
#include "network/net_stack.h"

int net_stack_init(void)
{
    return 0;
}

int net_stack_send(const char* proto, const void* data, unsigned int len)
{
    (void)proto; (void)data; (void)len;
    return 0;
}
