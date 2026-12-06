/*
 * Compiler helper stubs for 32-bit arithmetic builtins.
 *
 * These are required when building without libgcc and without standard
 * library startup files in a bare-metal environment.
 */

#include <stdint.h>

unsigned long long __udivdi3(unsigned long long a, unsigned long long b)
{
    return a / b;
}

long long __moddi3(long long a, long long b)
{
    return a % b;
}

unsigned long long __umoddi3(unsigned long long a, unsigned long long b)
{
    return a % b;
}

long long __divdi3(long long a, long long b)
{
    return a / b;
}

long long __aeabi_idivmod(long long a, long long b)
{
    (void)a;
    (void)b;
    return 0;
}
