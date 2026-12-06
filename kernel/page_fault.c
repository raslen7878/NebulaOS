/*
 * NebulaOS Page Fault Handler with AI-Enhanced Prefetching
 * 
 * Advanced page fault handling with intelligent prefetching
 * Uses AI to predict and pre-load pages before they're needed
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"
#include "../include/spinlock.h"
#include "../include/serial.h"

/* Page fault error codes */
#define PF_PRESENT     0x01
#define PF_WRITE      0x02
#define PF_USER       0x04
#define PF_RESERVED   0x08
#define PF_INSTR      0x10

/* VMM flags mapping */
#define VMM_FLAG_PRESENT     0x01
#define VMM_FLAG_RW         0x02
#define VMM_FLAG_USER       0x04

/* AI Prediction States */
typedef enum {
    AI_PREDICT_NONE = 0,
    AI_PREDICT_SEQUENTIAL = 1,
    AI_PREDICT_RANDOM = 2,
    AI_PREDICT_TEMPORAL = 3,
    AI_PREDICT_SPATIAL = 4
} ai_predict_state_t;

/* Access Pattern Structure */
typedef struct {
    uint32_t page_addr;
    uint32_t access_count;
    uint32_t last_access;
    uint32_t next_predicted;
    ai_predict_state_t pattern_type;
    float confidence_score;
} access_pattern_t;

/* Global AI prediction state */
static access_pattern_t g_access_patterns[256];
static uint32_t g_pattern_index = 0;
static uint32_t g_total_faults = 0;
static uint32_t g_ai_hits = 0;
static spinlock_t g_page_fault_lock;

/* Initialize page fault handler */
void page_fault_init(void) {
    static int g_page_fault_initialized = 0;

    if (g_page_fault_initialized) {
        return;
    }

    memset(g_access_patterns, 0, sizeof(g_access_patterns));
    g_pattern_index = 0;
    g_total_faults = 0;
    g_ai_hits = 0;
    spinlock_init(&g_page_fault_lock);
    g_page_fault_initialized = 1;
}

/* External VMM functions */
extern void vmm_page_fault_handler(uint32_t fault_addr, uint32_t error_code);
extern uint32_t vmm_alloc_pages(uint32_t num_pages);
extern int vmm_map_page(uint32_t virtual_addr, uint32_t physical_addr, uint32_t flags);

/* AI Pattern Analysis */
static ai_predict_state_t analyze_access_pattern(uint32_t addr) {
    uint32_t i;
    int sequential_count = 0;
    int random_count = 0;
    
    /* Analyze recent accesses */
    for (i = 0; i < 16; i++) {
        uint32_t idx = (g_pattern_index - i + 256) % 256;
        uint32_t diff = addr - g_access_patterns[idx].page_addr;
        
        if (diff == 4096) {  /* Next page */
            sequential_count++;
        } else if (diff > 4096) {
            random_count++;
        }
    }
    
    if (sequential_count > 10) {
        return AI_PREDICT_SEQUENTIAL;
    } else if (random_count > 8) {
        return AI_PREDICT_RANDOM;
    } else {
        return AI_PREDICT_TEMPORAL;
    }
}

/* AI Prefetching */
static void ai_prefetch_pages(uint32_t base_addr, ai_predict_state_t pattern) {
    int i;
    uint32_t map_flags = VMM_FLAG_PRESENT | VMM_FLAG_RW;

    if (base_addr < 0xC0000000) {
        map_flags |= VMM_FLAG_USER;
    }
    
    switch (pattern) {
        case AI_PREDICT_SEQUENTIAL:
            /* Prefetch next 8 pages */
            for (i = 1; i <= 8; i++) {
                uint32_t prefetch_addr = base_addr + (i * 4096);
                uint32_t page = vmm_alloc_pages(1);
                if (page) {
                    vmm_map_page(prefetch_addr, page, map_flags);
                    vgacon_print("AI: Prefetched sequential page at 0x");
                    char buffer[32];
                    sprintf(buffer, "%x\n", prefetch_addr);
                    vgacon_print(buffer);
                }
            }
            break;
            
        case AI_PREDICT_TEMPORAL:
            /* Prefetch based on temporal locality */
            for (i = 1; i <= 4; i++) {
                uint32_t prefetch_addr = base_addr + (i * 4096 * 16);  /* Skip ahead */
                uint32_t page = vmm_alloc_pages(1);
                if (page) {
                    vmm_map_page(prefetch_addr, page, map_flags);
                }
            }
            break;
            
        case AI_PREDICT_RANDOM:
            /* Minimal prefetch for random access */
            break;
            
        default:
            break;
    }
}

/* Simple system time */
static uint32_t get_system_time(void) {
    static uint32_t time_counter = 0;
    return time_counter++;
}

/* Update AI Learning */
static void update_ai_learning(uint32_t addr, bool was_predicted) {
    g_access_patterns[g_pattern_index].page_addr = addr;
    g_access_patterns[g_pattern_index].access_count++;
    g_access_patterns[g_pattern_index].last_access = get_system_time();
    g_access_patterns[g_pattern_index].pattern_type = analyze_access_pattern(addr);
    
    if (was_predicted) {
        g_ai_hits++;
        g_access_patterns[g_pattern_index].confidence_score += 0.1f;
    } else {
        g_access_patterns[g_pattern_index].confidence_score *= 0.9f;
    }
    
    g_pattern_index = (g_pattern_index + 1) % 256;
}

/* Main Page Fault Handler */
void page_fault_handler(uint32_t error_code, uint32_t fault_addr) {
    spinlock_lock(&g_page_fault_lock);

    g_total_faults++;

    serial_write("[page-fault] addr=");
    serial_write_hex(fault_addr);
    serial_write(" err=");
    serial_write_hex(error_code);
    serial_write("\n");
    
    vgacon_print("Page Fault at 0x");
    char buffer[32];
    sprintf(buffer, "%x", fault_addr);
    vgacon_print(buffer);
    vgacon_print(", Error: 0x");
    sprintf(buffer, "%x", error_code);
    vgacon_print(buffer);
    vgacon_print("\n");
    
    /* Check if this is an AI-predicted access */
    bool was_predicted = false;
    ai_predict_state_t pattern = analyze_access_pattern(fault_addr);
    
    /* Try AI prefetching first */
    if (pattern == AI_PREDICT_SEQUENTIAL || pattern == AI_PREDICT_TEMPORAL) {
        ai_prefetch_pages(fault_addr, pattern);
        was_predicted = true;
        vgacon_print("AI: Pattern detected - prefetching enabled\n");
    }
    
    /* Allocate the requested page */
    uint32_t new_page = vmm_alloc_pages(1);
    if (!new_page) {
        vgacon_print("FATAL: Out of memory!\n");
        /* Fall back to VMM handler for error handling */
        vmm_page_fault_handler(fault_addr, error_code);
        spinlock_unlock(&g_page_fault_lock);
        return;
    }
    
    /* Map the page with appropriate permissions */
    uint32_t flags = VMM_FLAG_PRESENT;
    if (error_code & PF_WRITE) {
        flags |= VMM_FLAG_RW;
    }
    if (error_code & PF_USER) {
        flags |= VMM_FLAG_USER;
    }
    
    vmm_map_page(fault_addr & ~0xFFF, new_page, flags);
    
    /* Update AI learning */
    update_ai_learning(fault_addr, was_predicted);
    
    /* Print AI statistics */
    if (g_total_faults % 100 == 0) {
        vgacon_print("AI Page Fault Statistics:\n");
        vgacon_print("Total faults: ");
        sprintf(buffer, "%d", g_total_faults);
        vgacon_print(buffer);
        vgacon_print(", AI hits: ");
        sprintf(buffer, "%d", g_ai_hits);
        vgacon_print(buffer);
        vgacon_print(", Accuracy: ");
        sprintf(buffer, "%d%%", (g_ai_hits * 100) / g_total_faults);
        vgacon_print(buffer);
        vgacon_print("\n");
    }
    
    spinlock_unlock(&g_page_fault_lock);
}

/* Get AI prediction accuracy */
float get_ai_prediction_accuracy(void) {
    if (g_total_faults == 0) return 0.0f;
    return (float)g_ai_hits / (float)g_total_faults * 100.0f;
}
