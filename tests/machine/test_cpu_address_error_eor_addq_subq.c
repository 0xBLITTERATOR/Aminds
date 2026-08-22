/*
 * test_cpu_address_error_eor_addq_subq.c
 *
 * Host-Side Automated Validation for R0318 - CPU Address Error for
 * DATA accesses, eighth slice: EOR's (Dn,(An) reversed-role form)
 * and ADDQ's/SUBQ's (3-bit immediate count, no register-count field)
 * own entire memory-form family. Same tiny dependency-free [PASS]/
 * [FAIL] style as every other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism generalizes to
 * EOR's own reversed source/destination role (Dn is always the
 * source, ea is always the destination - the opposite of AND's/OR's
 * own forward role) and to ADDQ's/SUBQ's own opcode-embedded count
 * (no extension word, no register read for the "source" operand at
 * all) - both read-modify-write, identical Memory-access shape to
 * every prior read-modify-write slice despite the differing operand
 * derivation.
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

#define OPCODE_EOR_W_DN_AI(src, an) ((uint16_t)(AM_CPU_OPCODE_EOR_W_DN_AI_MATCH | ((src) << 9) | (an)))
#define OPCODE_EOR_W_DN_DI(src, an) ((uint16_t)(AM_CPU_OPCODE_EOR_W_DN_DI_MATCH | ((src) << 9) | (an)))
#define OPCODE_ADDQ_W_AI(count, an) ((uint16_t)(AM_CPU_OPCODE_ADDQ_W_AI_MATCH | (((count) & 0x07u) << 9) | (an)))
#define OPCODE_ADDQ_L_AI(count, an) ((uint16_t)(AM_CPU_OPCODE_ADDQ_L_AI_MATCH | (((count) & 0x07u) << 9) | (an)))
#define OPCODE_SUBQ_W_AI(count, an) ((uint16_t)(AM_CPU_OPCODE_SUBQ_W_AI_MATCH | (((count) & 0x07u) << 9) | (an)))

/* ---------------------------------------------------------------- */
/* EOR: reversed role (Dn is always source), odd destination traps   */
/* before any write                                                   */
/* ---------------------------------------------------------------- */

static void test_eor_w_dn_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;
    uint8_t untouched;

    printf("test_eor_w_dn_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_EOR_W_DN_AI(1u, 0u));
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd destination address");
    am_memory_read8(&memory, 0x00000101u, &untouched);
    CHECK(untouched == 0u, "*** NOT ONE BYTE was written at the odd destination - the read-modify-write never started");
}

/* ---------------------------------------------------------------- */
/* ADDQ/SUBQ: opcode-embedded count, no register read for the        */
/* source, odd destination traps                                     */
/* ---------------------------------------------------------------- */

static void test_addq_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_ADDQ_W_AI(3u, 0u));
    cpu.a[0] = 0x00000105u;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #3,(A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_addq_l_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_ADDQ_L_AI(1u, 0u));
    cpu.a[0] = 0x00000107u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_subq_w_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_subq_w_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_SUBQ_W_AI(2u, 0u));
    cpu.a[0] = 0x00000109u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBQ.W #2,(A0) at an odd address traps");
    am_memory_read8(&memory, 0x00000109u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd destination");
}

/* ---------------------------------------------------------------- */
/* EOR.W Dn,(d16,An): displacement form, computed-address wrapping   */
/* ---------------------------------------------------------------- */

static void test_eor_w_dn_di_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_eor_w_dn_di_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_EOR_W_DN_DI(1u, 0u));
    am_memory_write16(&memory, 0x00000052u, 0x0003u);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x000000FFu;
    cpu.pc = 0x00000050u;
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
    am_memory_write16(&memory, 0x00000060u, OPCODE_ADDQ_W_AI(5u, 0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0003u);
    cpu.pc = 0x00000060u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #5,(A0) at an even address executes normally");
    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0008u, "the sum is computed and written normally (3 + 5 = 8)");
    CHECK(cpu.pc == 0x00000062u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0318, EOR/ADDQ/SUBQ slice) ===\n");

    test_eor_w_dn_ai_odd_destination_traps_before_any_write();
    test_addq_w_ai_odd_destination_traps();
    test_addq_l_ai_odd_destination_traps();
    test_subq_w_ai_odd_destination_traps_before_any_write();
    test_eor_w_dn_di_odd_computed_address_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
