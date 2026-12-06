/*
 * behavior_detect.h - Behavioral Threat Detection (AI)
 * 
 * Revolutionary: AI-powered behavioral analysis of input patterns
 * Detects attacks by analyzing behavior, not just signatures
 * 
 * Features:
 * - Keystroke pattern analysis
 * - Timing anomaly detection
 * - Brute-force detection
 * - Command injection detection
 * - Privilege escalation detection
 * - Rapid input analysis
 * - Mouse movement analysis (if GUI)
 */

#ifndef HWTBL_BEHAVIOR_DETECT_H
#define HWTBL_BEHAVIOR_DETECT_H

#include <stdint.h>
#include <stdbool.h>

/* ===========================
 * Configuration
 * =========================== */
#define BEHAVIOR_MAGIC          0x42454856  /* "BEHV" */
#define BEHAVIOR_MAX_HISTORY    1024
#define BEHAVIOR_WINDOW_MS      5000       /* 5 second analysis window */
#define BEHAVIOR_MAX_PATTERNS   64

/* ===========================
 * Threat Levels
 * =========================== */
typedef enum {
    BEHAVIOR_SAFE = 0,           /* Normal behavior */
    BEHAVIOR_SUSPECT = 1,        /* Slightly unusual */
    BEHAVIOR_THREAT = 2,         /* Definitely malicious */
    BEHAVIOR_CRITICAL = 3        /* Active attack detected */
} behavior_threat_level_t;

/* ===========================
 * Input Event
 * =========================== */
typedef struct {
    uint32_t timestamp_ms;
    uint8_t  key_code;
    uint8_t  key_type;           /* 0=keypress, 1=command, 2=special */
    uint8_t  modifiers;          /* Ctrl/Alt/Shift */
    uint8_t  reserved;
} __attribute__((packed)) behavior_input_event_t;

/* ===========================
 * Behavioral Pattern
 * =========================== */
typedef struct {
    uint32_t pattern_id;
    uint8_t  pattern_type;       /* 0=normal, 1=brute_force, 2=injection, 3=scan */
    char     description[64];
    uint32_t occurrence_count;
    uint32_t last_seen_ms;
    uint32_t threat_score;       /* 0-100 */
    bool     is_threat;
    uint8_t  reserved[3];
} __attribute__((packed)) behavior_pattern_t;

/* ===========================
 * User Profile
 * =========================== */
typedef struct {
    /* Timing characteristics */
    uint32_t avg_keystroke_interval_ms;
    uint32_t avg_command_interval_ms;
    uint32_t min_keystroke_interval_ms;
    uint32_t max_keystroke_interval_ms;
    uint32_t std_dev_keystroke_ms;
    
    /* Behavior characteristics */
    uint32_t total_inputs;
    uint32_t errors;
    uint32_t backspaces;
    uint32_t special_keys;
    uint32_t failed_attempts;
    
    /* Anomaly scores */
    uint32_t timing_anomaly_score;   /* 0-100 */
    uint32_t pattern_anomaly_score;  /* 0-100 */
    uint32_t overall_anomaly_score;  /* 0-100 */
    
    /* Profile validity */
    bool     profile_valid;
    bool     is_likely_human;
    uint8_t  reserved[2];
} __attribute__((packed)) behavior_user_profile_t;

/* ===========================
 * Behavioral Detection Control Block
 * =========================== */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    
    /* Input history */
    behavior_input_event_t input_history[BEHAVIOR_MAX_HISTORY];
    uint32_t history_count;
    uint32_t history_index;
    
    /* User profile */
    behavior_user_profile_t user_profile;
    
    /* Detected patterns */
    behavior_pattern_t patterns[BEHAVIOR_MAX_PATTERNS];
    uint32_t pattern_count;
    
    /* Threat assessment */
    uint8_t  current_threat_level;  /* behavior_threat_level_t */
    uint32_t threat_score;
    uint32_t threats_detected;
    uint32_t false_positives;
    
    /* Attack statistics */
    uint32_t brute_force_detected;
    uint32_t injection_detected;
    uint32_t scan_detected;
    uint32_t privilege_escalation_detected;
    uint32_t rapid_input_detected;
    
    /* Response actions */
    uint32_t troll_screens_activated;
    uint32_t layers_quarantined;
    uint32_t addresses_changed;
    
    /* Status */
    bool     active;
    bool     ai_learning_enabled;
    uint32_t uptime_ms;
    uint32_t last_analysis_ms;
    
    uint32_t reserved[16];
} __attribute__((packed)) behavior_detect_t;

/* ===========================
 * API Functions
 * =========================== */

/* Initialize behavioral detection */
int behavior_detect_init(behavior_detect_t *bd);

/* Record input event */
int behavior_detect_record_input(behavior_detect_t *bd, 
                                  uint8_t key_code, uint8_t modifiers);

/* Analyze behavior patterns */
int behavior_detect_analyze(behavior_detect_t *bd);

/* Detect brute-force attack */
bool behavior_detect_detect_brute_force(behavior_detect_t *bd);

/* Detect command injection */
bool behavior_detect_detect_injection(behavior_detect_t *bd);

/* Detect port/command scanning */
bool behavior_detect_detect_scan(behavior_detect_t *bd);

/* Detect rapid input (bot-like) */
bool behavior_detect_detect_rapid_input(behavior_detect_t *bd);

/* Get current threat level */
behavior_threat_level_t behavior_detect_get_threat_level(const behavior_detect_t *bd);

/* Get anomaly score */
uint32_t behavior_detect_get_anomaly_score(const behavior_detect_t *bd);

/* Trigger response to detected threat */
int behavior_detect_trigger_response(behavior_detect_t *bd);

/* Get statistics */
int behavior_detect_get_stats(const behavior_detect_t *bd,
                               uint32_t *threats, uint32_t *false_positives,
                               uint32_t *brute_force, uint32_t *injection);

/* Print detection status */
void behavior_detect_print_status(const behavior_detect_t *bd);

#endif /* HWTBL_BEHAVIOR_DETECT_H */
