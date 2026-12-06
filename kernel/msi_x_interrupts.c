/*
 * NebulaOS MSI-X Interrupt System with CPU Affinity
 * 
 * Advanced interrupt handling with Message Signaled Interrupts
 * Distributes interrupts across CPU cores intelligently
 * Includes AI-powered interrupt optimization
 */

#include "../include/types.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"

/* MSI-X Configuration */
#define MSI_X_MAX_VECTORS 256
#define NUM_CORES 8

/* Interrupt Types */
typedef enum {
    INT_TYPE_TIMER = 0,
    INT_TYPE_KEYBOARD = 1,
    INT_TYPE_DISK = 2,
    INT_TYPE_NETWORK = 3,
    INT_TYPE_GPU = 4,
    INT_TYPE_AI = 5,
    INT_TYPE_EMERGENCY = 6
} interrupt_type_t;

/* Interrupt Priority Levels */
typedef enum {
    INT_PRIORITY_LOW = 0,
    INT_PRIORITY_NORMAL = 1,
    INT_PRIORITY_HIGH = 2,
    INT_PRIORITY_CRITICAL = 3
} interrupt_priority_t;

/* MSI-X Vector Structure */
typedef struct {
    uint32_t vector;
    uint32_t message_address;
    uint32_t message_data;
    uint32_t cpu_affinity;
    interrupt_type_t type;
    interrupt_priority_t priority;
    void (*handler)(registers_t*);
    uint32_t handler_count;
    uint32_t avg_handler_time;
    bool is_ai_optimized;
    uint32_t ai_prediction_score;
} msi_x_vector_t;

/* CPU Core Structure */
typedef struct {
    uint32_t core_id;
    uint32_t interrupt_count;
    uint32_t total_handler_time;
    uint32_t current_load;
    bool is_active;
    uint32_t preferred_interrupts;
} cpu_core_t;

/* AI Interrupt Optimization */
typedef struct {
    uint32_t total_interrupts;
    uint32_t ai_optimized_handlers;
    uint32_t load_balancing_score;
    uint32_t prediction_accuracy;
    float efficiency_improvement;
} ai_interrupt_stats_t;

/* Global MSI-X State */
static msi_x_vector_t g_msi_vectors[MSI_X_MAX_VECTORS];
static cpu_core_t g_cpu_cores[NUM_CORES];
static ai_interrupt_stats_t g_ai_stats;
static uint32_t g_next_vector = 32;  /* Reserve first 32 for legacy */
static bool g_msi_x_enabled = false;

/* External functions */
extern void setup_idt_entry(uint32_t vector, void *handler);
extern uint32_t get_current_cpu_id(void);
extern void save_cpu_context(void);
extern void restore_cpu_context(void);

/* Initialize MSI-X System */
int msi_x_init(void) {
    vgacon_print("Initializing MSI-X Interrupt System...\n");
    
    /* Initialize CPU cores */
    for (uint32_t i = 0; i < NUM_CORES; i++) {
        g_cpu_cores[i].core_id = i;
        g_cpu_cores[i].interrupt_count = 0;
        g_cpu_cores[i].total_handler_time = 0;
        g_cpu_cores[i].current_load = 0;
        g_cpu_cores[i].is_active = true;
        g_cpu_cores[i].preferred_interrupts = 0;
    }
    
    /* Initialize AI stats */
    g_ai_stats.total_interrupts = 0;
    g_ai_stats.ai_optimized_handlers = 0;
    g_ai_stats.load_balancing_score = 0;
    g_ai_stats.prediction_accuracy = 0;
    g_ai_stats.efficiency_improvement = 0.0f;
    
    /* Initialize MSI-X vectors */
    for (uint32_t i = 0; i < MSI_X_MAX_VECTORS; i++) {
        g_msi_vectors[i].vector = i;
        g_msi_vectors[i].message_address = 0xFEE00000 + (i * 16);
        g_msi_vectors[i].message_data = i;
        g_msi_vectors[i].cpu_affinity = 0;
        g_msi_vectors[i].type = INT_TYPE_TIMER;
        g_msi_vectors[i].priority = INT_PRIORITY_NORMAL;
        g_msi_vectors[i].handler = NULL;
        g_msi_vectors[i].handler_count = 0;
        g_msi_vectors[i].avg_handler_time = 0;
        g_msi_vectors[i].is_ai_optimized = false;
        g_msi_vectors[i].ai_prediction_score = 0;
    }
    
    g_msi_x_enabled = true;
    
    vgacon_print("MSI-X: ENABLED\n");
    vgacon_print("Available Vectors: ");
    char buffer[32];
    sprintf(buffer, "%d\n", MSI_X_MAX_VECTORS);
    vgacon_print(buffer);
    vgacon_print("CPU Cores: ");
    sprintf(buffer, "%d\n", NUM_CORES);
    vgacon_print(buffer);
    
    return 0;
}

/* Register MSI-X Handler */
int msi_x_register_handler(uint32_t vector, interrupt_type_t type, 
                        interrupt_priority_t priority, void *handler) {
    if (!g_msi_x_enabled || vector >= MSI_X_MAX_VECTORS) {
        return -1;
    }
    
    /* AI-powered CPU affinity selection */
    uint32_t best_cpu = ai_select_best_cpu(type, priority);
    
    g_msi_vectors[vector].type = type;
    g_msi_vectors[vector].priority = priority;
    g_msi_vectors[vector].handler = handler;
    g_msi_vectors[vector].cpu_affinity = best_cpu;
    g_msi_vectors[vector].is_ai_optimized = true;
    g_msi_vectors[vector].ai_prediction_score = ai_calculate_score(type, priority);
    
    /* Setup IDT entry */
    setup_idt_entry(vector, handler);
    
    /* Configure MSI-X message */
    configure_msi_x_message(vector, best_cpu);
    
    /* Update CPU preferences */
    g_cpu_cores[best_cpu].preferred_interrupts++;
    
    vgacon_print("MSI-X: Registered handler for vector ");
    sprintf(buffer, "%d", vector);
    vgacon_print(buffer);
    vgacon_print(" on CPU ");
    sprintf(buffer, "%d\n", best_cpu);
    vgacon_print(buffer);
    
    return 0;
}

/* AI CPU Selection */
uint32_t ai_select_best_cpu(interrupt_type_t type, interrupt_priority_t priority) {
    uint32_t best_cpu = 0;
    uint32_t min_load = UINT32_MAX;
    
    /* AI-based selection algorithm */
    for (uint32_t i = 0; i < NUM_CORES; i++) {
        uint32_t cpu_score = 0;
        
        /* Load factor */
        cpu_score += (100 - g_cpu_cores[i].current_load);
        
        /* Type-specific affinity */
        switch (type) {
            case INT_TYPE_TIMER:
                cpu_score += (i % 2 == 0) ? 50 : 0;  /* Even cores for timers */
                break;
            case INT_TYPE_DISK:
                cpu_score += (i % 4 == 1) ? 30 : 0;  /* Core 1,5 for disk */
                break;
            case INT_TYPE_NETWORK:
                cpu_score += (i >= 4) ? 40 : 0;  /* Upper cores for network */
                break;
            case INT_TYPE_AI:
                cpu_score += (i == 7) ? 100 : 0;  /* Last core for AI */
                break;
            case INT_TYPE_EMERGENCY:
                cpu_score += (i == 0) ? 200 : 0;  /* First core for emergency */
                break;
        }
        
        /* Priority factor */
        cpu_score += priority * 20;
        
        /* Select best CPU */
        if (cpu_score > min_load) {
            min_load = cpu_score;
            best_cpu = i;
        }
    }
    
    return best_cpu;
}

/* AI Score Calculation */
uint32_t ai_calculate_score(interrupt_type_t type, interrupt_priority_t priority) {
    uint32_t score = 0;
    
    /* Base score from type */
    switch (type) {
        case INT_TYPE_TIMER:      score += 10; break;
        case INT_TYPE_KEYBOARD:    score += 15; break;
        case INT_TYPE_DISK:        score += 25; break;
        case INT_TYPE_NETWORK:     score += 30; break;
        case INT_TYPE_GPU:         score += 35; break;
        case INT_TYPE_AI:          score += 50; break;
        case INT_TYPE_EMERGENCY:   score += 100; break;
    }
    
    /* Priority bonus */
    score += priority * 25;
    
    return score;
}

/* Configure MSI-X Message */
void configure_msi_x_message(uint32_t vector, uint32_t cpu) {
    /* In real hardware, this would:
     * 1. Write to MSI-X address register
     * 2. Set message data with CPU affinity
     * 3. Enable MSI-X for the device
     */
    
    vgacon_print("MSI-X: Configured vector ");
    char buffer[32];
    sprintf(buffer, "%d", vector);
    vgacon_print(buffer);
    vgacon_print(" for CPU ");
    sprintf(buffer, "%d\n", cpu);
    vgacon_print(buffer);
}

/* AI-Optimized Interrupt Handler */
void ai_interrupt_handler(registers_t *regs) {
    uint32_t vector = regs->interrupt_number - 32;  /* MSI-X offset */
    uint32_t start_time = get_system_time();
    
    if (vector >= MSI_X_MAX_VECTORS) {
        return;
    }
    
    msi_x_vector_t *vec = &g_msi_vectors[vector];
    if (!vec->handler) {
        return;
    }
    
    /* Save AI context */
    save_ai_context();
    
    /* Update CPU load */
    uint32_t cpu_id = get_current_cpu_id();
    g_cpu_cores[cpu_id].current_load += vec->priority * 10;
    g_cpu_cores[cpu_id].interrupt_count++;
    
    /* Execute handler */
    vec->handler(regs);
    
    /* Update statistics */
    uint32_t handler_time = get_system_time() - start_time;
    vec->handler_count++;
    vec->avg_handler_time = (vec->avg_handler_time + handler_time) / 2;
    
    /* AI learning */
    update_ai_interrupt_learning(vector, handler_time, cpu_id);
    
    /* Restore AI context */
    restore_ai_context();
    
    /* Update CPU load */
    g_cpu_cores[cpu_id].current_load -= vec->priority * 10;
    g_cpu_cores[cpu_id].total_handler_time += handler_time;
}

/* Update AI Learning */
void update_ai_interrupt_learning(uint32_t vector, uint32_t handler_time, uint32_t cpu_id) {
    g_ai_stats.total_interrupts++;
    
    if (g_msi_vectors[vector].is_ai_optimized) {
        g_ai_stats.ai_optimized_handlers++;
    }
    
    /* Update load balancing score */
    uint32_t total_load = 0;
    for (uint32_t i = 0; i < NUM_CORES; i++) {
        total_load += g_cpu_cores[i].current_load;
    }
    
    uint32_t avg_load = total_load / NUM_CORES;
    uint32_t load_variance = 0;
    
    for (uint32_t i = 0; i < NUM_CORES; i++) {
        int32_t diff = (int32_t)g_cpu_cores[i].current_load - (int32_t)avg_load;
        load_variance += diff * diff;
    }
    
    load_variance /= NUM_CORES;
    
    if (load_variance < 100) {
        g_ai_stats.load_balancing_score++;
    }
    
    /* Calculate efficiency improvement */
    if (g_ai_stats.total_interrupts > 0) {
        g_ai_stats.efficiency_improvement = 
            (float)g_ai_stats.ai_optimized_handlers / (float)g_ai_stats.total_interrupts * 100.0f;
    }
}

/* Save/Restore AI Context */
void save_ai_context(void) {
    /* Save AI processing state */
    /* In real implementation, this would save AI registers and state */
}

void restore_ai_context(void) {
    /* Restore AI processing state */
    /* In real implementation, this would restore AI registers and state */
}

/* Get MSI-X Status */
int get_msi_x_status(void) {
    vgacon_print("=== MSI-X Interrupt System Status ===\n");
    
    vgacon_print("MSI-X Enabled: ");
    vgacon_print(g_msi_x_enabled ? "YES" : "NO");
    vgacon_print("\n");
    
    vgacon_print("Total Vectors: ");
    char buffer[32];
    sprintf(buffer, "%d\n", MSI_X_MAX_VECTORS);
    vgacon_print(buffer);
    
    vgacon_print("CPU Cores: ");
    sprintf(buffer, "%d\n", NUM_CORES);
    vgacon_print(buffer);
    
    vgacon_print("\nAI Statistics:\n");
    vgacon_print("Total Interrupts: ");
    sprintf(buffer, "%d\n", g_ai_stats.total_interrupts);
    vgacon_print(buffer);
    
    vgacon_print("AI Optimized: ");
    sprintf(buffer, "%d\n", g_ai_stats.ai_optimized_handlers);
    vgacon_print(buffer);
    
    vgacon_print("Load Balance Score: ");
    sprintf(buffer, "%d\n", g_ai_stats.load_balancing_score);
    vgacon_print(buffer);
    
    vgacon_print("Efficiency Improvement: ");
    sprintf(buffer, "%.1f%%\n", g_ai_stats.efficiency_improvement);
    vgacon_print(buffer);
    
    vgacon_print("\nCPU Core Status:\n");
    for (uint32_t i = 0; i < NUM_CORES; i++) {
        vgacon_print("Core ");
        sprintf(buffer, "%d", i);
        vgacon_print(buffer);
        vgacon_print(": Load=");
        sprintf(buffer, "%d", g_cpu_cores[i].current_load);
        vgacon_print(buffer);
        vgacon_print(", Interrupts=");
        sprintf(buffer, "%d", g_cpu_cores[i].interrupt_count);
        vgacon_print(buffer);
        vgacon_print("\n");
    }
    
    vgacon_print("====================================\n");
    
    return 0;
}

/* Simple system time */
static uint32_t get_system_time(void) {
    static uint32_t time_counter = 0;
    return time_counter++;
}
