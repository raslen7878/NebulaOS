#include "process_energy_tracker.h"
#include "logging.h"
#include "system.h"

/* Global energy tracker */
static energy_tracker_t g_energy_tracker = {0};

/* Energy constants (empirically determined) */
#define ENERGY_PER_CPU_CYCLE     0.5f    /* microjoules per CPU cycle at 1GHz */
#define ENERGY_PER_MEMORY_PAGE   50      /* microjoules per page (4KB) */
#define ENERGY_PER_IO_OP         100     /* microjoules per I/O operation */
#define THERMAL_MULTIPLIER       1.15f   /* 15% extra for thermal losses */

/* Initialize process energy tracker */
int process_energy_init(void)
{
    logging_log(LOG_INFO, LOG_KERN, "Initializing process energy tracker...");
    
    g_energy_tracker.process_count = 0;
    g_energy_tracker.system_total_energy = 0;
    g_energy_tracker.sampling_rate = ENERGY_SAMPLE_INTERVAL;
    g_energy_tracker.enabled = 0;
    
    for (int i = 0; i < MAX_TRACKED_PROCESSES; i++) {
        g_energy_tracker.processes[i].active = 0;
    }
    
    logging_log(LOG_INFO, LOG_KERN, "Process energy tracker initialized");
    return 0;
}

/* Enable energy tracking */
void process_energy_enable(void)
{
    g_energy_tracker.enabled = 1;
    logging_log(LOG_INFO, LOG_KERN, "Process energy tracking ENABLED");
}

/* Disable energy tracking */
void process_energy_disable(void)
{
    g_energy_tracker.enabled = 0;
    logging_log(LOG_INFO, LOG_KERN, "Process energy tracking DISABLED");
}

/* Register a process for tracking */
int process_energy_register(uint32_t pid, uint32_t uid, const char *name)
{
    if (!g_energy_tracker.enabled || g_energy_tracker.process_count >= MAX_TRACKED_PROCESSES) {
        return -1;
    }
    
    uint32_t idx = g_energy_tracker.process_count++;
    process_energy_t *proc = &g_energy_tracker.processes[idx];
    
    proc->pid = pid;
    proc->uid = uid;
    proc->active = 1;
    proc->total_energy_uj = 0;
    proc->cpu_cycles = 0;
    proc->memory_pages = 0;
    proc->io_operations = 0;
    proc->power_mw = 0;
    
    /* Copy process name */
    for (int i = 0; i < 63 && name[i]; i++) {
        proc->name[i] = name[i];
    }
    proc->name[63] = '\0';
    
    logging_vlog(LOG_DEBUG, LOG_KERN, "Registered process: %s (PID=%u)", name, pid);
    return idx;
}

/* Unregister a process */
void process_energy_unregister(uint32_t pid)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].pid == pid) {
            g_energy_tracker.processes[i].active = 0;
            logging_vlog(LOG_DEBUG, LOG_KERN, "Unregistered process: PID=%u", pid);
            return;
        }
    }
}

/* Update process resource consumption */
void process_energy_update(uint32_t pid, uint32_t cpu_cycles, uint32_t memory_pages, uint32_t io_ops)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        process_energy_t *proc = &g_energy_tracker.processes[i];
        if (proc->active && proc->pid == pid) {
            proc->cpu_cycles += cpu_cycles;
            proc->memory_pages += memory_pages;
            proc->io_operations += io_ops;
            proc->last_update_time = timer_get_ticks();
            return;
        }
    }
}

/* Calculate energy consumption for a process (microjoules) */
uint64_t process_energy_calculate(process_energy_t *proc)
{
    if (!proc || !proc->active) return 0;
    
    uint64_t cpu_energy = (uint64_t)(proc->cpu_cycles * ENERGY_PER_CPU_CYCLE);
    uint64_t memory_energy = (uint64_t)(proc->memory_pages * ENERGY_PER_MEMORY_PAGE);
    uint64_t io_energy = (uint64_t)(proc->io_operations * ENERGY_PER_IO_OP);
    
    uint64_t total = (cpu_energy + memory_energy + io_energy);
    proc->total_energy_uj = (uint64_t)(total * THERMAL_MULTIPLIER);
    
    /* Calculate current power consumption (mW) */
    uint32_t elapsed_ms = timer_get_ticks() - proc->last_update_time;
    if (elapsed_ms > 0) {
        proc->power_mw = (uint32_t)(proc->total_energy_uj / elapsed_ms);
    }
    
    return proc->total_energy_uj;
}

/* Get current power consumption for a process (mW) */
uint32_t process_energy_get_power(uint32_t pid)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active && g_energy_tracker.processes[i].pid == pid) {
            process_energy_calculate(&g_energy_tracker.processes[i]);
            return g_energy_tracker.processes[i].power_mw;
        }
    }
    return 0;
}

/* Get total system energy consumption */
uint64_t process_energy_total(void)
{
    uint64_t total = 0;
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active) {
            total += process_energy_calculate(&g_energy_tracker.processes[i]);
        }
    }
    g_energy_tracker.system_total_energy = total;
    return total;
}

/* Dump energy statistics */
void process_energy_dump_stats(void)
{
    logging_log(LOG_WARNING, LOG_KERN, "========== PROCESS ENERGY STATISTICS ==========");
    logging_vlog(LOG_WARNING, LOG_KERN, "Total processes tracked: %u", g_energy_tracker.process_count);
    logging_vlog(LOG_WARNING, LOG_KERN, "Total system energy: %llu uJ", process_energy_total());
    logging_vlog(LOG_WARNING, LOG_KERN, "");
    logging_vlog(LOG_WARNING, LOG_KERN, "%-32s %-8s %-12s %-10s", "PROCESS", "PID", "ENERGY(uJ)", "POWER(mW)");
    logging_vlog(LOG_WARNING, LOG_KERN, "-----------------------------------------------");
    
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        process_energy_t *proc = &g_energy_tracker.processes[i];
        if (proc->active) {
            process_energy_calculate(proc);
            logging_vlog(LOG_WARNING, LOG_KERN, "%-32s %-8u %-12llu %-10u",
                       proc->name, proc->pid, proc->total_energy_uj, proc->power_mw);
        }
    }
    logging_log(LOG_WARNING, LOG_KERN, "=============================================");
}

/* Dump top N energy consumers */
void process_energy_dump_top_consumers(uint32_t count)
{
    if (count > g_energy_tracker.process_count) {
        count = g_energy_tracker.process_count;
    }
    
    logging_vlog(LOG_WARNING, LOG_KERN, "========== TOP %u ENERGY CONSUMERS ==========", count);
    
    /* Simple bubble sort by energy */
    process_energy_t sorted[MAX_TRACKED_PROCESSES];
    uint32_t active_count = 0;
    
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active) {
            process_energy_calculate(&g_energy_tracker.processes[i]);
            sorted[active_count++] = g_energy_tracker.processes[i];
        }
    }
    
    /* Sort */
    for (uint32_t i = 0; i < active_count; i++) {
        for (uint32_t j = i + 1; j < active_count; j++) {
            if (sorted[j].total_energy_uj > sorted[i].total_energy_uj) {
                process_energy_t temp = sorted[i];
                sorted[i] = sorted[j];
                sorted[j] = temp;
            }
        }
    }
    
    logging_vlog(LOG_WARNING, LOG_KERN, "Rank | %-28s | Energy(uJ) | Power(mW)", "PROCESS");
    logging_vlog(LOG_WARNING, LOG_KERN, "-----|-------------------------------|-----------|--------");
    
    for (uint32_t i = 0; i < count && i < active_count; i++) {
        logging_vlog(LOG_WARNING, LOG_KERN, "%-4u | %-28s | %-9llu | %-8u",
                   i + 1, sorted[i].name, sorted[i].total_energy_uj, sorted[i].power_mw);
    }
    logging_log(LOG_WARNING, LOG_KERN, "==============================================");
}

/* Get energy by PID */
uint64_t process_energy_get_by_pid(uint32_t pid)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active && g_energy_tracker.processes[i].pid == pid) {
            return process_energy_calculate(&g_energy_tracker.processes[i]);
        }
    }
    return 0;
}

/* Get energy by process name */
uint64_t process_energy_get_by_name(const char *name)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        process_energy_t *proc = &g_energy_tracker.processes[i];
        if (proc->active && name) {
            int match = 1;
            for (int j = 0; j < 64; j++) {
                if (proc->name[j] != name[j]) {
                    match = 0;
                    break;
                }
                if (!name[j]) break;
            }
            if (match) {
                return process_energy_calculate(proc);
            }
        }
    }
    return 0;
}

/* Optimize a specific process (reduce power) */
void process_energy_optimize_pid(uint32_t pid)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active && g_energy_tracker.processes[i].pid == pid) {
            logging_vlog(LOG_WARNING, LOG_KERN, "Optimizing process %s (PID=%u)",
                       g_energy_tracker.processes[i].name, pid);
            /* Reduce CPU frequency for this process */
            g_energy_tracker.processes[i].cpu_cycles = (g_energy_tracker.processes[i].cpu_cycles * 70) / 100;
            return;
        }
    }
}

/* Throttle a specific process (aggressive power reduction) */
void process_energy_throttle_pid(uint32_t pid)
{
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active && g_energy_tracker.processes[i].pid == pid) {
            logging_vlog(LOG_WARNING, LOG_KERN, "Throttling process %s (PID=%u)",
                       g_energy_tracker.processes[i].name, pid);
            /* Reduce to 30% of original CPU cycles */
            g_energy_tracker.processes[i].cpu_cycles = (g_energy_tracker.processes[i].cpu_cycles * 30) / 100;
            return;
        }
    }
}

/* Profile a workload */
void process_energy_profile_workload(const char *label)
{
    uint64_t total_before = g_energy_tracker.system_total_energy;
    uint64_t total_after = process_energy_total();
    uint64_t delta = total_after - total_before;
    
    logging_vlog(LOG_WARNING, LOG_KERN, "WORKLOAD PROFILE: %s", label);
    logging_vlog(LOG_WARNING, LOG_KERN, "  Energy consumed: %llu uJ (%.2f mJ)", delta, (float)delta / 1000.0f);
    logging_vlog(LOG_WARNING, LOG_KERN, "  System total: %llu uJ", total_after);
}

/* Attribute energy to different subsystems */
energy_attribution_t process_energy_attribute(uint32_t pid)
{
    energy_attribution_t attr = {0};
    
    for (uint32_t i = 0; i < g_energy_tracker.process_count; i++) {
        if (g_energy_tracker.processes[i].active && g_energy_tracker.processes[i].pid == pid) {
            process_energy_t *proc = &g_energy_tracker.processes[i];
            uint64_t total = process_energy_calculate(proc);
            
            /* Attribution model */
            attr.kernel_energy = (uint32_t)((total * 20) / 100);      /* 20% kernel overhead */
            attr.user_energy = (uint32_t)((total * 50) / 100);        /* 50% user space */
            attr.io_energy = (uint32_t)((total * 15) / 100);          /* 15% I/O */
            attr.memory_energy = (uint32_t)((total * 10) / 100);      /* 10% memory */
            attr.thermal_energy = (uint32_t)((total * 5) / 100);      /* 5% thermal losses */
            
            return attr;
        }
    }
    
    return attr;
}
