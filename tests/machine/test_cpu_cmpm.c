/*
 * test_cpu_cmpm.c
 *
 * Host-Side Automated Validation for R0287 - CPU Compare Memory to
 * Memory: CMPM.B/.W/.L (Ay)+,(Ax)+. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * Structurally distinct from CMPA: CMPM has exactly ONE addressing
 * shape (always both operands postincrement-addressed), so this file
 * has no addressing-mode matrix. Computes Ax_value - Ay_value (dest
 * minus source) for flags only, reusing CMP's own exact N/Z/V/C
 * formula (X unaffected). Both address registers are postincremented
 * unconditionally, source (Ay) first, then destination (Ax) - this is
 * the FIRST instruction in this codebase to perform two independent
 * fallible memory reads, each with its own address-register side
 * effect, in one instruction.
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

static uint16_t cmpm_b_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_CMPM_B_MATCH | (ax << 9) | ay); }
static uint16_t cmpm_w_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_CMPM_W_MATCH | (ax << 9) | ay); }
static uint16_t cmpm_l_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_CMPM_L_MATCH | (ax << 9) | ay); }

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

/* ===================== CMPM.L (full battery) ===================== */

static void test_cmpm_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u)); /* Ax=A0, Ay=A1 */
    am_memory_write32(&memory, 0x00000300u, 0x00000005u); /* Ax's own destination value */
    am_memory_write32(&memory, 0x00000310u, 0x00000003u); /* Ay's own source value */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPM.L (A1)+,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "5 - 3 = 2, nonzero: Z=0");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "5 - 3 = 2, positive: N=0");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "no borrow: C=0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "no overflow: V=0");
}

static void test_cmpm_l_does_not_write_back(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t dest_mem;
    uint32_t src_mem;

    printf("test_cmpm_l_does_not_write_back\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write32(&memory, 0x00000300u, 0x00000005u);
    am_memory_write32(&memory, 0x00000310u, 0x00000003u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000300u, &dest_mem);
    am_memory_read32(&memory, 0x00000310u, &src_mem);
    CHECK(dest_mem == 0x00000005u && src_mem == 0x00000003u,
          "*** neither memory operand is written - CMPM computes for flags only, the same "
          "\"compute but never store\" shape CMP/CMPA already established");
}

static void test_cmpm_l_postincrements_both_registers_by_4(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_postincrements_both_registers_by_4\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000304u, "Ax (A0) IS postincremented by 4 (long size)");
    CHECK(cpu.a[1] == 0x00000314u, "*** Ay (A1) IS ALSO postincremented by 4 - BOTH registers "
          "advance unconditionally, regardless of the compare result");
}

static void test_cmpm_l_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write32(&memory, 0x00000300u, 0x00000003u);
    am_memory_write32(&memory, 0x00000310u, 0x00000005u); /* dest < src: borrow */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X remains SET even though C is also set by this same "
          "borrow - CMP-family instructions never touch X, the defining distinction from SUB");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 - 5 borrows");
}

static void test_cmpm_l_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write32(&memory, 0x00000300u, 0x7FFFFFFFu); /* Ax: max positive */
    am_memory_write32(&memory, 0x00000310u, 0xFFFFFFFFu); /* Ay: -1 */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive - negative would overflow into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow would occur");
}

static void test_cmpm_l_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmpm_l_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x000003FEu; /* Ay: the injected fault's target (R0355; EVEN -
        an odd long EA would raise Address Error first) */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmpm_l_destination_read_failure_leaves_source_postincrement_standing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_destination_read_failure_leaves_source_postincrement_standing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write32(&memory, 0x00000310u, 0x00000003u); /* Ay's own read succeeds */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x000003FEu; /* Ax: the injected fault's target (R0355; EVEN -
        an odd long EA would raise Address Error first) */
    cpu.a[1] = 0x00000310u;

    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the source read SUCCEEDS but the subsequent destination read fails");
    CHECK(cpu.a[1] == 0x00000314u, "*** Ay's own postincrement is NOT rolled back - it already "
          "committed as its own independent step before the destination read was ever attempted, "
          "the same real-hardware \"each operand fetch is its own committed bus cycle\" behavior");
    CHECK(cpu.a[0] == 0x000003FEu, "Ax itself is untouched, since its own read never succeeded"); /* R0355: EVEN target */
    CHECK(cpu.pc == 0x00000100u, "pc is NOT advanced");
    memfault_reset();
}

static void test_cmpm_l_targets_no_dn_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_targets_no_dn_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write32(&memory, 0x00000300u, 0x00000005u);
    am_memory_write32(&memory, 0x00000310u, 0x00000003u);
    cpu.pc = 0x00000100u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u; /* re-seed the two registers this instruction actually uses */
    cpu.a[1] = 0x00000310u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u,
          "*** every D register is unchanged - CMPM never touches any Dn register at all");
    CHECK(cpu.a[2] == 0xBEEF0002u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register (not Ax/Ay themselves) is unchanged");
}

static void test_cmpm_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmpm_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write16(&memory_b, 0x00000100u, cmpm_l_opcode(0u, 1u));
    am_memory_write32(&memory_a, 0x00000300u, 0x00000005u);
    am_memory_write32(&memory_b, 0x00000300u, 0x00000005u);
    am_memory_write32(&memory_a, 0x00000310u, 0x00000003u);
    am_memory_write32(&memory_b, 0x00000310u, 0x00000003u);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;
    cpu_a.a[1] = 0x00000310u;
    cpu_b.a[1] = 0x00000310u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMPM.L with identical starting state are byte-for-byte "
          "identical");
}

static void test_cmpm_l_does_not_misdecode_eor_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_does_not_misdecode_eor_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* EOR.L D0,D0 (mode 000) - structurally adjacent to CMPM.L's own mode 001 */
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_EOR_L_DN_DN_MATCH);
    cpu.pc = 0x00000100u;
    cpu.d[0] = 0x0000000Fu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u, "the EOR.L-shaped opcode (mode 000) still decodes to its OWN "
          "real effect (D0 XOR D0 = 0), unaffected by this Release's own new mode-001 row - the "
          "two never collide");
}

static void test_cmpm_l_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_l_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* CMPA.L (opmode 111) - a completely different opmode value from CMPM's own 110 */
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_CMPA_L_DN_MATCH);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 5u;
    cpu.d[0] = 3u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "the CMPA.L-shaped opcode still decodes to its OWN real "
          "effect (5 - 3, nonzero), unaffected by this Release's own new row");
}

/* ===================== CMPM.B / CMPM.W - one basic test each ===================== */

static void test_cmpm_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_b_opcode(0u, 1u));
    am_memory_write8(&memory, 0x00000300u, 0x05u);
    am_memory_write8(&memory, 0x00000310u, 0x05u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPM.B (A1)+,(A0)+ returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "5 - 5 = 0: Z is set");
    CHECK(cpu.a[0] == 0x00000301u && cpu.a[1] == 0x00000311u,
          "both registers postincremented by exactly 1 (byte size)");
}

static void test_cmpm_b_a7_postincrements_by_2_for_both_registers(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_b_a7_postincrements_by_2_for_both_registers\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Ax=A7, Ay=A6: exercises the A7-stays-word-aligned exception on the destination side
     * specifically, while the source side (A6) uses the ordinary +1 byte rule */
    am_memory_write16(&memory, 0x00000100u, cmpm_b_opcode(7u, 6u));
    cpu.pc = 0x00000100u;
    cpu.usp = 0x00000300u; /* am_cpu_init leaves Supervisor CLEAR, so A7 resolves to usp */
    cpu.a[6] = 0x00000310u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[6] == 0x00000311u, "Ay (A6, an ordinary register) postincrements by exactly 1");
    CHECK(cpu.usp == 0x00000302u, "*** Ax (A7) postincrements by 2, not 1 - A7 must always remain "
          "word-aligned, the same byte-size exception every prior postincrement handler in this "
          "codebase already honors");
}

static void test_cmpm_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpm_w_opcode(0u, 1u));
    am_memory_write16(&memory, 0x00000300u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 0x0005u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.a[1] = 0x00000310u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPM.W (A1)+,(A0)+ returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "0x10 - 0x05 = 0x0B, nonzero: Z=0");
    CHECK(cpu.a[0] == 0x00000302u && cpu.a[1] == 0x00000312u,
          "both registers postincremented by exactly 2 (word size)");
}

/* ===================== Same-register edge case ===================== */

static void test_cmpm_w_same_register_for_both_operands(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_w_same_register_for_both_operands\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* CMPM.W (A3)+,(A3)+ - legal on real hardware. mem[0x300]=V1 (read as Ay/source FIRST),
     * mem[0x302]=V2 (read as Ax/destination SECOND, from A3's own ALREADY-incremented address) */
    am_memory_write16(&memory, 0x00000100u, cmpm_w_opcode(3u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x0007u); /* V1 */
    am_memory_write16(&memory, 0x00000302u, 0x000Bu); /* V2 */
    cpu.pc = 0x00000100u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPM.W (A3)+,(A3)+ returns AM_OK");
    CHECK(cpu.a[3] == 0x00000304u, "*** A3 ends up advanced by TWICE the operand size (4, not 2) - "
          "both the source's own and the destination's own postincrement apply to the SAME "
          "register in sequence");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** the compare result is V2(0x0B) - V1(0x07) = 0x04, "
          "nonzero - the destination read genuinely observed A3's own ALREADY-incremented address "
          "(0x302, holding V2), not a stale pre-increment value that would have re-read V1 against "
          "itself and produced Z=1 instead");
}

int main(void)
{
    printf("=== Aminds CPU Compare Memory to Memory verification (R0287: CMPM.B/.W/.L) ===\n\n");

    test_cmpm_l_basic();
    test_cmpm_l_does_not_write_back();
    test_cmpm_l_postincrements_both_registers_by_4();
    test_cmpm_l_x_unaffected_when_set();
    test_cmpm_l_v_set_c_set_positive_minus_negative_overflow();
    test_cmpm_l_source_read_failure_leaves_cpu_completely_unchanged();
    test_cmpm_l_destination_read_failure_leaves_source_postincrement_standing();
    test_cmpm_l_targets_no_dn_register();
    test_cmpm_l_is_deterministic_across_instances();
    test_cmpm_l_does_not_misdecode_eor_shaped_opcode();
    test_cmpm_l_does_not_misdecode_cmpa_shaped_opcode();

    test_cmpm_b_basic();
    test_cmpm_b_a7_postincrements_by_2_for_both_registers();
    test_cmpm_w_basic();

    test_cmpm_w_same_register_for_both_operands();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
