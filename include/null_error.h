/*
 * Null File Error Handler
 */

#ifndef NULL_ERROR_H
#define NULL_ERROR_H

#include <stdint.h>

// Error codes
#define NULL_ERR_NONE           0
#define NULL_ERR_FILE_NOT_FOUND -1
#define NULL_ERR_INVALID_FORMAT -2
#define NULL_ERR_CHECKSUM_FAIL  -3
#define NULL_ERR_NETWORK_ERROR  -4
#define NULL_ERR_DECRYPT_ERROR  -5
#define NULL_ERR_MEMORY_ERROR   -6
#define NULL_ERR_TIMEOUT        -7
#define NULL_ERR_PERMISSION     -8

// Error info structure
typedef struct {
    int error_code;
    char error_msg[256];
    uint32_t error_time;
    int retry_count;
} null_error_info_t;

// Function prototypes
const char* null_error_string(int error_code);
int null_error_recover(int error_code);
void null_error_log(int error_code, const char* context);
null_error_info_t* null_error_get_last(void);

#endif
