/*
 * test_cpu_address_error_mul_div_chk.c
 *
 * Host-Side Automated Validation for R0319 - CPU Address Error for
 * DATA accesses, ninth slice: MULU/MULS/DIVU/DIVS/CHK's own entire
 * memory-form family - all read-only, word-only (real MC68000
 * hardware has no long-source form for any of these five mnemonics).
 * Same tiny dependency-free [PASS]/[FAIL] style as every other test
 * file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism generalizes to
 * this family's own single-read shape, identical structurally to
 * R0317's own CMP/MOVEA/ADDA/SUBA/CMPA slice, now extended to
 * mnemonics whose own downstream arithmetic (widening multiply,
 * division, bounds-check trap) is considerably more involved -
 * confirming the wrapper's own concern (the read itself) is fully
 * decoupled from what the handler does with the value afterward.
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

#define OPCODE_MULU_W_AI(dst, src) ((uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH | ((dst) << 9) | (src)))
#define OPCODE_MULS_W_AI(dst, src) ((uint16_t)(AM_CPU_OPCODE_MULS_W_AI_MATCH | ((dst) << 9) | (src)))
#define OPCODE_DIVU_W_AI(dst, src) ((uint16_t)(AM_CPU_OPCODE_DIVU_W_AI_MATCH | ((dst) << 9) | (src)))
#define OPCODE_DIVS_W_AI(dst, src) ((uint16_t)(AM_CPU_OPCODE_DIVS_W_AI_MATCH | ((dst) << 9) | (src)))
#define OPCODE_CHK_W_AI(dst, src)  ((uint16_t)(AM_CPU_OPCODE_CHK_W_AI_MATCH | ((dst) << 9) | (src)))
#define OPCODE_MULU_W_DI(dst, an)  ((uint16_t)(AM_CPU_OPCODE_MULU_W_DI_MATCH | ((dst) << 9) | (an)))

/* ---------------------------------------------------------------- */
/* MULU/MULS: read-only, odd source traps, destination unchanged     */
/* ---------------------------------------------------------------- */

static void test_mulu_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_mulu_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MULU_W_AI(1u, 0u));
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xDEADBEEFu;
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[1] == 0xDEADBEEFu, "*** D1 (the would-be destination) is completely unchanged - the multiply never happened");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd source address");
}

static void test_muls_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_MULS_W_AI(1u, 0u));
    cpu.a[0] = 0x00000103u;
    cpu.d[1] = 0x12345678u;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (A0),D1 at an odd source address traps");
    CHECK(cpu.d[1] == 0x12345678u, "D1 is completely unchanged");
}

/* ---------------------------------------------------------------- */
/* DIVU/DIVS: read-only, odd source traps                            */
/* ---------------------------------------------------------------- */

static void test_divu_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_DIVU_W_AI(1u, 0u));
    cpu.a[0] = 0x00000105u;
    cpu.d[1] = 0x00001000u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (A0),D1 at an odd source address traps");
    CHECK(cpu.d[1] == 0x00001000u, "*** D1 is completely unchanged - not even a zero-divide check is reached");
}

static void test_divs_w_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_w_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_DIVS_W_AI(1u, 0u));
    cpu.a[0] = 0x00000107u;
    cpu.d[1] = 0x00001000u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (A0),D1 at an odd source address traps");
    CHECK(cpu.d[1] == 0x00001000u, "D1 is completely unchanged");
}

/* ---------------------------------------------------------------- */
/* CHK: read-only, odd source traps BEFORE the bounds check itself   */
/* ---------------------------------------------------------------- */

static void test_chk_w_ai_odd_source_traps_before_bounds_check(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_w_ai_odd_source_traps_before_bounds_check\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write32(&memory, 6u * 4u, 0x00000300u); /* CHK's own vector 6, must NOT be the one taken */
    am_memory_write16(&memory, 0x00000050u, OPCODE_CHK_W_AI(1u, 0u));
    cpu.a[0] = 0x00000109u;
    cpu.d[1] = 0xFFFFu; /* would be a genuine bounds violation if the read had succeeded */
    cpu.pc = 0x00000050u;
    cpu.ssp = 0x00000400u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK.W (A0),D1 at an odd source address traps");
    CHECK(cpu.pc == 0x00000200u, "*** pc is loaded from vector 3 (Address Error), NOT vector 6 (CHK bounds) - the read fails before the bound is ever compared");
}

/* ---------------------------------------------------------------- */
/* MULU.W (d16,An),Dn: displacement form, computed-address wrapping  */
/* ---------------------------------------------------------------- */

static void test_mulu_w_di_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_mulu_w_di_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_MULU_W_DI(1u, 0u));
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
    am_memory_write16(&memory, 0x00000070u, OPCODE_MULU_W_AI(1u, 0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0003u);
    cpu.d[1] = 0x00000005u;
    cpu.pc = 0x00000070u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (A0),D1 at an even address executes normally");
    CHECK(cpu.d[1] == 0x0000000Fu, "the product is computed normally (5 * 3 = 15)");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0319, MULU/MULS/DIVU/DIVS/CHK slice) ===\n");

    test_mulu_w_ai_odd_source_traps();
    test_muls_w_ai_odd_source_traps();
    test_divu_w_ai_odd_source_traps();
    test_divs_w_ai_odd_source_traps();
    test_chk_w_ai_odd_source_traps_before_bounds_check();
    test_mulu_w_di_odd_computed_address_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
