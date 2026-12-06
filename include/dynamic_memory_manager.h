/*
 * NebulaOS Dynamic Memory Management Header
 * 
 * Advanced intelligent memory management system
 */

#ifndef NEBULA_DYNAMIC_MEMORY_MANAGER_H
#define NEBULA_DYNAMIC_MEMORY_MANAGER_H

#include <types.h>

/* Memory Management States */
typedef enum {
    MEM_MGMT_BASIC = 0,       /* Basic management */
    MEM_MGMT_COMPRESSED = 1,   /* Compressed memory */
    MEM_MGMT_PREDICTIVE = 2,   /* Predictive caching */
    MEM_MGMT_QUANTUM = 3,      /* Quantum memory */
    MEM_MGMT_HIERARCHICAL = 4, /* Hierarchical management */
    MEM_MGMT_OMNISCIENT = 5    /* Omniscient management */
} memory_mgmt_state_t;

/* Main Functions */
int dynamic_memory_manager_init(void);
int dynamic_memory_get_status(void);
int dynamic_memory_test_all_modes(void);

/* Memory Management Functions */
int dynamic_memory_set_state(memory_mgmt_state_t state);
void* intelligent_malloc(uint32_t size);

/* Performance Metrics */
float dynamic_memory_get_performance_improvement(void);

#endif /* NEBULA_DYNAMIC_MEMORY_MANAGER_H */
