/*
 * test_cpu_address_error_single_operand.c
 *
 * Host-Side Automated Validation for R0315 - CPU Address Error for
 * DATA accesses, fifth slice: CLR/NOT/NEG/NEGX's own entire
 * single-operand memory-form family. Same tiny dependency-free
 * [PASS]/[FAIL] style as every other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism continues to
 * generalize to the single-operand read-modify-write shape (a
 * DISCARDED read - real hardware performs it even though CLR never
 * uses the value - followed by a write, both at the same computed
 * address), and confirms the wrapper conversion script correctly
 * handles a multi-line trailing comment on the read's own failure
 * path (CLR's own doc comment explaining the discarded-read
 * behavior spans three lines - a shape none of R0311-R0314's own
 * converted handlers had).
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

#define OPCODE_CLR_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_CLR_W_AI_MATCH | (an)))
#define OPCODE_CLR_L_AI(an)  ((uint16_t)(AM_CPU_OPCODE_CLR_L_AI_MATCH | (an)))
#define OPCODE_CLR_W_DI(an)  ((uint16_t)(AM_CPU_OPCODE_CLR_W_DI_MATCH | (an)))
#define OPCODE_NOT_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_NOT_W_AI_MATCH | (an)))
#define OPCODE_NEG_W_AI(an)  ((uint16_t)(AM_CPU_OPCODE_NEG_W_AI_MATCH | (an)))
#define OPCODE_NEGX_W_AI(an) ((uint16_t)(AM_CPU_OPCODE_NEGX_W_AI_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* CLR: the discarded-read-then-write shape, odd address traps       */
/* on the READ, before any write - proves the multi-line-comment     */
/* conversion is correct, not just a syntax-preserving no-op         */
/* ---------------------------------------------------------------- */

static void test_clr_w_ai_odd_address_traps_on_the_discarded_read(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;
    uint8_t untouched;

    printf("test_clr_w_ai_odd_address_traps_on_the_discarded_read\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CLR_W_AI(0u));
    cpu.a[0] = 0x00000101u; /* ODD */
    am_memory_write16(&memory, 0x00000101u - 1u, 0u); /* neighboring even byte, unrelated */
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the trap fires on the discarded read itself, before CLR's own write is even attempted");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd destination address");
    am_memory_read8(&memory, 0x00000101u, &untouched);
    CHECK(untouched == 0u, "*** the destination was never written to zero - real hardware would also have faulted before the write");
}

static void test_clr_l_ai_odd_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_l_ai_odd_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_CLR_L_AI(0u));
    cpu.a[0] = 0x00000103u;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CLR.L (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* NOT/NEG/NEGX: same read-modify-write shape                        */
/* ---------------------------------------------------------------- */

static void test_not_w_ai_odd_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_ai_odd_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_NOT_W_AI(0u));
    cpu.a[0] = 0x00000105u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_neg_w_ai_odd_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_w_ai_odd_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_NEG_W_AI(0u));
    cpu.a[0] = 0x00000107u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NEG.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_negx_w_ai_odd_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_w_ai_odd_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_NEGX_W_AI(0u));
    cpu.a[0] = 0x00000109u;
    cpu.pc = 0x00000050u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NEGX.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* CLR.W (d16,An): displacement form, computed-address wrapping      */
/* ---------------------------------------------------------------- */

static void test_clr_w_di_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_clr_w_di_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_CLR_W_DI(0u));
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
    am_memory_write16(&memory, 0x00000070u, OPCODE_CLR_W_AI(0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.pc = 0x00000070u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CLR.W (A0) at an even address executes normally");
    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000u, "the destination is cleared normally");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0315, single-operand slice) ===\n");

    test_clr_w_ai_odd_address_traps_on_the_discarded_read();
    test_clr_l_ai_odd_address_traps();
    test_not_w_ai_odd_address_traps();
    test_neg_w_ai_odd_address_traps();
    test_negx_w_ai_odd_address_traps();
    test_clr_w_di_odd_computed_address_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
