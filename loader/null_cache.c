/* null cache stub */
#include "null_cache.h"
#include <string.h>

static cache_entry_t g_null_cache[NULL_CACHE_ENTRIES];

int null_cache_init(void)
{
    memset(g_null_cache, 0, sizeof(g_null_cache));
    return 0;
}

cache_entry_t* null_cache_lookup(const char* url)
{
    (void)url;
    return NULL;
}

int null_cache_store(const char* url, uint8_t* data, size_t size)
{
    (void)url; (void)data; (void)size;
    return 0;
}

void null_cache_clear(void) { }
void null_cache_cleanup(void) { }
