/*
 * NebulaOS Quantum Encryption Header
 * 
 * Unbreakable quantum encryption system
 */

#ifndef NEBULA_QUANTUM_ENCRYPTION_H
#define NEBULA_QUANTUM_ENCRYPTION_H

#include <types.h>

/* Quantum Encryption States */
typedef enum {
    QUANTUM_CRYPTO_OFF = 0,      /* Off - no encryption */
    QUANTUM_CRYPTO_BASIC = 1,    /* Basic quantum encryption */
    QUANTUM_CRYPTO_ADVANCED = 2, /* Advanced quantum encryption */
    QUANTUM_CRYPTO_ENTANGLED = 3, /* Entangled quantum encryption */
    QUANTUM_CRYPTO_OMNISCIENT = 4 /* Omniscient quantum encryption */
} quantum_crypto_state_t;

/* Quantum Key Types */
typedef enum {
    QUANTUM_KEY_BB84 = 0,      /* BB84 protocol */
    QUANTUM_KEY_E91 = 1,       /* E91 protocol */
    QUANTUM_KEY_B92 = 2,       /* B92 protocol */
    QUANTUM_KEY_SARG04 = 3,    /* SARG04 protocol */
    QUANTUM_KEY_OMNISCIENT = 4  /* Omniscient protocol */
} quantum_key_type_t;

/* Main Functions */
int quantum_encryption_init(void);
int quantum_get_encryption_status(void);
int quantum_test_all_encryption_modes(void);

/* Encryption Functions */
int quantum_set_encryption_state(quantum_crypto_state_t state);
int quantum_encrypt_data(uint8_t *data, uint32_t data_size, quantum_key_type_t *key);
int quantum_decrypt_data(uint8_t *data, uint32_t data_size, quantum_key_type_t *key);
int quantum_distribute_key(quantum_key_type_t *key, uint32_t target_id);
int quantum_security_check(void);

/* Performance Metrics */
float quantum_get_security_level_percent(void);

#endif /* NEBULA_QUANTUM_ENCRYPTION_H */
