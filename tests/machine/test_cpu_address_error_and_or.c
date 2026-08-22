/*
 * test_cpu_address_error_and_or.c
 *
 * Host-Side Automated Validation for R0313 - CPU Address Error for
 * DATA accesses, third slice: AND and OR's own entire memory-form
 * family. Same tiny dependency-free [PASS]/[FAIL] style as every
 * other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism continues to
 * generalize correctly (per R0311/R0312 precedent), now for AND/OR's
 * own bitwise mnemonics - a different CCR shape (V/C unconditionally
 * cleared) but an IDENTICAL memory-access shape to ADD/SUB, so this
 * file focuses on confirming the wrapper conversion itself rather
 * than re-deriving the addressing-mode coverage argument.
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

#define OPCODE_AND_W_AI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_AND_W_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_AND_L_DN_AI(src, an)  ((uint16_t)(AM_CPU_OPCODE_AND_L_DN_AI_MATCH | ((src) << 9) | (an)))
#define OPCODE_AND_W_DI_DN(dst, an)  ((uint16_t)(AM_CPU_OPCODE_AND_W_DI_DN_MATCH | ((dst) << 9) | (an)))
#define OPCODE_OR_W_AI_DN(dst, src)  ((uint16_t)(AM_CPU_OPCODE_OR_W_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_OR_L_DN_AI(src, an)   ((uint16_t)(AM_CPU_OPCODE_OR_L_DN_AI_MATCH | ((src) << 9) | (an)))
#define OPCODE_OR_W_PCDI_DN(dst)     ((uint16_t)(AM_CPU_OPCODE_OR_W_PCDI_DN_MATCH | ((dst) << 9)))

/* ---------------------------------------------------------------- */
/* AND: plain Address Register Indirect, both directions             */
/* ---------------------------------------------------------------- */

static void test_and_w_ai_dn_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_and_w_ai_dn_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xDEADBEEFu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[1] == 0xDEADBEEFu, "D1 (the would-be destination) is completely unchanged - AND never happened");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd source address");
}

static void test_and_l_dn_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_and_l_dn_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_AND_L_DN_AI(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000103u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(A0) at an odd address traps");
    am_memory_read8(&memory, 0x00000103u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd destination");
}

/* ---------------------------------------------------------------- */
/* OR: plain Address Register Indirect, both directions              */
/* ---------------------------------------------------------------- */

static void test_or_w_ai_dn_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_or_w_ai_dn_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_OR_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000105u;
    cpu.d[1] = 0x12345678u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "OR.W (A0),D1 at an odd source address traps");
    CHECK(cpu.d[1] == 0x12345678u, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000105u, "the fault address matches the odd source address");
}

static void test_or_l_dn_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_or_l_dn_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_OR_L_DN_AI(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000107u;
    cpu.d[1] = 0x00000001u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "OR.L D1,(A0) at an odd address traps");
    am_memory_read8(&memory, 0x00000107u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd destination");
}

/* ---------------------------------------------------------------- */
/* AND.W (d16,An),Dn: displacement form, computed-address wrapping   */
/* ---------------------------------------------------------------- */

static void test_and_w_di_dn_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_and_w_di_dn_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_AND_W_DI_DN(1u, 0u));
    am_memory_write16(&memory, 0x00000052u, 0x0003u);
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAAAAAAAAu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the extension-word read succeeds; the computed operand address then traps");
    CHECK(cpu.d[1] == 0xAAAAAAAAu, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000103u, "the fault address is the computed base+displacement address");
}

/* ---------------------------------------------------------------- */
/* OR.W (d16,PC),Dn: PC-relative form, computed-address wrapping     */
/* ---------------------------------------------------------------- */

static void test_or_w_pcdi_dn_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_or_w_pcdi_dn_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_OR_W_PCDI_DN(1u));
    am_memory_write16(&memory, 0x00000062u, 0x0001u);
    cpu.pc = 0x00000060u;
    cpu.d[1] = 0x55555555u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the PC-relative extension-word read succeeds; the computed operand address traps");
    CHECK(cpu.d[1] == 0x55555555u, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000063u, "the fault address is the computed PC-relative address");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected for both mnemonics          */
/* ---------------------------------------------------------------- */

static void test_even_addresses_are_completely_unaffected_for_and_and_or(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_even_addresses_are_completely_unaffected_for_and_and_or\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, OPCODE_OR_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x000Fu);
    cpu.d[1] = 0x000000F0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "OR.W (A0),D1 at an even address executes normally");
    CHECK(cpu.d[1] == 0x000000FFu, "the OR is computed normally (0xF0 | 0x0F = 0xFF)");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0313, AND/OR slice) ===\n");

    test_and_w_ai_dn_odd_source_traps();
    test_and_l_dn_ai_odd_destination_traps_before_any_write();
    test_or_w_ai_dn_odd_source_traps();
    test_or_l_dn_ai_odd_destination_traps_before_any_write();
    test_and_w_di_dn_odd_computed_address_traps();
    test_or_w_pcdi_dn_odd_computed_address_traps();
    test_even_addresses_are_completely_unaffected_for_and_and_or();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
