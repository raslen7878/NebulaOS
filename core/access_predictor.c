/*
 * access_predictor.c - CPU Access Pattern Predictor Implementation
 *
 * Analyzes access history and predicts what data the CPU
 * will request next. Feeds predictions to AI model.
 */

#include "access_predictor.h"
#include <string.h>

/* ===========================
 * Internal State
 * =========================== */
static bool g_predictor_running = false;

/* ===========================
 * Timing Functions
 * =========================== */

static uint32_t get_timestamp_us(void)
{
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return (uint32_t)(((uint64_t)hi << 32 | lo) / 3.2);
}

/* ===========================
 * Initialization
 * =========================== */

int access_predictor_init(ap_control_block_t *ctrl)
{
    if (!ctrl) return -1;

    memset(ctrl, 0, sizeof(ap_control_block_t));

    ctrl->magic = AP_MAGIC;
    ctrl->version = 0x0001;

    ctrl->active_patterns = 0;
    ctrl->prediction_count = 0;
    ctrl->recent_head = 0;
    ctrl->recent_count = 0;

    ctrl->init_time_us = get_timestamp_us();

    return 0;
}

int access_predictor_start(ap_control_block_t *ctrl)
{
    if (!ctrl || ctrl->magic != AP_MAGIC) return -1;

    g_predictor_running = true;

    return 0;
}

int access_predictor_stop(ap_control_block_t *ctrl)
{
    if (!ctrl) return -1;

    g_predictor_running = false;

    return 0;
}

/* ===========================
 * Feed Access Events
 * =========================== */

void access_predictor_feed(ap_control_block_t *ctrl, uint64_t addr, uint32_t size)
{
    if (!ctrl || !g_predictor_running) return;

    /* Record in recent window */
    uint32_t idx = ctrl->recent_head;
    ctrl->recent_accesses[idx] = addr;

    ctrl->recent_head = (idx + 1) % AP_HISTORY_WINDOW;
    if (ctrl->recent_count < AP_HISTORY_WINDOW) {
        ctrl->recent_count++;
    }

    /* Try to match existing patterns */
    for (uint32_t i = 0; i < ctrl->active_patterns; i++) {
        ap_pattern_t *pat = &ctrl->patterns[i];

        /* Check if addr matches pattern stride */
        if (pat->stride > 0) {
            int64_t diff = (int64_t)addr - (int64_t)pat->base_addr;
            if (diff >= 0 && (diff % pat->stride) == 0) {
                pat->match_count++;
                pat->last_seen = get_timestamp_us();

                /* Increase confidence on match */
                if (pat->confidence < 100) {
                    pat->confidence++;
                }
            }
        }
    }
}

/* ===========================
 * Pattern Detection
 * =========================== */

int access_predictor_detect_patterns(ap_control_block_t *ctrl, rm_control_block_t *monitor)
{
    if (!ctrl || !monitor) return -1;
    if (monitor->history_count < 4) return 0;  /* Need minimum history */

    /* Analyze recent accesses for patterns */
    rm_access_entry_t entries[64];
    int count = ram_monitor_get_history(monitor, entries, 64);

    if (count < 4) return 0;

    /* Detect sequential pattern */
    int sequential_hits = 0;
    uint64_t last_addr = entries[0].address;
    uint32_t expected_stride = 0;

    for (int i = 1; i < count; i++) {
        int64_t diff = (int64_t)entries[i].address - (int64_t)last_addr;

        if (diff > 0 && diff <= 4096) {  /* Within page */
            if (expected_stride == 0) {
                expected_stride = (uint32_t)diff;
            } else if ((uint32_t)diff == expected_stride) {
                sequential_hits++;
            }
        }
        last_addr = entries[i].address;
    }

    /* Add sequential pattern if detected */
    if (sequential_hits > 5 && ctrl->active_patterns < AP_MAX_PATTERNS) {
        uint32_t idx = ctrl->active_patterns;
        ctrl->patterns[idx].base_addr = entries[0].address;
        ctrl->patterns[idx].stride = expected_stride;
        ctrl->patterns[idx].page_size = 4096;
        ctrl->patterns[idx].pattern_type = 0;  /* Sequential */
        ctrl->patterns[idx].confidence = (sequential_hits * 100) / count;
        ctrl->patterns[idx].match_count = sequential_hits;
        ctrl->patterns[idx].total_occurrences++;
        ctrl->patterns[idx].last_seen = get_timestamp_us();
        ctrl->active_patterns++;
        ctrl->sequential_count++;
    }

    /* Detect strided pattern (larger strides) */
    int strided_hits = 0;
    last_addr = entries[0].address;
    expected_stride = 0;

    for (int i = 1; i < count; i++) {
        int64_t diff = (int64_t)entries[i].address - (int64_t)last_addr;

        if (diff > 4096) {  /* Cross-page stride */
            if (expected_stride == 0) {
                expected_stride = (uint32_t)diff;
            } else if ((uint32_t)diff == expected_stride) {
                strided_hits++;
            }
        }
        last_addr = entries[i].address;
    }

    /* Add strided pattern if detected */
    if (strided_hits > 3 && ctrl->active_patterns < AP_MAX_PATTERNS) {
        uint32_t idx = ctrl->active_patterns;
        ctrl->patterns[idx].base_addr = entries[0].address;
        ctrl->patterns[idx].stride = expected_stride;
        ctrl->patterns[idx].page_size = 4096;
        ctrl->patterns[idx].pattern_type = 1;  /* Strided */
        ctrl->patterns[idx].confidence = (strided_hits * 100) / count;
        ctrl->patterns[idx].match_count = strided_hits;
        ctrl->patterns[idx].total_occurrences++;
        ctrl->patterns[idx].last_seen = get_timestamp_us();
        ctrl->active_patterns++;
        ctrl->strided_count++;
    }

    return ctrl->active_patterns;
}

/* ===========================
 * Prediction Generation
 * =========================== */

int access_predictor_generate(ap_control_block_t *ctrl, uint32_t count)
{
    if (!ctrl || count > AP_MAX_PREDICTIONS) return -1;

    ctrl->prediction_count = 0;
    ctrl->last_predict_time_us = get_timestamp_us();

    /* Generate predictions from active patterns */
    for (uint32_t i = 0; i < ctrl->active_patterns && ctrl->prediction_count < count; i++) {
        ap_pattern_t *pat = &ctrl->patterns[i];

        if (pat->confidence < 50) continue;  /* Skip low-confidence patterns */

        ap_prediction_t *pred = &ctrl->predictions[ctrl->prediction_count];

        /* Predict next address based on pattern */
        pred->predicted_addr = pat->base_addr + (pat->stride * (pat->match_count + 1));
        pred->predicted_size = pat->page_size;
        pred->confidence = pat->confidence;

        /* Priority based on confidence */
        pred->priority = (uint8_t)(pat->confidence * 255 / 100);

        /* Predict timing (based on access frequency) */
        pred->predicted_time_us = get_timestamp_us() + 100;  /* ~100us ahead */

        ctrl->prediction_count++;
        ctrl->total_predictions++;
    }

    return ctrl->prediction_count;
}

int access_predictor_get_predictions(ap_control_block_t *ctrl, ap_prediction_t *out, uint32_t max_out)
{
    if (!ctrl || !out) return -1;

    uint32_t count = ctrl->prediction_count;
    if (count > max_out) count = max_out;

    for (uint32_t i = 0; i < count; i++) {
        memcpy(&out[i], &ctrl->predictions[i], sizeof(ap_prediction_t));
    }

    return count;
}

/* ===========================
 * Validation
 * =========================== */

bool access_predictor_validate(ap_control_block_t *ctrl, uint64_t actual_addr)
{
    if (!ctrl) return false;

    bool found = false;

    for (uint32_t i = 0; i < ctrl->prediction_count; i++) {
        /* Check if actual access matches prediction (within page) */
        uint64_t pred_page = ctrl->predictions[i].predicted_addr & ~0xFFFull;
        uint64_t actual_page = actual_addr & ~0xFFFull;

        if (pred_page == actual_page) {
            ctrl->correct_predictions++;
            found = true;
            break;
        }
    }

    /* Update accuracy */
    if (ctrl->total_predictions > 0) {
        ctrl->prediction_accuracy = (ctrl->correct_predictions * 100) / ctrl->total_predictions;
    }

    return found;
}

/* ===========================
 * Query Functions
 * =========================== */

uint8_t access_predictor_get_dominant_pattern(ap_control_block_t *ctrl)
{
    if (!ctrl || ctrl->active_patterns == 0) return 2;  /* Random (default) */

    uint8_t dominant = 2;
    uint32_t max_confidence = 0;

    for (uint32_t i = 0; i < ctrl->active_patterns; i++) {
        if (ctrl->patterns[i].confidence > max_confidence) {
            max_confidence = ctrl->patterns[i].confidence;
            dominant = ctrl->patterns[i].pattern_type;
        }
    }

    return dominant;
}

/* ===========================
 * Statistics
 * =========================== */

void access_predictor_print_stats(const ap_control_block_t *ctrl)
{
    if (!ctrl) return;

    /* Pseudo-code for serial output:
     *
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "=== Access Predictor Statistics ===\n");
     * printk(BIOS_INFO, "Active Patterns: %u\n", ctrl->active_patterns);
     * printk(BIOS_INFO, "  Sequential: %u, Strided: %u\n",
     *        ctrl->sequential_count, ctrl->strided_count);
     * printk(BIOS_INFO, "\n");
     * printk(BIOS_INFO, "Total Predictions: %u\n", ctrl->total_predictions);
     * printk(BIOS_INFO, "Correct Predictions: %u\n", ctrl->correct_predictions);
     * printk(BIOS_INFO, "Accuracy: %u%%\n", ctrl->prediction_accuracy);
     * printk(BIOS_INFO, "History Window: %u entries\n", ctrl->recent_count);
     *
     * for (uint32_t i = 0; i < ctrl->active_patterns; i++) {
     *     printk(BIOS_INFO, "Pattern %u: type=%u, confidence=%u%%, matches=%u\n",
     *            i, ctrl->patterns[i].pattern_type,
     *            ctrl->patterns[i].confidence,
     *            ctrl->patterns[i].match_count);
     * }
     */
}
