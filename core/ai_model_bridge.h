/*
 * ai_model_bridge.h - AI Model Between CPU and RAM
 *
 * Intelligent bridge that uses RAM monitor data and predictor
 * outputs to make smart decisions about data prefetching,
 * caching, and placement between CPU and RAM.
 */

#ifndef AI_MODEL_BRIDGE_H
#define AI_MODEL_BRIDGE_H

#include "ram_monitor.h"
#include "access_predictor.h"
#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Constants
 * =========================== */
#define AMB_MAX_NEURAL_NODES     128
#define AMB_MAX_CONNECTIONS      512
#define AMB_DECISION_HISTORY     64
#define AMB_MAGIC              0x41494D42  /* "AIMB" */

/* Neural network node types */
#define AMB_NODE_INPUT           0
#define AMB_NODE_HIDDEN           1
#define AMB_NODE_OUTPUT           2

/* Decision types */
#define AMB_DECISION_PREFETCH    0
#define AMB_DECISION_CACHE       1
#define AMB_DECISION_EVICT       2
#define AMB_DECISION_PIN         3
#define AMB_DECISION_MIGRATE     4

/* ===========================
 * Data Structures
 * =========================== */

/* Neural network node */
typedef struct {
    uint8_t  type;               /* Input, Hidden, Output */
    uint8_t  activation;         /* 0-255 activation level */
    int32_t  bias;               /* Node bias value */
    uint64_t associated_addr;    /* Memory address this node represents */
    uint32_t fire_count;         /* How many times node fired */
} amb_neural_node_t;

/* Connection between nodes */
typedef struct {
    uint16_t from_node;
    uint16_t to_node;
    int16_t  weight;             /* Connection weight (-32768 to 32767) */
    uint32_t usage_count;        /* How often this connection was used */
} amb_connection_t;

/* AI decision */
typedef struct {
    uint8_t  decision_type;      /* Prefetch, Cache, Evict, etc. */
    uint64_t target_addr;        /* Target memory address */
    uint32_t size;               /* Data size */
    uint8_t  confidence;         /* 0-100 */
    uint64_t timestamp;          /* When decision was made */
    bool     executed;           /* Whether decision was executed */
    bool     correct;            /* Whether decision was correct */
} amb_decision_t;

/* AI Model Bridge control block */
typedef struct {
    uint32_t magic;
    uint16_t version;

    /* Neural network */
    amb_neural_node_t nodes[AMB_MAX_NEURAL_NODES];
    amb_connection_t connections[AMB_MAX_CONNECTIONS];
    uint16_t active_nodes;
    uint16_t active_connections;

    /* Learning parameters */
    uint8_t  learning_rate;      /* 1-255, how fast to adapt */
    uint8_t  confidence_threshold; /* Minimum confidence for action */

    /* Decision history */
    amb_decision_t decisions[AMB_DECISION_HISTORY];
    uint32_t decision_head;
    uint32_t decision_count;

    /* Statistics */
    uint32_t total_decisions;
    uint32_t correct_decisions;
    uint32_t ai_accuracy;         /* 0-100 */
    uint32_t prefetches_issued;
    uint32_t cache_operations;
    uint32_t evictions;

    /* Integration with other modules */
    rm_control_block_t *monitor;    /* RAM monitor reference */
    ap_control_block_t *predictor;  /* Access predictor reference */

    /* Performance metrics */
    uint32_t time_saved_us;       /* Total time saved by AI decisions */
    uint32_t bytes_prefetched;
    uint32_t cache_hit_improvement; /* % improvement over baseline */

    /* Timing */
    uint32_t init_time_us;
    uint32_t last_decision_time_us;

    /* State */
    bool     is_training;         /* Currently in training mode */
    bool     is_running;
} amb_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/**
 * Initialize AI model bridge
 * @param ctrl Control block pointer
 * @param monitor RAM monitor reference
 * @param predictor Access predictor reference
 * @return 0 on success
 */
int ai_model_bridge_init(amb_control_block_t *ctrl,
                         rm_control_block_t *monitor,
                         ap_control_block_t *predictor);

/**
 * Start AI model bridge
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int ai_model_bridge_start(amb_control_block_t *ctrl);

/**
 * Stop AI model bridge
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int ai_model_bridge_stop(amb_control_block_t *ctrl);

/**
 * Process new data and generate AI decision
 * @param ctrl Control block pointer
 * @param addr Memory address that was accessed
 * @param size Access size
 * @return Pointer to decision or NULL
 */
amb_decision_t* ai_model_bridge_process_access(amb_control_block_t *ctrl,
                                               uint64_t addr,
                                               uint32_t size);

/**
 * Make a decision using the neural network
 * @param ctrl Control block pointer
 * @param predictions Array of predictions from predictor
 * @param prediction_count Number of predictions
 * @return Number of decisions made
 */
int ai_model_bridge_make_decisions(amb_control_block_t *ctrl,
                                   ap_prediction_t *predictions,
                                   uint32_t prediction_count);

/**
 * Execute a decision (prefetch, cache, etc.)
 * @param ctrl Control block pointer
 * @param decision Decision to execute
 * @return 0 on success
 */
int ai_model_bridge_execute_decision(amb_control_block_t *ctrl,
                                     amb_decision_t *decision);

/**
 * Train the neural network based on outcome
 * @param ctrl Control block pointer
 * @param was_correct true if last decision was correct
 * @return 0 on success
 */
int ai_model_bridge_train(amb_control_block_t *ctrl, bool was_correct);

/**
 * Activate neural network nodes based on input
 * @param ctrl Control block pointer
 * @param input_addr Input address
 * @param input_size Input size
 */
void ai_model_bridge_activate_nodes(amb_control_block_t *ctrl,
                                    uint64_t input_addr,
                                    uint32_t input_size);

/**
 * Get recent decisions
 * @param ctrl Control block pointer
 * @param out Array to store decisions
 * @param count Number of decisions to retrieve
 * @return Number of decisions retrieved
 */
int ai_model_bridge_get_decisions(amb_control_block_t *ctrl,
                                  amb_decision_t *out,
                                  uint32_t count);

/**
 * Get AI accuracy percentage
 * @param ctrl Control block pointer
 * @return Accuracy 0-100
 */
uint32_t ai_model_bridge_get_accuracy(amb_control_block_t *ctrl);

/**
 * Print AI model statistics
 * @param ctrl Control block pointer
 */
void ai_model_bridge_print_stats(const amb_control_block_t *ctrl);

#endif /* AI_MODEL_BRIDGE_H */
