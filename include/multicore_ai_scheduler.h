/*
 * NebulaOS Multi-Core AI Scheduler Header
 * 
 * Advanced AI-powered task scheduling system
 */

#ifndef NEBULA_MULTICORE_AI_SCHEDULER_H
#define NEBULA_MULTICORE_AI_SCHEDULER_H

#include <types.h>

/* Scheduler States */
typedef enum {
    SCHEDULER_BASIC = 0,      /* Basic round-robin */
    SCHEDULER_PRIORITY = 1,    /* Priority-based */
    SCHEDULER_ADAPTIVE = 2,    /* Adaptive scheduling */
    SCHEDULER_AI = 3,         /* AI-powered scheduling */
    SCHEDULER_QUANTUM = 4,     /* Quantum scheduling */
    SCHEDULER_OMNISCIENT = 5   /* Omniscient scheduling */
} scheduler_state_t;

/* Task Structure */
typedef struct task {
    uint32_t task_id;
    uint32_t priority;
    uint32_t cpu_affinity;
    uint32_t execution_time_ms;
    uint32_t memory_usage_mb;
    uint32_t io_operations;
    float cpu_intensity;
    bool is_realtime;
    bool is_computation_intensive;
    bool is_io_intensive;
    uint32_t deadline_ms;
    float ai_score;
    struct task *next;
} task_t;

/* Main Functions */
int multicore_ai_scheduler_init(void);
int scheduler_get_status(void);
int scheduler_test_all_modes(void);

/* Scheduler Functions */
int scheduler_set_state(scheduler_state_t state);
task_t* scheduler_create_task(uint32_t priority, float cpu_intensity, bool is_realtime);
int scheduler_schedule_next_task(void);
int scheduler_optimize_performance(void);

/* Performance Metrics */
float scheduler_get_performance_improvement(void);
uint32_t scheduler_get_power_savings_percent(void);

#endif /* NEBULA_MULTICORE_AI_SCHEDULER_H */
