/*
 * NebulaOS Scheduler Test Header
 */

#ifndef NEBULA_SCHEDULER_TEST_H
#define NEBULA_SCHEDULER_TEST_H

#include "types.h"

int scheduler_test_start(void);
int scheduler_test_stop(void);
uint32_t scheduler_test_get_ticks(void);
int scheduler_test_is_running(void);

#endif /* NEBULA_SCHEDULER_TEST_H */
