/*
 * test_cpu_dispatch_restore.c
 *
 * Host-Side Automated Validation for R0366 - closing the restore hole
 * ADR-0018 Decision 5 registered under Manifest Sec 24.3.
 *
 * THE HOLE. R0365's dispatch index is built by am_cpu_init, and
 * am_cpu_execute_instruction is reachable only on a CPU whose
 * `initialized` flag is set - which am_cpu_init is the only writer of.
 * That made "the index is built before the first dispatch" a
 * consequence of an already-enforced check. But `initialized` is an
 * ordinary struct field: it survives a byte copy. A future savestate
 * or snapshot restore would carry `initialized == 1` into a process
 * where am_cpu_init never ran, the index would still be all zeros, and
 * EVERY opcode would report AM_ERROR_OPCODE_NOT_IMPLEMENTED with the
 * CPU untouched - legal, silent, and catastrophically wrong.
 *
 * WHY THIS IS ITS OWN EXECUTABLE. The hole is only observable in a
 * process where the index has never been built. A static guard cannot
 * be un-set from a test, so no assertion inside an existing suite
 * could reach it: any suite that has called am_cpu_init even once has
 * already closed the window. This binary therefore contains exactly
 * one test and calls am_cpu_init NOWHERE - which is also why it must
 * never gain a second test that does.
 *
 * Run against R0365 this test FAILS, which is how the hole was
 * demonstrated rather than argued.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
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

/*
 * A CPU shaped exactly as a restore would deliver it: every byte zero
 * except the fields a snapshot would carry, `initialized` among them.
 * Static, so it is the .bss image a restore would overwrite - and so
 * that constructing it cannot accidentally call anything.
 */
static am_cpu_t g_restored_cpu;
static am_memory_t g_memory;

static void test_a_restored_cpu_dispatches_without_am_cpu_init(void)
{
    uint16_t opcode = 0;

    printf("test_a_restored_cpu_dispatches_without_am_cpu_init\n");

    /* The restore. No am_cpu_init anywhere in this process. */
    g_restored_cpu.initialized = 1;
    g_restored_cpu.pc = 0x00000100u;
    g_restored_cpu.sr = 0x2700u;

    CHECK(am_memory_init(&g_memory) == AM_OK, "memory initializes");
    CHECK(am_memory_write16(&g_memory, 0x00000100u, AM_CPU_OPCODE_NOP) == AM_OK,
          "a NOP is seeded at the restored pc");
    CHECK(am_memory_read16(&g_memory, 0x00000100u, &opcode) == AM_OK
              && opcode == AM_CPU_OPCODE_NOP,
          "...and reads back as NOP");

    CHECK(am_cpu_execute_instruction(&g_restored_cpu, &g_memory) == AM_OK,
          "*** a CPU restored WITHOUT am_cpu_init executes - the dispatch "
          "index is built on demand, so a snapshot restore cannot silently "
          "turn every opcode into NOT_IMPLEMENTED (ADR-0018 Decision 5, "
          "Sec 24.3)");
    CHECK(g_restored_cpu.pc == 0x00000102u,
          "the NOP really executed - pc advanced by exactly 2");
    CHECK(g_restored_cpu.last_instruction_timing.kind
              == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && g_restored_cpu.last_instruction_timing.n == 4u,
          "and it published its own EXACT cell, so the whole dispatch path "
          "ran and not merely the lookup");
}

int main(void)
{
    printf("=== Aminds R0366 dispatch-index restore-hole verification ===\n\n");

    test_a_restored_cpu_dispatches_without_am_cpu_init();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
