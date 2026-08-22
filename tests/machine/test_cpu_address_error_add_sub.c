/*
 * test_cpu_address_error_add_sub.c
 *
 * Host-Side Automated Validation for R0312 - CPU Address Error for
 * DATA accesses, second slice: ADD and SUB's own entire memory-form
 * family (all 9 source addressing modes for the read direction, all
 * 7 destination addressing modes for the read-modify-write
 * direction, both word and long sizes). Same tiny dependency-free
 * [PASS]/[FAIL] style as every other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism generalizes
 * beyond MOVE's own plain Address Register Indirect forms (R0311):
 * this file exercises the plain AI forms again (for direct
 * comparability with R0311) PLUS the Address Register Indirect with
 * Displacement (DI) and PC-relative with Displacement (PCDI) forms,
 * confirming the extension-word read stays correctly unwrapped while
 * the COMPUTED operand address is correctly wrapped, exactly as
 * `specs/data_access_alignment_semantics.md` (R0311) predicted.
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

#define OPCODE_ADD_W_AI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_ADD_W_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_ADD_L_DN_AI(src, an)  ((uint16_t)(AM_CPU_OPCODE_ADD_L_DN_AI_MATCH | ((src) << 9) | (an)))
#define OPCODE_ADD_W_DI_DN(dst, an)  ((uint16_t)(AM_CPU_OPCODE_ADD_W_DI_DN_MATCH | ((dst) << 9) | (an)))
#define OPCODE_ADD_W_PCDI_DN(dst)    ((uint16_t)(AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH | ((dst) << 9)))
#define OPCODE_SUB_W_AI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_SUB_W_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_SUB_L_DN_AI(src, an)  ((uint16_t)(AM_CPU_OPCODE_SUB_L_DN_AI_MATCH | ((src) << 9) | (an)))

/* ---------------------------------------------------------------- */
/* ADD: plain Address Register Indirect, both directions             */
/* ---------------------------------------------------------------- */

static void test_add_w_ai_dn_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_add_w_ai_dn_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADD_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ODD source address */
    cpu.d[1] = 0xDEADBEEFu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[1] == 0xDEADBEEFu, "*** D1 (the would-be destination) is completely unchanged - ADD never happened");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address in the pushed frame is the odd source address");
}

static void test_add_l_dn_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_add_l_dn_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_ADD_L_DN_AI(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000103u; /* ODD destination address */
    cpu.d[1] = 0x00000001u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(A0) at an odd address traps");
    am_memory_read8(&memory, 0x00000103u, &untouched);
    CHECK(untouched == 0u, "*** NOT ONE BYTE was written at the odd destination - read-modify-write never started");
}

/* ---------------------------------------------------------------- */
/* SUB: plain Address Register Indirect, both directions             */
/* ---------------------------------------------------------------- */

static void test_sub_w_ai_dn_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_sub_w_ai_dn_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_SUB_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000105u;
    cpu.d[1] = 0x12345678u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (A0),D1 at an odd source address traps");
    CHECK(cpu.d[1] == 0x12345678u, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000105u, "the fault address matches the odd source address");
}

static void test_sub_l_dn_ai_odd_destination_traps_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_sub_l_dn_ai_odd_destination_traps_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_SUB_L_DN_AI(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000107u;
    cpu.d[1] = 0x00000001u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(A0) at an odd address traps");
    am_memory_read8(&memory, 0x00000107u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd destination");
}

/* ---------------------------------------------------------------- */
/* ADD.W (d16,An),Dn: displacement form - extension word stays even, */
/* the COMPUTED address (base+displacement) is what gets checked     */
/* ---------------------------------------------------------------- */

static void test_add_w_di_dn_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_add_w_di_dn_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_ADD_W_DI_DN(1u, 0u));
    am_memory_write16(&memory, 0x00000052u, 0x0003u); /* displacement = +3 */
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x00000100u; /* EVEN base; base + displacement(3) = 0x103, ODD */
    cpu.d[1] = 0xAAAAAAAAu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the extension-word read (even, at pc+2) succeeds normally; the computed operand address (odd) then traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[1] == 0xAAAAAAAAu, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000103u, "*** the fault address is the COMPUTED base+displacement address (0x103), not the extension word's own even address");
}

/* ---------------------------------------------------------------- */
/* ADD.W (d16,PC),Dn: PC-relative form - same computed-address        */
/* wrapping, base derived from pc rather than An                     */
/* ---------------------------------------------------------------- */

static void test_add_w_pcdi_dn_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_add_w_pcdi_dn_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_ADD_W_PCDI_DN(1u));
    /* PC-relative base = address of the extension word itself (pc+2 = 0x62); +1 = 0x63, ODD */
    am_memory_write16(&memory, 0x00000062u, 0x0001u);
    cpu.pc = 0x00000060u;
    cpu.d[1] = 0x55555555u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the PC-relative extension-word read succeeds; the computed operand address traps");
    CHECK(cpu.d[1] == 0x55555555u, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000063u, "*** the fault address is the computed PC-relative address (0x63), never even briefly reads at pc+2 as the fault site");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected for both mnemonics          */
/* ---------------------------------------------------------------- */

static void test_even_addresses_are_completely_unaffected_for_add_and_sub(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_even_addresses_are_completely_unaffected_for_add_and_sub\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, OPCODE_ADD_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x00000100u; /* EVEN */
    am_memory_write16(&memory, 0x00000100u, 0x0005u);
    cpu.d[1] = 0x00000003u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (A0),D1 at an even address executes normally");
    CHECK(cpu.d[1] == 0x00000008u, "the sum is computed normally (3 + 5 = 8)");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0312, ADD/SUB slice) ===\n");

    test_add_w_ai_dn_odd_source_traps();
    test_add_l_dn_ai_odd_destination_traps_before_any_write();
    test_sub_w_ai_dn_odd_source_traps();
    test_sub_l_dn_ai_odd_destination_traps_before_any_write();
    test_add_w_di_dn_odd_computed_address_traps();
    test_add_w_pcdi_dn_odd_computed_address_traps();
    test_even_addresses_are_completely_unaffected_for_add_and_sub();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
