/*
 * access_predictor.h - CPU Access Pattern Predictor
 *
 * Analyzes access history and predicts what data the CPU
 * will request next. Feeds predictions to AI model.
 */

#ifndef ACCESS_PREDICTOR_H
#define ACCESS_PREDICTOR_H

#include "ram_monitor.h"
#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Constants
 * =========================== */
#define AP_MAX_PATTERNS          64
#define AP_MAX_PREDICTIONS       32
#define AP_HISTORY_WINDOW        256
#define AP_MAGIC                 0x41505244  /* "APRD" */

/* ===========================
 * Data Structures
 * =========================== */

/* Detected access pattern */
typedef struct {
    uint64_t base_addr;          /* Pattern base address */
    uint32_t stride;             /* Access stride */
    uint32_t page_size;          /* Typical access size */
    uint8_t  pattern_type;       /* 0=Sequential, 1=Strided, 2=Random, 3=Temporal */
    uint8_t  confidence;         /* 0-100 prediction confidence */
    uint32_t match_count;        /* How many times pattern matched */
    uint32_t total_occurrences;  /* Total times observed */
    uint64_t last_seen;          /* Last occurrence timestamp */
} ap_pattern_t;

/* Prediction result */
typedef struct {
    uint64_t predicted_addr;     /* Next predicted address */
    uint32_t predicted_size;     /* Expected access size */
    uint8_t  confidence;         /* 0-100 */
    uint8_t  priority;           /* 0-255, prefetch priority */
    uint64_t predicted_time_us;  /* When access is expected */
} ap_prediction_t;

/* Predictor control block */
typedef struct {
    uint32_t magic;
    uint16_t version;

    /* Pattern database */
    ap_pattern_t patterns[AP_MAX_PATTERNS];
    uint32_t active_patterns;

    /* Recent access window */
    uint64_t recent_accesses[AP_HISTORY_WINDOW];
    uint32_t recent_head;
    uint32_t recent_count;

    /* Predictions */
    ap_prediction_t predictions[AP_MAX_PREDICTIONS];
    uint32_t prediction_count;

    /* Statistics */
    uint32_t total_predictions;
    uint32_t correct_predictions;
    uint32_t prediction_accuracy;  /* 0-100 */

    /* Pattern analysis */
    uint32_t sequential_count;
    uint32_t strided_count;
    uint32_t random_count;
    uint32_t temporal_count;

    /* Timing */
    uint32_t init_time_us;
    uint32_t last_predict_time_us;
} ap_control_block_t;

/* ===========================
 * API Functions
 * =========================== */

/**
 * Initialize predictor
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int access_predictor_init(ap_control_block_t *ctrl);

/**
 * Start prediction engine
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int access_predictor_start(ap_control_block_t *ctrl);

/**
 * Stop prediction engine
 * @param ctrl Control block pointer
 * @return 0 on success
 */
int access_predictor_stop(ap_control_block_t *ctrl);

/**
 * Feed access event to predictor
 * @param ctrl Control block pointer
 * @param addr Accessed address
 * @param size Access size
 */
void access_predictor_feed(ap_control_block_t *ctrl, uint64_t addr, uint32_t size);

/**
 * Generate predictions
 * @param ctrl Control block pointer
 * @param count Number of predictions to generate (max AP_MAX_PREDICTIONS)
 * @return Number of predictions generated
 */
int access_predictor_generate(ap_control_block_t *ctrl, uint32_t count);

/**
 * Get current predictions
 * @param ctrl Control block pointer
 * @param out Array to store predictions
 * @param max_out Maximum predictions to return
 * @return Number of predictions returned
 */
int access_predictor_get_predictions(ap_control_block_t *ctrl, ap_prediction_t *out, uint32_t max_out);

/**
 * Validate a prediction after access occurs
 * @param ctrl Control block pointer
 * @param actual_addr Actually accessed address
 * @return true if prediction was correct
 */
bool access_predictor_validate(ap_control_block_t *ctrl, uint64_t actual_addr);

/**
 * Detect patterns from history
 * @param ctrl Control block pointer
 * @param monitor RAM monitor for history data
 * @return Number of patterns detected
 */
int access_predictor_detect_patterns(ap_control_block_t *ctrl, rm_control_block_t *monitor);

/**
 * Get dominant pattern type
 * @param ctrl Control block pointer
 * @return Pattern type (0=Sequential, 1=Strided, 2=Random, 3=Temporal)
 */
uint8_t access_predictor_get_dominant_pattern(ap_control_block_t *ctrl);

/**
 * Print predictor statistics
 * @param ctrl Control block pointer
 */
void access_predictor_print_stats(const ap_control_block_t *ctrl);

#endif /* ACCESS_PREDICTOR_H */
