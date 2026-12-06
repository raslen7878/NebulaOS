/*
 * Spinlock Implementation
 */

#include "spinlock.h"

void spinlock_init(spinlock_t* lock)
{
    lock->locked = 0;
}

void spinlock_lock(spinlock_t* lock)
{
    while (__sync_lock_test_and_set(&lock->locked, 1)) {
        // Spin
        asm volatile("pause");
    }
}

void spinlock_unlock(spinlock_t* lock)
{
    __sync_lock_release(&lock->locked);
}