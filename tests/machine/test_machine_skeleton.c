/*
 * test_machine_skeleton.c
 *
 * Host-Side Automated Validation for R0002 - Machine Skeleton.
 * A tiny, dependency-free test "framework": each check prints
 * [PASS]/[FAIL] and the process exits non-zero on any failure, so it
 * composes with tests/verify_repository.sh exactly like R0001's checks
 * did.
 */
#include "aminds/am_machine.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

static void test_init_is_deterministic(void)
{
    am_machine_t a = {0};
    am_machine_t b = {0};

    printf("test_init_is_deterministic\n");
    CHECK(am_machine_init(&a) == AM_OK, "first init returns AM_OK");
    CHECK(am_machine_init(&b) == AM_OK, "second, independent init returns AM_OK");
    CHECK(memcmp(&a, &b, sizeof(a)) == 0,
          "two independently initialized machines are byte-for-byte identical");
}

static void test_double_init_is_rejected(void)
{
    am_machine_t m = {0};

    printf("test_double_init_is_rejected\n");
    CHECK(am_machine_init(&m) == AM_OK, "first init returns AM_OK");
    CHECK(am_machine_init(&m) == AM_ERROR_ALREADY_INITIALIZED,
          "second init on the same machine is rejected");
}

static void test_reset_is_idempotent(void)
{
    am_machine_t once = {0};
    am_machine_t twice = {0};

    printf("test_reset_is_idempotent\n");
    am_machine_init(&once);
    am_machine_init(&twice);

    CHECK(am_machine_reset(&once) == AM_OK, "first reset returns AM_OK");
    CHECK(am_machine_reset(&twice) == AM_OK, "first reset (2nd machine) returns AM_OK");
    CHECK(am_machine_reset(&twice) == AM_OK, "second reset (2nd machine) returns AM_OK");
    CHECK(memcmp(&once, &twice, sizeof(once)) == 0,
          "one reset and two resets leave identical state");
}

static void test_step_advances_deterministically(void)
{
    am_machine_t m = {0};
    uint64_t after_first;
    uint64_t after_second;

    printf("test_step_advances_deterministically\n");
    am_machine_init(&m);
    /* Monotonic, not an exact CCK count: how much machine time one step costs
     * is ADR-0013's decision, asserted exactly - and under condition C7's
     * declared fragility - by test_timing_master_clock.c, so that R0002's own
     * lifecycle test survives the Machine Timing milestone unchanged. */
    CHECK(m.timing.cck == 0, "machine time (timing.cck) starts at 0");
    CHECK(am_machine_step(&m) == AM_OK, "first step returns AM_OK");
    CHECK(m.timing.cck > 0, "machine time has advanced after one step");
    after_first = m.timing.cck;
    am_machine_step(&m);
    after_second = m.timing.cck;
    am_machine_step(&m);
    CHECK(after_second > after_first && m.timing.cck > after_second,
          "machine time strictly increases on each further step");
}

static void test_subsystem_isolation(void)
{
    am_machine_t m = {0};

    printf("test_subsystem_isolation\n");
    am_machine_init(&m);
    /* No shared/global state exists: every field a subsystem owns lives
     * inside that subsystem's own struct, inside this machine instance. */
    CHECK(m.cpu.initialized == 1, "cpu subsystem is initialized");
    CHECK(m.memory.initialized == 1, "memory subsystem is initialized");
    CHECK(m.timing.initialized == 1, "timing subsystem is initialized");
    CHECK(m.chipset.initialized == 1, "chipset subsystem is initialized");
}

static void test_uninitialized_use_is_rejected(void)
{
    am_machine_t m;
    memset(&m, 0, sizeof(m));

    printf("test_uninitialized_use_is_rejected\n");
    CHECK(am_machine_reset(&m) == AM_ERROR_NOT_INITIALIZED,
          "reset before init is rejected");
    CHECK(am_machine_step(&m) == AM_ERROR_NOT_INITIALIZED,
          "step before init is rejected");
}

static void test_shutdown_then_reinit(void)
{
    am_machine_t m = {0};

    printf("test_shutdown_then_reinit\n");
    am_machine_init(&m);
    CHECK(am_machine_shutdown(&m) == AM_OK, "shutdown returns AM_OK");
    CHECK(am_machine_step(&m) == AM_ERROR_NOT_INITIALIZED,
          "step after shutdown is rejected");
    CHECK(am_machine_init(&m) == AM_OK, "re-init after shutdown returns AM_OK");
}

int main(void)
{
    printf("=== Aminds R0002 Machine Skeleton verification ===\n\n");

    test_init_is_deterministic();
    test_double_init_is_rejected();
    test_reset_is_idempotent();
    test_step_advances_deterministically();
    test_subsystem_isolation();
    test_uninitialized_use_is_rejected();
    test_shutdown_then_reinit();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
