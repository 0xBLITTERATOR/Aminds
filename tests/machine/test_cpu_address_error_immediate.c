/*
 * test_cpu_address_error_immediate.c
 *
 * Host-Side Automated Validation for R0314 - CPU Address Error for
 * DATA accesses, fourth slice: ADDI/SUBI/ANDI/ORI/EORI's own entire
 * memory-form family (Dn-only forms are register-direct, no Memory
 * access, and are unaffected). Same tiny dependency-free [PASS]/
 * [FAIL] style as every other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism continues to
 * generalize to a THREE-extension-word shape: the immediate value
 * (always at pc+2, excluded), the ea displacement for DI/IX forms
 * (always at pc+4 or pc+2 depending on form, excluded), and the
 * COMPUTED destination address (wrapped) - a read-modify-write, like
 * ADD's/SUB's own Dn,(An) direction, but with an IMMEDIATE source
 * rather than a register.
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

#define OPCODE_ADDI_W_AI(an) ((uint16_t)(AM_CPU_OPCODE_ADDI_W_AI_MATCH | (an)))
#define OPCODE_ADDI_L_AI(an) ((uint16_t)(AM_CPU_OPCODE_ADDI_L_AI_MATCH | (an)))
#define OPCODE_ADDI_W_DI(an) ((uint16_t)(AM_CPU_OPCODE_ADDI_W_DI_MATCH | (an)))
#define OPCODE_SUBI_W_AI(an) ((uint16_t)(AM_CPU_OPCODE_SUBI_W_AI_MATCH | (an)))
#define OPCODE_SUBI_L_AI(an) ((uint16_t)(AM_CPU_OPCODE_SUBI_L_AI_MATCH | (an)))
#define OPCODE_ANDI_W_DI(an) ((uint16_t)(AM_CPU_OPCODE_ANDI_W_DI_MATCH | (an)))
#define OPCODE_ORI_L_AI(an)  ((uint16_t)(AM_CPU_OPCODE_ORI_L_AI_MATCH | (an)))
#define OPCODE_EORI_W_AI(an) ((uint16_t)(AM_CPU_OPCODE_EORI_W_AI_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* ADDI.W #imm,(An): read-modify-write, odd destination traps        */
/* BEFORE the read (the immediate is already known, no source Memory */
/* read needed before the destination access)                        */
/* ---------------------------------------------------------------- */

static void test_addi_w_ai_odd_destination_traps_before_any_access(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;
    uint8_t untouched;

    printf("test_addi_w_ai_odd_destination_traps_before_any_access\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDI_W_AI(0u));
    am_memory_write16(&memory, 0x00000012u, 0x0005u); /* immediate = 5 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ODD destination */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the immediate word (even, at pc+2) is read normally; the computed destination (odd) then traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address is the odd destination address");
    am_memory_read8(&memory, 0x00000101u, &untouched);
    CHECK(untouched == 0u, "*** NOT ONE BYTE was written at the odd destination - the read-modify-write never started");
}

static void test_addi_l_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_ADDI_L_AI(0u));
    am_memory_write32(&memory, 0x00000022u, 0x00000001u);
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000103u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #1,(A0) at an odd destination traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* SUBI: same read-modify-write shape, different arithmetic          */
/* ---------------------------------------------------------------- */

static void test_subi_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_subi_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_SUBI_W_AI(0u));
    am_memory_write16(&memory, 0x00000032u, 0x0002u);
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000105u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBI.W #2,(A0) at an odd destination traps");
    am_memory_read8(&memory, 0x00000105u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd destination");
}

static void test_subi_l_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subi_l_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_SUBI_L_AI(0u));
    am_memory_write32(&memory, 0x00000042u, 0x00000001u);
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000107u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBI.L #1,(A0) at an odd destination traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* ANDI.W #imm,(d16,An): three-extension-word shape - immediate at   */
/* pc+2 (even), ea displacement at pc+4 (even), computed destination */
/* (possibly odd) - all three correctly, independently handled       */
/* ---------------------------------------------------------------- */

static void test_andi_w_di_odd_computed_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_andi_w_di_odd_computed_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_ANDI_W_DI(0u));
    am_memory_write16(&memory, 0x00000052u, 0x00FFu); /* immediate mask */
    am_memory_write16(&memory, 0x00000054u, 0x0003u); /* ea displacement = +3 */
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x00000100u; /* even base; base + displacement(3) = 0x103, ODD */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** both extension words (immediate, ea displacement) are read normally; the computed destination traps");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000103u, "*** the fault address is the COMPUTED base+displacement address, not either extension word's own address");
}

/* ---------------------------------------------------------------- */
/* OR/EOR: same shape confirmed for the remaining two mnemonics      */
/* ---------------------------------------------------------------- */

static void test_ori_l_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_ORI_L_AI(0u));
    am_memory_write32(&memory, 0x00000062u, 0x000000FFu);
    cpu.pc = 0x00000060u;
    cpu.a[0] = 0x00000109u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #0xFF,(A0) at an odd destination traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_eori_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000070u, OPCODE_EORI_W_AI(0u));
    am_memory_write16(&memory, 0x00000072u, 0x00FFu);
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x0000010Bu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EORI.W #0xFF,(A0) at an odd destination traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected                             */
/* ---------------------------------------------------------------- */

static void test_even_destination_is_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_even_destination_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, OPCODE_ADDI_W_AI(0u));
    am_memory_write16(&memory, 0x00000082u, 0x0005u);
    cpu.pc = 0x00000080u;
    cpu.a[0] = 0x00000100u; /* EVEN */
    am_memory_write16(&memory, 0x00000100u, 0x0003u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.W #5,(A0) at an even address executes normally");
    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0008u, "the sum is computed and written normally (3 + 5 = 8)");
    CHECK(cpu.pc == 0x00000084u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0314, immediate slice) ===\n");

    test_addi_w_ai_odd_destination_traps_before_any_access();
    test_addi_l_ai_odd_destination_traps();
    test_subi_w_ai_odd_destination_traps();
    test_subi_l_ai_odd_destination_traps();
    test_andi_w_di_odd_computed_destination_traps();
    test_ori_l_ai_odd_destination_traps();
    test_eori_w_ai_odd_destination_traps();
    test_even_destination_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
