/*
 * test_cpu_address_error_read_only.c
 *
 * Host-Side Automated Validation for R0317 - CPU Address Error for
 * DATA accesses, seventh slice: CMP/MOVEA/ADDA/SUBA/CMPA's own
 * entire memory-form family - all READ-ONLY (a comparison or an
 * address-register load/arithmetic, never a Memory write). Same tiny
 * dependency-free [PASS]/[FAIL] style as every other test file in
 * this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism generalizes to a
 * pure-read shape with no write-direction counterpart at all - a
 * simpler structural case than every prior slice (MOVE/ADD/SUB/AND/
 * OR/immediate/single-operand/shift-rotate all had at least one
 * read-modify-write form).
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

#define OPCODE_CMP_W_AI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_CMP_W_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_CMP_W_DI_DN(dst, an)  ((uint16_t)(AM_CPU_OPCODE_CMP_W_DI_DN_MATCH | ((dst) << 9) | (an)))
#define OPCODE_MOVEA_W_AI(an, src)   ((uint16_t)(AM_CPU_OPCODE_MOVEA_W_AI_MATCH | ((an) << 9) | (src)))
#define OPCODE_ADDA_W_AI(an, src)    ((uint16_t)(AM_CPU_OPCODE_ADDA_W_AI_MATCH | ((an) << 9) | (src)))
#define OPCODE_SUBA_W_AI(an, src)    ((uint16_t)(AM_CPU_OPCODE_SUBA_W_AI_MATCH | ((an) << 9) | (src)))
#define OPCODE_CMPA_W_AI(an, src)    ((uint16_t)(AM_CPU_OPCODE_CMPA_W_AI_MATCH | ((an) << 9) | (src)))

/* ---------------------------------------------------------------- */
/* CMP: read-only, odd source traps, destination register unchanged  */
/* ---------------------------------------------------------------- */

static void test_cmp_w_ai_dn_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_cmp_w_ai_dn_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMP_W_AI_DN(1u, 0u));
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xDEADBEEFu;
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[1] == 0xDEADBEEFu, "*** D1 (never modified by CMP anyway) is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd source address");
}

/* ---------------------------------------------------------------- */
/* MOVEA/ADDA/SUBA/CMPA: read-only, load/arithmetic/compare into An  */
/* ---------------------------------------------------------------- */

static void test_movea_w_ai_odd_source_traps_leaves_an_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_ai_odd_source_traps_leaves_an_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_MOVEA_W_AI(1u, 0u));
    cpu.a[0] = 0x00000103u;
    cpu.a[1] = 0x77777777u;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (A0),A1 at an odd source address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.a[1] == 0x77777777u, "*** A1 (the would-be destination) is completely unchanged");
}

static void test_adda_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_adda_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_ADDA_W_AI(1u, 0u));
    cpu.a[0] = 0x00000105u;
    cpu.a[1] = 0x00001000u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDA.W (A0),A1 at an odd source address traps");
    CHECK(cpu.a[1] == 0x00001000u, "A1 is completely unchanged");
}

static void test_suba_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_SUBA_W_AI(1u, 0u));
    cpu.a[0] = 0x00000107u;
    cpu.a[1] = 0x00001000u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (A0),A1 at an odd source address traps");
    CHECK(cpu.a[1] == 0x00001000u, "A1 is completely unchanged");
}

static void test_cmpa_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_CMPA_W_AI(1u, 0u));
    cpu.a[0] = 0x00000109u;
    cpu.pc = 0x00000050u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (A0),A1 at an odd source address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* CMP.W (d16,An),Dn: displacement form, computed-address wrapping   */
/* ---------------------------------------------------------------- */

static void test_cmp_w_di_dn_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_cmp_w_di_dn_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_CMP_W_DI_DN(1u, 0u));
    am_memory_write16(&memory, 0x00000062u, 0x0003u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000060u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the extension-word read succeeds; the computed source address then traps");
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

    printf("test_even_address_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, OPCODE_MOVEA_W_AI(1u, 0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x1234u);
    cpu.pc = 0x00000070u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (A0),A1 at an even address executes normally");
    CHECK((cpu.a[1] & 0x0000FFFFu) == 0x00001234u, "the value is loaded normally");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0317, read-only slice) ===\n");

    test_cmp_w_ai_dn_odd_source_traps();
    test_movea_w_ai_odd_source_traps_leaves_an_unchanged();
    test_adda_w_ai_odd_source_traps();
    test_suba_w_ai_odd_source_traps();
    test_cmpa_w_ai_odd_source_traps();
    test_cmp_w_di_dn_odd_computed_address_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
