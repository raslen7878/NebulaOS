/* Minimal AES stub used by higher-level components */
#include "aes.h"
#include <string.h>

void aes_encrypt(const uint8_t *key, const uint8_t *in, uint8_t *out, size_t len)
{
    (void)key; memcpy(out, in, len);
}

void aes_decrypt(const uint8_t *key, const uint8_t *in, uint8_t *out, size_t len)
{
    (void)key; memcpy(out, in, len);
}
