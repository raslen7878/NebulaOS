/*
 * test_anti_brick.c - Anti-Brick System Test Tool
 * 
 * Simulates boot failures and recovery scenarios
 * Tests the protection system for Dell 9010
 */

#include "anti_brick.h"
#include <stdio.h>
#include <stdlib.h>
#include "../../include/string.h"

/* ===========================
 * Test Scenarios
 * =========================== */

static void test_normal_boot(void)
{
    printf("\n=== Test 1: Normal Boot ===\n");
    
    anti_brick_init();
    anti_brick_boot_success();
    
    printf("State: %s\n", anti_brick_state_string(anti_brick_get_state()));
    printf("Failures: %d\n", anti_brick_get_failure_count());
    printf("Expected: Normal, 0 failures\n");
}

static void test_single_failure(void)
{
    printf("\n=== Test 2: Single Failure ===\n");
    
    anti_brick_init();
    anti_brick_boot_failure();
    
    printf("State: %s\n", anti_brick_state_string(anti_brick_get_state()));
    printf("Failures: %d\n", anti_brick_get_failure_count());
    printf("Expected: First Failure, 1 failure\n");
}

static void test_triple_failure_recovery(void)
{
    printf("\n=== Test 3: Triple Failure -> Recovery ===\n");
    
    anti_brick_init();
    
    /* Simulate 3 consecutive failures */
    printf("Simulating 3 consecutive boot failures...\n");
    for (int i = 0; i < 3; i++) {
        anti_brick_boot_failure();
        printf("  Failure %d: State=%s, Count=%d\n", 
               i + 1,
               anti_brick_state_string(anti_brick_get_state()),
               anti_brick_get_failure_count());
    }
    
    /* Check if recovery is needed */
    if (anti_brick_should_recover()) {
        printf("\n>>> Recovery triggered! <<<\n");
        printf("Loading safe mode...\n");
        
        safe_mode_defaults_t defaults;
        anti_brick_load_safe_mode(&defaults);
        
        printf("Safe Mode Settings:\n");
        printf("  CPU Freq: %u MHz (no turbo)\n", defaults.cpu_freq_mhz);
        printf("  RAM Freq: %u MHz (JEDEC)\n", defaults.ram_freq_mhz);
        printf("  CPU Voltage: %u mV\n", defaults.cpu_voltage_mv);
        printf("  RAM Voltage: %u mV\n", defaults.ram_voltage_mv);
        printf("  TDP Limit: %u W\n", defaults.tdp_limit_w);
        printf("  Fan Speed: %u%%\n", defaults.fan_speed_percent);
        printf("  C-State: C%d max\n", defaults.c_state_max);
        printf("  Turbo: %s\n", defaults.disable_turbo ? "DISABLED" : "enabled");
        printf("  HT: %s\n", defaults.disable_ht ? "DISABLED" : "enabled");
        printf("  ASPM: %s\n", defaults.disable_pcie_aspm ? "DISABLED" : "enabled");
        
        /* Apply safe mode */
        anti_brick_apply_safe_mode();
        printf("\nSafe mode applied successfully!\n");
    }
}

static void test_recovery_success(void)
{
    printf("\n=== Test 4: Recovery Success ===\n");
    
    anti_brick_init();
    anti_brick_boot_success();
    
    printf("State: %s\n", anti_brick_state_string(anti_brick_get_state()));
    printf("Failures: %d\n", anti_brick_get_failure_count());
    printf("Expected: Recovered, 0 failures\n");
}

static void test_watchdog(void)
{
    printf("\n=== Test 5: Boot Watchdog ===\n");
    
    anti_brick_watchdog_start(5000);  /* 5 second timeout */
    printf("Watchdog armed (5s timeout)\n");
    
    /* Pet the watchdog */
    anti_brick_watchdog_pet();
    printf("Watchdog petted\n");
    
    printf("Watchdog expired: %s\n", 
           anti_brick_watchdog_expired() ? "YES" : "NO");
}

static void test_emergency_reset(void)
{
    printf("\n=== Test 6: Emergency Reset ===\n");
    
    printf("Performing emergency reset...\n");
    anti_brick_emergency_reset();
    
    printf("NVRAM cleared. Next boot will be treated as first boot.\n");
}

static void print_summary(void)
{
    printf("\n=====================================\n");
    printf("  Anti-Brick System Summary\n");
    printf("=====================================\n");
    
    anti_brick_print_status();
    
    printf("\nFeatures:\n");
    printf("  ✓ Consecutive failure tracking (max %d)\n", AB_MAX_FAILURES);
    printf("  ✓ Auto-recovery after failures\n");
    printf("  ✓ Safe mode with conservative settings\n");
    printf("  ✓ Boot watchdog (timeout: %d ms)\n", AB_BOOT_TIMEOUT_MS);
    printf("  ✓ NVRAM persistence\n");
    printf("  ✓ Emergency reset capability\n");
    printf("  ✓ Dell 9010 optimized defaults\n");
    
    printf("\nDell 9010 Safe Defaults:\n");
    safe_mode_defaults_t defaults;
    anti_brick_get_dell9010_safe_defaults(&defaults);
    printf("  CPU: %u MHz @ %u mV\n", defaults.cpu_freq_mhz, defaults.cpu_voltage_mv);
    printf("  RAM: %u MHz @ %u mV\n", defaults.ram_freq_mhz, defaults.ram_voltage_mv);
    printf("  TDP: %u W\n", defaults.tdp_limit_w);
    printf("  Fan: %u%%\n", defaults.fan_speed_percent);
}

/* ===========================
 * Main
 * =========================== */

int main(int argc, char *argv[])
{
    printf("=====================================\n");
    printf("  hwtbl Anti-Brick Test Tool v1.0\n");
    printf("  Dell 9010 Protection System\n");
    printf("=====================================\n");
    
    if (argc > 1) {
        /* Run specific test */
        int test_num = atoi(argv[1]);
        
        switch (test_num) {
            case 1: test_normal_boot(); break;
            case 2: test_single_failure(); break;
            case 3: test_triple_failure_recovery(); break;
            case 4: test_recovery_success(); break;
            case 5: test_watchdog(); break;
            case 6: test_emergency_reset(); break;
            default:
                printf("Unknown test: %d\n", test_num);
                printf("Usage: %s [1-6]\n", argv[0]);
                return 1;
        }
    } else {
        /* Run all tests */
        test_normal_boot();
        test_single_failure();
        test_triple_failure_recovery();
        test_recovery_success();
        test_watchdog();
        test_emergency_reset();
        print_summary();
    }
    
    printf("\n=== All tests completed ===\n");
    
    return 0;
}
