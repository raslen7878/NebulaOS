/*
 * Unit Tests for NebulaOS
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "test.h"

// Test framework
typedef struct {
    const char* name;
    bool (*test_func)(void);
} test_case_t;

static int g_tests_passed = 0;
static int g_tests_failed = 0;

// Example test: VMM allocation
bool test_vmm_alloc(void) {
    // Placeholder: test VMM functions
    return true; // Assume pass
}

// Run all tests
void run_tests(void) {
    test_case_t tests[] = {
        {"VMM Alloc", test_vmm_alloc},
        {NULL, NULL}
    };

    for (int i = 0; tests[i].name != NULL; i++) {
        if (tests[i].test_func()) {
            g_tests_passed++;
        } else {
            g_tests_failed++;
        }
    }
}

int get_tests_passed(void) {
    return g_tests_passed;
}

int get_tests_failed(void) {
    return g_tests_failed;
}