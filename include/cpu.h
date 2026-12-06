#ifndef NEBULA_CPU_H
#define NEBULA_CPU_H

#include "types.h"

#define CPU_FEATURE_FPU     (1u << 0)
#define CPU_FEATURE_SSE     (1u << 1)
#define CPU_FEATURE_SSE2    (1u << 2)
#define CPU_FEATURE_SSE3    (1u << 3)
#define CPU_FEATURE_SSSE3   (1u << 4)
#define CPU_FEATURE_SSE4_1  (1u << 5)
#define CPU_FEATURE_SSE4_2  (1u << 6)
#define CPU_FEATURE_NX      (1u << 7)
#define CPU_FEATURE_PAE     (1u << 8)
#define CPU_FEATURE_VMX     (1u << 9)
#define CPU_FEATURE_X86_64  (1u << 10)

typedef void (*cpu_scheduler_hook_t)(uint32_t ticks);

typedef struct {
    char vendor[13];
    uint32_t family;
    uint32_t model;
    uint32_t stepping;
    uint32_t cores;
    uint32_t threads;
    uint32_t features;
    uint32_t scheduler_ticks;
    bool x86_64;
    bool fpu;
    bool sse;
    bool sse2;
    bool sse3;
    bool ssse3;
    bool sse4_1;
    bool sse4_2;
    bool nx;
    bool pae;
    bool vmx;
} cpu_info_t;

int cpu_init(void);
const cpu_info_t *cpu_get_info(void);
bool cpu_has_feature(uint32_t feature);
uint32_t cpu_get_core_count(void);
uint32_t cpu_get_thread_count(void);
void cpu_halt(void);
void cpu_set_scheduler_hook(cpu_scheduler_hook_t hook);
void cpu_scheduler_tick(uint32_t ticks);
uint32_t cpu_get_scheduler_ticks(void);

#endif
