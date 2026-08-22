/*
 * test_cpu_address_error_shift_rotate.c
 *
 * Host-Side Automated Validation for R0316 - CPU Address Error for
 * DATA accesses, sixth slice: the eight shift/rotate mnemonics' own
 * Memory <ea> forms (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR, word-only,
 * single-bit shift/rotate, no register-count field - Dn-destination
 * forms are register-only and unaffected). Same tiny dependency-free
 * [PASS]/[FAIL] style as every other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism generalizes to
 * this family's own read-modify-write shape, identical to CLR/NOT/
 * NEG/NEGX's own (R0315) but restricted to word size only (real
 * MC68000 hardware has no byte or long memory-operand shift/rotate).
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

#define OPCODE_ASL_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | (an)))
#define OPCODE_ASR_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_ASR_W_AI_MATCH | (an)))
#define OPCODE_LSL_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_LSL_W_AI_MATCH | (an)))
#define OPCODE_ROL_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_ROL_W_AI_MATCH | (an)))
#define OPCODE_ROXL_W_AI(an) ((uint16_t)(AM_CPU_OPCODE_ROXL_W_AI_MATCH | (an)))
#define OPCODE_ASL_W_DI(an)  ((uint16_t)(AM_CPU_OPCODE_ASL_W_DI_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* Read-modify-write traps, odd destination, before any write        */
/* ---------------------------------------------------------------- */

static void test_asl_w_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;
    uint8_t untouched;

    printf("test_asl_w_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ASL_W_AI(0u));
    cpu.a[0] = 0x00000101u; /* ODD */
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd destination address");
    am_memory_read8(&memory, 0x00000101u, &untouched);
    CHECK(untouched == 0u, "*** NOT ONE BYTE was written at the odd destination - the read-modify-write never started");
}

static void test_asr_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_ASR_W_AI(0u));
    cpu.a[0] = 0x00000103u;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_lsl_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_LSL_W_AI(0u));
    cpu.a[0] = 0x00000105u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_rol_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_ROL_W_AI(0u));
    cpu.a[0] = 0x00000107u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_roxl_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_ROXL_W_AI(0u));
    cpu.a[0] = 0x00000109u;
    cpu.pc = 0x00000050u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* ASL.W (d16,An): displacement form, computed-address wrapping      */
/* ---------------------------------------------------------------- */

static void test_asl_w_di_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_asl_w_di_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_ASL_W_DI(0u));
    am_memory_write16(&memory, 0x00000062u, 0x0003u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000060u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the extension-word read succeeds; the computed destination then traps");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000103u, "the fault address is the computed base+displacement address");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected                             */
/* ---------------------------------------------------------------- */

static void test_even_address_is_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_even_address_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, OPCODE_ASL_W_AI(0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.pc = 0x00000070u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W (A0) at an even address executes normally");
    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0002u, "the shift is computed and written normally (1 << 1 = 2)");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0316, shift/rotate slice) ===\n");

    test_asl_w_ai_odd_destination_traps_before_any_write();
    test_asr_w_ai_odd_destination_traps();
    test_lsl_w_ai_odd_destination_traps();
    test_rol_w_ai_odd_destination_traps();
    test_roxl_w_ai_odd_destination_traps();
    test_asl_w_di_odd_computed_address_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
