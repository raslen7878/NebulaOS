/* Minimal null loader stubs */
#include "null_loader.h"
#include "vgacon.h"
#include <string.h>

int null_loader_init(void)
{
    vgacon_print("null_loader: init\n");
    return 0;
}

int null_load_file(const char* filename)
{
    (void)filename;
    return -1; /* not implemented */
}

int null_decrypt_code(uint8_t* encrypted_code, size_t size, uint8_t* decrypted_code)
{
    if (!encrypted_code || !decrypted_code) return -1;
    memcpy(decrypted_code, encrypted_code, size);
    return 0;
}

void* null_execute_code(uint8_t* code, size_t size)
{
    (void)code; (void)size;
    return NULL;
}
