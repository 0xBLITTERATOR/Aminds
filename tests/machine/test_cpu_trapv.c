/*
 * test_cpu_trapv.c
 *
 * Host-Side Automated Validation for R0297 - CPU TRAPV. Same tiny
 * dependency-free [PASS]/[FAIL] style as test_cpu_trap.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * TRAPV is a genuine conditional no-op when V is clear, and reuses
 * am_cpu_raise_exception (vector 7) exactly like TRAP's own
 * already-established pattern when V is set.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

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

static void test_trapv_v_clear_is_genuine_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    am_cpu_t before;

    printf("test_trapv_v_clear_is_genuine_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_TRAPV_MATCH);
    cpu.pc = 0x00000100u;
    cpu.sr = 0u; /* V clear */
    cpu.usp = 0x00000300u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAPV with V clear returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc simply advances by 2");
    CHECK(cpu.usp == before.usp, "*** the stack pointer is completely untouched - no exception frame is ever written when V is clear");
    CHECK(cpu.sr == before.sr, "sr is unchanged");
}

static void test_trapv_v_set_raises_vector_7(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t pushed_sr;
    uint32_t pushed_pc;

    printf("test_trapv_v_set_raises_vector_7\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_TRAPV_MATCH);
    am_memory_write32(&memory, 7u * 4u, 0x00000350u); /* vector 7's own handler address */
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_V; /* V set */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAPV with V set returns AM_OK (the exception itself completes normally)");
    CHECK(cpu.pc == 0x00000350u, "pc is loaded from vector 7's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor mode is entered, the same as every other exception");
    am_memory_read16(&memory, 0x000002FAu, &pushed_sr);
    am_memory_read32(&memory, 0x000002FCu, &pushed_pc);
    CHECK(pushed_pc == 0x00000102u,
          "*** the pushed pc is the address of the NEXT instruction (0x102), matching TRAP's own "
          "already-established convention - NOT TRAPV's own address, unlike ILLEGAL");
    CHECK((pushed_sr & AM_CPU_SR_V) != 0u, "the pushed (pre-exception) sr still shows V set");
}

static void test_trapv_does_not_misdecode_trap_or_rtr(void)
{
    printf("test_trapv_does_not_misdecode_trap_or_rtr\n");
    CHECK((AM_CPU_OPCODE_TRAP_MATCH & AM_CPU_OPCODE_TRAPV_MASK) != AM_CPU_OPCODE_TRAPV_MATCH,
          "TRAP #0-#15's own opcode range (0x4E40-0x4E4F) does not collide with TRAPV (0x4E76)");
    CHECK(AM_CPU_OPCODE_RTR_MATCH != AM_CPU_OPCODE_TRAPV_MATCH,
          "RTR's own opcode (0x4E77) does not collide with TRAPV (0x4E76) - adjacent, not identical");
}

static void test_trapv_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_trapv_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000100u, AM_CPU_OPCODE_TRAPV_MATCH);
    am_memory_write16(&memory2, 0x00000100u, AM_CPU_OPCODE_TRAPV_MATCH);
    am_memory_write32(&memory1, 7u * 4u, 0x00000350u);
    am_memory_write32(&memory2, 7u * 4u, 0x00000350u);
    cpu1.pc = cpu2.pc = 0x00000100u;
    cpu1.sr = cpu2.sr = AM_CPU_SR_V;
    cpu1.ssp = cpu2.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

int main(void)
{
    printf("=== Aminds CPU TRAPV verification (R0297) ===\n");

    test_trapv_v_clear_is_genuine_no_op();
    test_trapv_v_set_raises_vector_7();
    test_trapv_does_not_misdecode_trap_or_rtr();
    test_trapv_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
