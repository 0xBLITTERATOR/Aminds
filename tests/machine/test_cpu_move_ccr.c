/*
 * test_cpu_move_ccr.c
 *
 * Host-Side Automated Validation for R0284 - CPU Move CCR:
 * MOVE <ea>,CCR across all twelve addressing modes (Dn, An, AI, PI,
 * PD, DI, IX, AW, AL, PCDI, PCIX, IMM). Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_movea.c, whose own handlers this
 * Release's own handlers are directly copy-adapted from.
 *
 * Unprivileged. The source is a word read; only the low byte is used,
 * REPLACING CCR directly (not combined via any bitwise operator). The
 * upper (system) byte of sr is always preserved.
 */
#include "aminds/am_cpu.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

/* R0565 (ADR-0011 Amendment A1, A1.2 item 6, RATIFIED 2026-11-22): amended where it lives. am_cpu_execute_instruction now writes
 * cur_opcode immediately before dispatch - the stated deviation from the untouched-on-failure contract (the field is a transient
 * description of the instruction now executing, as reset_line is) - so this suite's whole-CPU "untouched" comparisons exclude that one
 * field; every other byte of am_cpu_t is still compared. trace_pending needs no exclusion: it is sampled at the top and cleared again on
 * every failed return (ADR-0087 D1). Was: memcmp over the whole am_cpu_t. */
static int r0565_cpu_cmp(const am_cpu_t *a, const am_cpu_t *b)
{
    am_cpu_t x;
    am_cpu_t y;

    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    x.cur_opcode = 0u;
    y.cur_opcode = 0u;
    return memcmp(&x, &y, sizeof(x));
}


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

static uint16_t move_ccr_dn_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_DN_MATCH | reg); }
static uint16_t move_ccr_an_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AN_MATCH | reg); }
static uint16_t move_ccr_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AI_MATCH | reg); }
static uint16_t move_ccr_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PI_MATCH | reg); }
static uint16_t move_ccr_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PD_MATCH | reg); }
static uint16_t move_ccr_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_DI_MATCH | reg); }
static uint16_t move_ccr_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_IX_MATCH | reg); }
static uint16_t move_ccr_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_CCR_AW_MATCH; }
static uint16_t move_ccr_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_CCR_AL_MATCH; }
static uint16_t move_ccr_pcdi_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_CCR_PCDI_MATCH; }
static uint16_t move_ccr_pcix_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_CCR_PCIX_MATCH; }
static uint16_t move_ccr_imm_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_CCR_IMM_MATCH; }

static void poison_registers(am_cpu_t *cpu)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu->a[i] = 0xBEEF0000u + (uint32_t)i;
    }
}

/* ===================== AI (full battery) ===================== */

static void test_move_ccr_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0xFF15u); /* low byte 0x15 = X, Z, C */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words for (An)");
    CHECK((cpu.sr & 0x00FFu) == 0x0015u, "CCR = low byte of the source word (0x15)");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_move_ccr_ai_replaces_not_combines(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_ai_replaces_not_combines\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x0002u); /* only V set */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0x0011u; /* X and C set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == 0x0002u, "*** CCR is REPLACED (0x02, only V) - a WRONG "
          "implementation that OR'd/combined with the prior CCR would have instead produced 0x13 "
          "(X, V, C)");
}

static void test_move_ccr_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_ccr_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0xFFFFu);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE (An),CCR");
}

static void test_move_ccr_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_ccr_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_move_ccr_ai_targets_no_register_or_extra_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_ai_targets_no_register_or_extra_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x0000u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u; /* re-seed after poisoning, since A0 is the source register */
    cpu.usp = 0xCAFEBABEu;
    cpu.ssp = 0x0000BEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u, "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0x0000BEEFu, "usp and ssp are unchanged");
}

static void test_move_ccr_ai_does_not_misdecode_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_ai_does_not_misdecode_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE Dn,CCR (mode 000) - structurally adjacent to AI's own mode 010 */
    am_memory_write16(&memory, 0x00000110u, move_ccr_dn_opcode(3u));
    cpu.pc = 0x00000110u;
    cpu.d[3] = 0x000000FFu;
    am_cpu_execute_instruction(&cpu, &memory);
    /* R0373 redefinition (Manifest Sec 24.2). This asserted 0x00FF, which
     * assumed an eight-bit CCR. The MC68000 User's Manual, Section 2:
     * "Bits 5, 6, 7, 11, 12, and 14 are undefined and reserved for future
     * expansion" - so a CCR write of $FF lands as $1F. The test's own
     * purpose is unchanged and is still tested: $1F could only have come
     * from D3, since the memory this opcode would have read had the AI
     * row swallowed it holds zero. */
    CHECK((cpu.sr & 0x00FFu) == 0x001Fu, "the Dn-shaped opcode still decodes to its OWN real "
          "effect (reads D3 directly, not memory), unaffected by this Release's own new AI row");
}

static void test_move_ccr_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_ccr_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, move_ccr_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000100u, move_ccr_ai_opcode(0u));
    am_memory_write16(&memory_a, 0x00000300u, 0x001Fu);
    am_memory_write16(&memory_b, 0x00000300u, 0x001Fu);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE (An),CCR with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== Remaining forms - one basic test each ===================== */

static void test_move_ccr_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_dn_opcode(2u));
    cpu.pc = 0x00000100u;
    cpu.d[2] = 0xFFFF0007u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE D2,CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK((cpu.sr & 0x00FFu) == 0x0007u, "CCR = low byte of D2 (0x07)");
}

static void test_move_ccr_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_an_opcode(2u));
    cpu.pc = 0x00000100u;
    cpu.a[2] = 0x0000000Fu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE A2,CCR returns AM_OK");
    CHECK((cpu.sr & 0x00FFu) == 0x000Fu, "CCR = low byte of A2 (0x0F)");
}

static void test_move_ccr_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x0003u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0)+,CCR returns AM_OK");
    CHECK((cpu.sr & 0x00FFu) == 0x0003u, "CCR = 0x03");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_move_ccr_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002FEu, 0x0005u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE -(A0),CCR returns AM_OK");
    CHECK((cpu.sr & 0x00FFu) == 0x0005u, "CCR = 0x05");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_move_ccr_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_di_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x0010u); /* displacement */
    am_memory_write16(&memory, 0x00000310u, 0x0009u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (16,A0),CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK((cpu.sr & 0x00FFu) == 0x0009u, "address = A0(0x300) + 16 = 0x310, CCR = 0x09");
}

static void test_move_ccr_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4 */
    am_memory_write16(&memory, 0x00000314u, 0x000Bu);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (4,A0,D2.L),CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK((cpu.sr & 0x00FFu) == 0x000Bu, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, CCR = 0x0B");
}

static void test_move_ccr_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_aw_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 0x000Du);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE ($300).W,CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK((cpu.sr & 0x00FFu) == 0x000Du, "CCR = 0x0D");
}

static void test_move_ccr_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_al_opcode());
    am_memory_write32(&memory, 0x00000102u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 0x0011u);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE ($00000300).L,CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6");
    CHECK((cpu.sr & 0x00FFu) == 0x0011u, "CCR = 0x11");
}

static void test_move_ccr_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_pcdi_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0010u); /* displacement, base = pc+2 = 0x102 */
    am_memory_write16(&memory, 0x00000112u, 0x0013u);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (16,PC),CCR returns AM_OK");
    CHECK((cpu.sr & 0x00FFu) == 0x0013u, "address = pc+2(0x102) + 16 = 0x112, CCR = 0x13");
}

static void test_move_ccr_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_pcix_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4, base = pc+2 = 0x102 */
    am_memory_write16(&memory, 0x00000116u, 0x0015u);
    cpu.pc = 0x00000100u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (4,PC,D2.L),CCR returns AM_OK");
    CHECK((cpu.sr & 0x00FFu) == 0x0015u, "address = pc+2(0x102) + D2(0x10) + disp8(4) = 0x116, CCR = 0x15");
}

static void test_move_ccr_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_ccr_imm_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0017u);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE #imm,CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK((cpu.sr & 0x00FFu) == 0x0017u, "CCR = 0x17");
}

int main(void)
{
    printf("=== Aminds CPU Move CCR verification (R0284: MOVE <ea>,CCR) ===\n\n");

    test_move_ccr_ai_basic();
    test_move_ccr_ai_replaces_not_combines();
    test_move_ccr_ai_leaves_system_byte_unaffected();
    test_move_ccr_ai_read_failure_leaves_cpu_completely_unchanged();
    test_move_ccr_ai_targets_no_register_or_extra_memory();
    test_move_ccr_ai_does_not_misdecode_dn_shape();
    test_move_ccr_ai_is_deterministic_across_instances();

    test_move_ccr_dn_basic();
    test_move_ccr_an_basic();
    test_move_ccr_pi_basic();
    test_move_ccr_pd_basic();
    test_move_ccr_di_basic();
    test_move_ccr_ix_basic();
    test_move_ccr_aw_basic();
    test_move_ccr_al_basic();
    test_move_ccr_pcdi_basic();
    test_move_ccr_pcix_basic();
    test_move_ccr_imm_basic();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
