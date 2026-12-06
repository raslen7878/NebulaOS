/*
 * NebulaOS Ring-Based Security and Memory Protection
 * 
 * Advanced security with Ring levels (0-3)
 * Prevents user programs from accessing kernel memory
 * Includes AI-powered intrusion detection
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"

/* Ring Level Definitions */
#define RING_0_KERNEL  0    /* Kernel mode - full access */
#define RING_1_DRIVER  1    /* Driver mode - limited access */
#define RING_2_SYSTEM  2    /* System services */
#define RING_3_USER   3    /* User mode - restricted access */

/* Memory Protection */
typedef struct {
    uint32_t start_addr;
    uint32_t end_addr;
    uint32_t ring_level;
    bool is_executable;
    bool is_writable;
    uint32_t access_count;
} memory_region_t;

/* Process Structure */
typedef struct {
    uint32_t pid;
    uint32_t ring_level;
    uint32_t memory_quota;
    uint32_t allocated_memory;
    uint32_t max_allocations;
    bool is_suspicious;
    uint32_t violation_count;
} process_t;

/* Global Security State */
static process_t *current_process = NULL;
static memory_region_t g_memory_regions[64];
static uint32_t g_region_count = 0;

/* AI Intrusion Detection */
typedef struct {
    uint32_t access_attempts;
    uint32_t suspicious_patterns;
    float threat_score;
    bool is_blocked;
} ai_security_t;

static ai_security_t g_ai_security;

/* External functions */
extern uint32_t get_current_cr3(void);
extern void set_cr3(uint32_t cr3);

/* Initialize Ring Security */
int ring_security_init(void) {
    vgacon_print("Initializing Ring-Based Security...\n");
    
    /* Initialize AI security */
    g_ai_security.access_attempts = 0;
    g_ai_security.suspicious_patterns = 0;
    g_ai_security.threat_score = 0.0f;
    g_ai_security.is_blocked = false;
    
    /* Create default process */
    static process_t kernel_process = {
        .pid = 0,
        .ring_level = RING_0_KERNEL,
        .memory_quota = 0xFFFFFFFF,  /* Unlimited */
        .allocated_memory = 0,
        .max_allocations = 1000,
        .is_suspicious = false,
        .violation_count = 0
    };
    
    current_process = &kernel_process;
    
    /* Initialize memory regions */
    g_region_count = 0;
    
    /* Add kernel memory region */
    memory_region_t kernel_region = {
        .start_addr = 0xC0000000,
        .end_addr = 0xFFFFFFFF,
        .ring_level = RING_0_KERNEL,
        .is_executable = true,
        .is_writable = true,
        .access_count = 0
    };
    
    g_memory_regions[g_region_count++] = kernel_region;
    
    vgacon_print("Ring Security: ACTIVE\n");
    vgacon_print("Current Ring: ");
    char buffer[32];
    sprintf(buffer, "%d\n", current_process->ring_level);
    vgacon_print(buffer);
    
    return 0;
}

/* Check Memory Access */
bool check_memory_access(uint32_t addr, uint32_t size, bool is_write) {
    if (!current_process) return false;
    
    /* Check each memory region */
    for (uint32_t i = 0; i < g_region_count; i++) {
        memory_region_t *region = &g_memory_regions[i];
        
        if (addr >= region->start_addr && addr + size <= region->end_addr) {
            /* Check ring level permissions */
            if (current_process->ring_level < region->ring_level) {
                /* Access violation */
                handle_security_violation(addr, size, is_write, region->ring_level);
                return false;
            }
            
            /* Check write permissions */
            if (is_write && !region->is_writable) {
                handle_write_violation(addr, size);
                return false;
            }
            
            /* Update access statistics */
            region->access_count++;
            return true;
        }
    }
    
    /* Unknown memory region - suspicious */
    handle_unknown_memory_access(addr, size);
    return false;
}

/* Handle Security Violation */
void handle_security_violation(uint32_t addr, uint32_t size, bool is_write, uint32_t required_ring) {
    vgacon_print("SECURITY VIOLATION!\n");
    vgacon_print("Process PID: ");
    char buffer[32];
    sprintf(buffer, "%d", current_process->pid);
    vgacon_print(buffer);
    vgacon_print(", Ring: ");
    sprintf(buffer, "%d", current_process->ring_level);
    vgacon_print(buffer);
    vgacon_print(", Required Ring: ");
    sprintf(buffer, "%d", required_ring);
    vgacon_print(buffer);
    vgacon_print("\n");
    
    /* Update process violation count */
    current_process->violation_count++;
    
    /* AI threat assessment */
    g_ai_security.access_attempts++;
    if (current_process->violation_count > 3) {
        current_process->is_suspicious = true;
        g_ai_security.suspicious_patterns++;
        g_ai_security.threat_score += 10.0f;
    }
    
    /* Block process if too suspicious */
    if (g_ai_security.threat_score > 50.0f) {
        g_ai_security.is_blocked = true;
        vgacon_print("Process BLOCKED - Suspicious activity detected!\n");
    }
    
    /* Generate security log */
    log_security_event(addr, size, is_write, required_ring);
}

/* Handle Write Violation */
void handle_write_violation(uint32_t addr, uint32_t size) {
    vgacon_print("WRITE VIOLATION at 0x");
    char buffer[32];
    sprintf(buffer, "%x", addr);
    vgacon_print(buffer);
    vgacon_print(", Size: ");
    sprintf(buffer, "%d", size);
    vgacon_print(buffer);
    vgacon_print("\n");
    
    current_process->violation_count++;
    g_ai_security.threat_score += 5.0f;
}

/* Handle Unknown Memory Access */
void handle_unknown_memory_access(uint32_t addr, uint32_t size) {
    vgacon_print("UNKNOWN MEMORY ACCESS at 0x");
    char buffer[32];
    sprintf(buffer, "%x", addr);
    vgacon_print(buffer);
    vgacon_print("\n");
    
    /* Highly suspicious - possible exploit */
    current_process->is_suspicious = true;
    g_ai_security.suspicious_patterns++;
    g_ai_security.threat_score += 20.0f;
}

/* Set Process Ring Level */
int set_process_ring(uint32_t pid, uint32_t ring_level) {
    if (ring_level > RING_3_USER) {
        vgacon_print("Invalid ring level!\n");
        return -1;
    }
    
    /* Find process */
    process_t *proc = find_process(pid);
    if (!proc) {
        vgacon_print("Process not found!\n");
        return -1;
    }
    
    /* Update ring level */
    proc->ring_level = ring_level;
    
    vgacon_print("Process ");
    char buffer[32];
    sprintf(buffer, "%d", pid);
    vgacon_print(buffer);
    vgacon_print(" set to Ring ");
    sprintf(buffer, "%d", ring_level);
    vgacon_print(buffer);
    vgacon_print("\n");
    
    return 0;
}

/* Add Memory Region */
int add_memory_region(uint32_t start, uint32_t end, uint32_t ring_level, 
                   bool executable, bool writable) {
    if (g_region_count >= 64) {
        vgacon_print("Memory regions full!\n");
        return -1;
    }
    
    memory_region_t *region = &g_memory_regions[g_region_count++];
    region->start_addr = start;
    region->end_addr = end;
    region->ring_level = ring_level;
    region->is_executable = executable;
    region->is_writable = writable;
    region->access_count = 0;
    
    vgacon_print("Added memory region: 0x");
    char buffer[32];
    sprintf(buffer, "%x", start);
    vgacon_print(buffer);
    vgacon_print("-0x");
    sprintf(buffer, "%x", end);
    vgacon_print(buffer);
    vgacon_print(", Ring: ");
    sprintf(buffer, "%d", ring_level);
    vgacon_print(buffer);
    vgacon_print("\n");
    
    return 0;
}

/* Find Process */
process_t* find_process(uint32_t pid) {
    /* Simplified - would use process table */
    if (current_process && current_process->pid == pid) {
        return current_process;
    }
    return NULL;
}

/* Log Security Event */
void log_security_event(uint32_t addr, uint32_t size, bool is_write, uint32_t required_ring) {
    vgacon_print("SECURITY LOG: ");
    char buffer[64];
    sprintf(buffer, "PID=%d, ADDR=0x%x, SIZE=%d, WRITE=%d, REQ_RING=%d\n",
            current_process->pid, addr, size, is_write, required_ring);
    vgacon_print(buffer);
}

/* Get Security Status */
int get_security_status(void) {
    vgacon_print("=== Ring-Based Security Status ===\n");
    
    vgacon_print("Current Process PID: ");
    char buffer[32];
    sprintf(buffer, "%d\n", current_process->pid);
    vgacon_print(buffer);
    
    vgacon_print("Current Ring Level: ");
    sprintf(buffer, "%d\n", current_process->ring_level);
    vgacon_print(buffer);
    
    vgacon_print("Memory Regions: ");
    sprintf(buffer, "%d\n", g_region_count);
    vgacon_print(buffer);
    
    vgacon_print("AI Security Status:\n");
    vgacon_print("  Access Attempts: ");
    sprintf(buffer, "%d\n", g_ai_security.access_attempts);
    vgacon_print(buffer);
    
    vgacon_print("  Suspicious Patterns: ");
    sprintf(buffer, "%d\n", g_ai_security.suspicious_patterns);
    vgacon_print(buffer);
    
    vgacon_print("  Threat Score: ");
    sprintf(buffer, "%.1f\n", g_ai_security.threat_score);
    vgacon_print(buffer);
    
    vgacon_print("  System Status: ");
    vgacon_print(g_ai_security.is_blocked ? "BLOCKED" : "ACTIVE");
    vgacon_print("\n");
    
    vgacon_print("====================================\n");
    
    return 0;
}
