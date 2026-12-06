/*
 * AES Encryption Header
 */

#ifndef AES_H
#define AES_H

#include <stdint.h>
#include <stddef.h>

// Function prototypes
void aes_encrypt_block(const uint8_t* input, uint8_t* output, const uint8_t* key);
void aes_decrypt_block(const uint8_t* input, uint8_t* output, const uint8_t* key);
int aes_encrypt(const uint8_t* input, uint8_t* output, size_t len, const uint8_t* key);
int aes_decrypt(const uint8_t* input, uint8_t* output, size_t len, const uint8_t* key);

#endif