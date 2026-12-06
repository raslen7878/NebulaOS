/*
 * NebulaOS Ultra-Fast Data Bridge Header
 * 
 * High-speed data transfer between CPU and Hard Disk
 * Maximum performance with AI optimization
 */

#ifndef NEBULA_ULTRA_FAST_DATA_BRIDGE_H
#define NEBULA_ULTRA_FAST_DATA_BRIDGE_H

#include <types.h>

/* Data Bridge States */
typedef enum {
    BRIDGE_IDLE = 0,         /* Idle - 0.2W */
    BRIDGE_ACTIVE = 1,       /* Active transfer - 2W */
    BRIDGE_TURBO = 2,        /* Turbo mode - 5W */
    BRIDGE_BURST = 3         /* Burst mode - 8W */
} bridge_state_t;

/* Transfer Modes */
typedef enum {
    TRANSFER_SEQUENTIAL = 0,  /* Sequential - 100MB/s */
    TRANSFER_RANDOM = 1,      /* Random - 50MB/s */
    TRANSFER_BURST = 2,       /* Burst - 500MB/s */
    TRANSFER_PARALLEL = 3,    /* Parallel - 200MB/s */
    TRANSFER_AI_OPTIMIZED = 4 /* AI Optimized - 800MB/s */
} transfer_mode_t;

/* Main Functions */
int ultra_fast_bridge_init(void);
int bridge_get_performance_status(void);

/* Data Transfer Functions */
int bridge_transfer_data(void *cpu_data, void *disk_data, uint32_t size, transfer_mode_t mode);
int bridge_parallel_transfer(void **cpu_buffers, void **disk_buffers, uint32_t *sizes, int count);
int bridge_burst_transfer(void *data, uint32_t size);

/* Power Management */
int bridge_set_power_mode(bridge_state_t mode);

/* Advanced Features */
int bridge_toggle_ai_optimization(void);
int bridge_toggle_parallel_mode(void);

/* Performance Metrics */
float bridge_get_speed_improvement(void);

/* State Names */
extern const char *bridge_state_names[];
extern const char *transfer_mode_names[];

#endif /* NEBULA_ULTRA_FAST_DATA_BRIDGE_H */
