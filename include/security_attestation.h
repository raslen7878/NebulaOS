#ifndef __SECURITY_ATTESTATION_H__
#define __SECURITY_ATTESTATION_H__

#include <types.h>

#define ATTESTATION_KEY_SIZE 32
#define ATTESTATION_SIGNATURE_SIZE 64
#define ATTESTATION_NONCE_SIZE 16
#define ATTESTATION_MAX_MEASUREMENTS 256

/* Attestation types */
typedef enum {
    ATTESTATION_TYPE_POWER_STATE = 0,
    ATTESTATION_TYPE_SYSTEM_STATE = 1,
    ATTESTATION_TYPE_PROCESS_STATE = 2,
    ATTESTATION_TYPE_MEMORY_STATE = 3,
    ATTESTATION_TYPE_NETWORK_STATE = 4
} attestation_type_t;

/* Power state attestation */
typedef struct {
    uint32_t power_mode;
    uint32_t cpu_frequency;
    uint32_t memory_frequency;
    uint32_t active_cores;
    uint32_t power_consumption;
    uint32_t timestamp;
} power_state_attestation_t;

/* System state attestation */
typedef struct {
    uint32_t process_count;
    uint32_t memory_usage;
    uint32_t disk_usage;
    uint32_t network_connections;
    uint32_t uptime_seconds;
} system_state_attestation_t;

/* Attestation measurement */
typedef struct {
    uint32_t measurement_id;
    attestation_type_t type;
    uint8_t measurement[32];    /* SHA256 hash */
    uint32_t timestamp;
    uint8_t verified;
} attestation_measurement_t;

/* Attestation report */
typedef struct {
    uint32_t report_id;
    uint32_t timestamp;
    uint8_t nonce[ATTESTATION_NONCE_SIZE];
    uint32_t measurement_count;
    attestation_measurement_t measurements[ATTESTATION_MAX_MEASUREMENTS];
    uint8_t signature[ATTESTATION_SIGNATURE_SIZE];
    uint8_t verified;
} attestation_report_t;

/* Security enclave */
typedef struct {
    uint8_t initialized;
    uint8_t attestation_key[ATTESTATION_KEY_SIZE];
    uint32_t measurement_count;
    attestation_measurement_t measurements[ATTESTATION_MAX_MEASUREMENTS];
    uint32_t report_count;
    attestation_report_t reports[16];
} security_enclave_t;

/* Function declarations */
int security_init(void);
int security_enclave_init(void);

/* Attestation operations */
int security_attest_power_state(power_state_attestation_t *attestation);
int security_attest_system_state(system_state_attestation_t *attestation);
int security_verify_attestation(attestation_report_t *report);

/* Measurement operations */
int security_add_measurement(attestation_type_t type, uint8_t *data, uint32_t size);
int security_verify_measurement(uint32_t measurement_id);
uint32_t security_get_measurement_count(void);

/* Report generation */
int security_generate_report(attestation_report_t *report);
int security_sign_report(attestation_report_t *report);
int security_verify_report_signature(attestation_report_t *report);

/* Key management */
int security_generate_attestation_key(void);
int security_store_attestation_key(void);
int security_load_attestation_key(void);

/* TPM/TPM-like operations */
int security_tpm_extend_pcr(uint32_t pcr_index, uint8_t *data, uint32_t size);
int security_tpm_read_pcr(uint32_t pcr_index, uint8_t *pcr_value);
int security_tpm_quote(uint32_t pcr_index, attestation_report_t *quote);

/* Secure boot verification */
int security_verify_secure_boot(void);
int security_verify_kernel_integrity(void);
int security_verify_power_firmware(void);

/* Runtime integrity */
int security_runtime_integrity_check(void);
int security_detect_power_anomalies(void);
int security_detect_temperature_anomalies(void);

/* Event logging */
typedef struct {
    uint32_t event_id;
    uint32_t timestamp;
    attestation_type_t event_type;
    uint8_t event_data[64];
    uint8_t is_signed;
} security_event_t;

int security_log_event(attestation_type_t type, uint8_t *data, uint32_t size);
int security_get_event_log(uint32_t *count, security_event_t **events);

/* Status and diagnostics */
typedef struct {
    uint8_t enclave_initialized;
    uint8_t secure_boot_verified;
    uint8_t runtime_integrity_ok;
    uint32_t attestation_count;
    uint32_t anomaly_count;
    uint32_t last_attestation_time;
} security_status_t;

security_status_t security_get_status(void);
void security_dump_attestations(void);
void security_dump_measurements(void);
void security_dump_status(void);

#endif /* __SECURITY_ATTESTATION_H__ */
