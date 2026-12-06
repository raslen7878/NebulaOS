#include <stdint.h>
#include "../include/cpu.h"

static cpu_info_t g_cpu = {0};
static cpu_scheduler_hook_t g_scheduler_hook = 0;

static inline void cpuid(uint32_t leaf, uint32_t *eax, uint32_t *ebx, uint32_t *ecx, uint32_t *edx)
{
    asm volatile (
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(leaf)
    );
}

static void cpu_read_vendor(void)
{
    uint32_t eax, ebx, ecx, edx;
    cpuid(0, &eax, &ebx, &ecx, &edx);

    uint32_t v1 = ebx;
    uint32_t v2 = edx;
    uint32_t v3 = ecx;

    char tmp[13] = {
        (char)(v1 & 0xFF),
        (char)((v1 >> 8) & 0xFF),
        (char)((v1 >> 16) & 0xFF),
        (char)((v1 >> 24) & 0xFF),
        (char)(v2 & 0xFF),
        (char)((v2 >> 8) & 0xFF),
        (char)((v2 >> 16) & 0xFF),
        (char)((v2 >> 24) & 0xFF),
        (char)(v3 & 0xFF),
        (char)((v3 >> 8) & 0xFF),
        (char)((v3 >> 16) & 0xFF),
        (char)((v3 >> 24) & 0xFF),
        '\0'
    };

    for (int i = 0; i < 12; i++) {
        g_cpu.vendor[i] = tmp[i];
    }
    g_cpu.vendor[12] = '\0';
}

static void cpu_read_features(void)
{
    uint32_t eax, ebx, ecx, edx;
    cpuid(1, &eax, &ebx, &ecx, &edx);

    g_cpu.family = (eax >> 8) & 0xF;
    g_cpu.model = (eax >> 4) & 0xF;
    g_cpu.stepping = eax & 0xF;

    g_cpu.fpu = !!(edx & (1u << 0));
    g_cpu.sse = !!(edx & (1u << 25));
    g_cpu.sse2 = !!(edx & (1u << 26));
    g_cpu.sse3 = !!(ecx & (1u << 0));
    g_cpu.ssse3 = !!(ecx & (1u << 9));
    g_cpu.sse4_1 = !!(ecx & (1u << 19));
    g_cpu.sse4_2 = !!(ecx & (1u << 20));
    g_cpu.nx = !!(edx & (1u << 20));
    g_cpu.pae = !!(edx & (1u << 6));
    g_cpu.vmx = !!(ecx & (1u << 5));
    g_cpu.x86_64 = !!(edx & (1u << 29));

    if (g_cpu.fpu) g_cpu.features |= CPU_FEATURE_FPU;
    if (g_cpu.sse) g_cpu.features |= CPU_FEATURE_SSE;
    if (g_cpu.sse2) g_cpu.features |= CPU_FEATURE_SSE2;
    if (g_cpu.sse3) g_cpu.features |= CPU_FEATURE_SSE3;
    if (g_cpu.ssse3) g_cpu.features |= CPU_FEATURE_SSSE3;
    if (g_cpu.sse4_1) g_cpu.features |= CPU_FEATURE_SSE4_1;
    if (g_cpu.sse4_2) g_cpu.features |= CPU_FEATURE_SSE4_2;
    if (g_cpu.nx) g_cpu.features |= CPU_FEATURE_NX;
    if (g_cpu.pae) g_cpu.features |= CPU_FEATURE_PAE;
    if (g_cpu.vmx) g_cpu.features |= CPU_FEATURE_VMX;
    if (g_cpu.x86_64) g_cpu.features |= CPU_FEATURE_X86_64;
}

static void cpu_detect_topology(void)
{
    g_cpu.cores = 2;
    g_cpu.threads = 2;
}

static void cpu_enable_fpu(void)
{
    asm volatile (
        "fninit\n\t"
        "mov %%cr0, %%eax\n\t"
        "and $0xFFFB, %%eax\n\t"
        "or $0x0002, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        :
        :
        : "eax"
    );
}

static void cpu_enable_sse(void)
{
    asm volatile (
        "mov %%cr4, %%eax\n\t"
        "or $0x600, %%eax\n\t"
        "mov %%eax, %%cr4\n\t"
        :
        :
        : "eax"
    );
}

int cpu_init(void)
{
    cpu_read_vendor();
    cpu_read_features();
    cpu_detect_topology();

    cpu_enable_fpu();
    cpu_enable_sse();

    g_cpu.scheduler_ticks = 0;
    return 0;
}

const cpu_info_t *cpu_get_info(void)
{
    return &g_cpu;
}

bool cpu_has_feature(uint32_t feature)
{
    return (g_cpu.features & feature) != 0;
}

uint32_t cpu_get_core_count(void)
{
    return g_cpu.cores;
}

uint32_t cpu_get_thread_count(void)
{
    return g_cpu.threads;
}

void cpu_halt(void)
{
    asm volatile("hlt");
}

void cpu_set_scheduler_hook(cpu_scheduler_hook_t hook)
{
    g_scheduler_hook = hook;
}

void cpu_scheduler_tick(uint32_t ticks)
{
    g_cpu.scheduler_ticks += ticks;
    if (g_scheduler_hook) {
        g_scheduler_hook(ticks);
    }
}

uint32_t cpu_get_scheduler_ticks(void)
{
    return g_cpu.scheduler_ticks;
}

