/*
 * test_cpu_neg.c
 *
 * Host-Side Automated Validation for R0290 - CPU NEG.B/.W/.L, Dn AND
 * all seven data-alterable memory forms. Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_not.c/test_cpu_clr.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * Unlike NOT/CLR (V/C unconditionally cleared, X unaffected), NEG has
 * genuine data-dependent V/C, and X mirrors C - the same borrow/
 * overflow formula SUB.B/W/L Dn,Dn already established (R0011/R0014),
 * reused here with the minuend fixed at 0. The boundary tests below
 * (0, 1, the width's own most-negative value, and an ordinary
 * mid-range value) exercise every (is_borrow, is_overflow) combination
 * NEG can ever produce.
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

static void poison_registers(am_cpu_t *cpu)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu->a[i] = 0xBEEF0000u + (uint32_t)i;
    }
    cpu->usp = 0xCAFEBABEu;
    cpu->ssp = 0xF00DF00Du;
}

static uint16_t neg_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_B_MATCH | reg); }
static uint16_t neg_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_W_MATCH | reg); }
static uint16_t neg_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_L_MATCH | reg); }
static uint16_t neg_l_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_L_AI_MATCH | reg); }
static uint16_t neg_l_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_L_PI_MATCH | reg); }
static uint16_t neg_l_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_L_PD_MATCH | reg); }
static uint16_t neg_l_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_L_DI_MATCH | reg); }
static uint16_t neg_l_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_L_IX_MATCH | reg); }
static uint16_t neg_l_aw_opcode(void) { return AM_CPU_OPCODE_NEG_L_AW_MATCH; }
static uint16_t neg_l_al_opcode(void) { return AM_CPU_OPCODE_NEG_L_AL_MATCH; }
static uint16_t neg_b_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_B_AI_MATCH | reg); }
static uint16_t neg_w_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEG_W_AI_MATCH | reg); }

/* ---------------------------------------------------------------- */
/* NEG.L Dn                                                          */
/* ---------------------------------------------------------------- */

static void test_neg_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, neg_l_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x00000005u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NEG.L D4 returns AM_OK");
    CHECK(cpu.d[4] == 0xFFFFFFFBu, "D4 becomes the two's-complement negation (0 - 5)");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_neg_l_zero_operand_is_value_no_op_but_flags_recomputed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_zero_operand_is_value_no_op_but_flags_recomputed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, neg_l_opcode(3));
    cpu.pc = 0x00000020u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x00000000u, "0 - 0 == 0: the only value for which NEG is a true no-op");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared even though it started poisoned set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared: no borrow when negating zero");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C: also cleared");
}

static void test_neg_l_one_sets_borrow_no_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_one_sets_borrow_no_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, neg_l_opcode(3));
    cpu.pc = 0x00000030u;
    cpu.d[3] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xFFFFFFFFu, "0 - 1 == 0xFFFFFFFF");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: result's own top bit is set");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: no overflow negating a small value");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: any nonzero operand always borrows");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C: also set");
}

static void test_neg_l_most_negative_value_sets_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_most_negative_value_sets_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, neg_l_opcode(3));
    cpu.pc = 0x00000040u;
    cpu.d[3] = 0x80000000u; /* the one value NEG.L cannot represent the negation of */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x80000000u, "0 - 0x80000000 wraps back to 0x80000000 itself");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: overflow, the result cannot be represented");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: this operand is nonzero, so it still borrows");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C: also set");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the (unchanged) result's own top bit is set");
}

static void test_neg_l_ordinary_negative_value_no_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_ordinary_negative_value_no_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, neg_l_opcode(3));
    cpu.pc = 0x00000050u;
    cpu.d[3] = 0x00000064u; /* 100 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xFFFFFF9Cu, "0 - 100 == -100, ordinary case");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary in-range negation");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: nonzero operand borrows");
}

static void test_neg_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, neg_l_opcode(2));
    cpu.pc = 0x00000060u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (uint32_t)(0u - 0xDEAD0002u), "D2 is negated");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_neg_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_neg_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, neg_l_opcode(1));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 5u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by NEG.L Dn");
}

static void test_neg_l_does_not_misdecode_size_variants_or_move_ccr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_l_does_not_misdecode_size_variants_or_move_ccr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    CHECK((AM_CPU_OPCODE_NEG_B_MATCH & AM_CPU_OPCODE_NEG_L_MASK) != AM_CPU_OPCODE_NEG_L_MATCH,
          "NEG.B's own match does not satisfy NEG.L's own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEG_W_MATCH & AM_CPU_OPCODE_NEG_L_MASK) != AM_CPU_OPCODE_NEG_L_MATCH,
          "NEG.W's own match does not satisfy NEG.L's own mask/match pair");
    CHECK((0x44C0u & AM_CPU_OPCODE_NEG_L_MASK) != AM_CPU_OPCODE_NEG_L_MATCH,
          "MOVE <ea>,CCR's own size=11 slot in this same opcode row does not collide with NEG.L");
    CHECK((AM_CPU_OPCODE_CLR_L_MATCH & AM_CPU_OPCODE_NEG_L_MASK) != AM_CPU_OPCODE_NEG_L_MATCH,
          "CLR.L's own opcode (different top nibble bits) does not collide with NEG.L");
    CHECK((AM_CPU_OPCODE_NOT_L_MATCH & AM_CPU_OPCODE_NEG_L_MASK) != AM_CPU_OPCODE_NEG_L_MATCH,
          "NOT.L's own opcode (different top nibble bits) does not collide with NEG.L");
}

static void test_neg_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_neg_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000080u, neg_l_opcode(4));
    am_memory_write16(&memory2, 0x00000080u, neg_l_opcode(4));
    cpu1.pc = cpu2.pc = 0x00000080u;
    cpu1.d[4] = cpu2.d[4] = 0x00000042u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* NEG.B Dn / NEG.W Dn                                               */
/* ---------------------------------------------------------------- */

static void test_neg_b_basic_and_boundaries(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_b_basic_and_boundaries\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, neg_b_opcode(3));
    cpu.pc = 0x00000090u;
    cpu.d[3] = 0xAABBCC80u; /* low byte 0x80: the most-negative byte value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0x000000FFu) == 0x00000080u, "0x80 negates to itself (byte width)");
    CHECK((cpu.d[3] & 0xFFFFFF00u) == 0xAABBCC00u, "the upper 24 bits are preserved unchanged");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: byte overflow at 0x80");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
    CHECK(cpu.pc == 0x00000092u, "pc advances by exactly 2; NEG.B Dn has no extension words");
}

static void test_neg_w_basic_and_boundaries(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_w_basic_and_boundaries\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, neg_w_opcode(3));
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0xAABB8000u; /* low word 0x8000: the most-negative word value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0x0000FFFFu) == 0x00008000u, "0x8000 negates to itself (word width)");
    CHECK((cpu.d[3] & 0xFFFF0000u) == 0xAABB0000u, "the upper 16 bits are preserved unchanged");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: word overflow at 0x8000");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
    CHECK(cpu.pc == 0x000000A2u, "pc advances by exactly 2; NEG.W Dn has no extension words");
}

static void test_neg_b_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_neg_b_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    CHECK((AM_CPU_OPCODE_NEG_W_MATCH & AM_CPU_OPCODE_NEG_B_MASK) != AM_CPU_OPCODE_NEG_B_MATCH,
          "NEG.W's own match does not satisfy NEG.B's own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEG_L_MATCH & AM_CPU_OPCODE_NEG_B_MASK) != AM_CPU_OPCODE_NEG_B_MATCH,
          "NEG.L's own match does not satisfy NEG.B's own mask/match pair");
}

/* ---------------------------------------------------------------- */
/* NEG.L (An) / (An)+ / -(An) / (d16,An) / (d8,An,Xn) / (xxx).W /    */
/* (xxx).L                                                            */
/* ---------------------------------------------------------------- */

static void test_neg_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, neg_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000005u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NEG.L (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFFFFBu, "the memory long word is negated (0 - 5)");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_neg_l_ai_most_negative_value_sets_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_ai_most_negative_value_sets_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, neg_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x80000000u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0x80000000u, "0x80000000 wraps back to itself through memory too");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set through the memory-form path too");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C through the memory-form path too");
}

static void test_neg_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_neg_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, neg_l_ai_opcode(0u));
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails before any write is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_neg_l_pi_negates_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_pi_negates_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, neg_l_pi_opcode(1u));
    am_memory_write32(&memory, 0x00000200u, 0x00000064u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 written back");
    CHECK(cpu.a[1] == 0x00000204u, "A1 postincremented by 4 (long width)");
}

static void test_neg_l_pd_predecrements_and_negates(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_pd_predecrements_and_negates\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, neg_l_pd_opcode(1u));
    am_memory_write32(&memory, 0x00000200u, 0x00000064u);
    cpu.pc = 0x000001A0u;
    cpu.a[1] = 0x00000204u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 written back at the predecremented address");
    CHECK(cpu.a[1] == 0x00000200u, "A1 predecremented by 4 (long width) before the access");
}

static void test_neg_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, neg_l_di_opcode(2u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u); /* displacement +16 */
    am_memory_write32(&memory, 0x00000210u, 0x00000064u);
    cpu.pc = 0x000001B0u;
    cpu.a[2] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000210u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 written back at A2+16");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_neg_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;
    uint16_t ext_word;

    printf("test_neg_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* D3 as index, word-sized, disp8 = 4 */
    ext_word = (uint16_t)((0u << 15) | (3u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000001C0u, neg_l_ix_opcode(2u));
    am_memory_write16(&memory, 0x000001C2u, ext_word);
    am_memory_write32(&memory, 0x00000214u, 0x00000064u);
    cpu.pc = 0x000001C0u;
    cpu.a[2] = 0x00000200u;
    cpu.d[3] = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000214u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 written back at A2+D3+4 == 0x200+0x10+4 == 0x214");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_neg_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, neg_l_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0220u);
    am_memory_write32(&memory, 0x00000220u, 0x00000064u);
    cpu.pc = 0x000001D0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000220u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 written back at the absolute .W address");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_neg_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_neg_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, neg_l_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000230u);
    am_memory_write32(&memory, 0x00000230u, 0x00000064u);
    cpu.pc = 0x000001E0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000230u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 written back at the full 32-bit absolute address");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by 6: opcode word + four address bytes");
}

/* ---------------------------------------------------------------- */
/* NEG.B (An) / NEG.W (An) - economy coverage, mirroring             */
/* test_cpu_not.c's own treatment of the smaller memory-form sizes   */
/* ---------------------------------------------------------------- */

static void test_neg_b_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_neg_b_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, neg_b_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x80u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0x80u, "0x80 negates to itself (byte width) through memory too");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set through the memory-form byte path too");
}

static void test_neg_b_ai_does_not_misdecode_w_l_shapes(void)
{
    printf("test_neg_b_ai_does_not_misdecode_w_l_shapes\n");
    CHECK((AM_CPU_OPCODE_NEG_W_AI_MATCH & AM_CPU_OPCODE_NEG_B_AI_MASK) != AM_CPU_OPCODE_NEG_B_AI_MATCH,
          "NEG.W (An)'s own match does not satisfy NEG.B (An)'s own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEG_L_AI_MATCH & AM_CPU_OPCODE_NEG_B_AI_MASK) != AM_CPU_OPCODE_NEG_B_AI_MATCH,
          "NEG.L (An)'s own match does not satisfy NEG.B (An)'s own mask/match pair");
}

static void test_neg_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_neg_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, neg_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x8000u, "0x8000 negates to itself (word width) through memory too");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set through the memory-form word path too");
}

static void test_neg_w_ai_does_not_misdecode_b_l_shapes(void)
{
    printf("test_neg_w_ai_does_not_misdecode_b_l_shapes\n");
    CHECK((AM_CPU_OPCODE_NEG_B_AI_MATCH & AM_CPU_OPCODE_NEG_W_AI_MASK) != AM_CPU_OPCODE_NEG_W_AI_MATCH,
          "NEG.B (An)'s own match does not satisfy NEG.W (An)'s own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEG_L_AI_MATCH & AM_CPU_OPCODE_NEG_W_AI_MASK) != AM_CPU_OPCODE_NEG_W_AI_MATCH,
          "NEG.L (An)'s own match does not satisfy NEG.W (An)'s own mask/match pair");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic - NEG.B/.W/.L, Dn and all seven "
           "data-alterable memory forms verification (R0290) ===\n");

    test_neg_l_basic();
    test_neg_l_zero_operand_is_value_no_op_but_flags_recomputed();
    test_neg_l_one_sets_borrow_no_overflow();
    test_neg_l_most_negative_value_sets_overflow();
    test_neg_l_ordinary_negative_value_no_overflow();
    test_neg_l_targets_correct_register_only();
    test_neg_l_leaves_system_byte_unaffected();
    test_neg_l_does_not_misdecode_size_variants_or_move_ccr();
    test_neg_l_is_deterministic_across_instances();

    test_neg_b_basic_and_boundaries();
    test_neg_w_basic_and_boundaries();
    test_neg_b_does_not_misdecode_w_l_shapes();

    test_neg_l_ai_basic();
    test_neg_l_ai_most_negative_value_sets_overflow();
    test_neg_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_neg_l_pi_negates_and_postincrements();
    test_neg_l_pd_predecrements_and_negates();
    test_neg_l_di_uses_an_plus_displacement();
    test_neg_l_ix_uses_an_plus_index_plus_disp8();
    test_neg_l_aw_uses_sign_extended_absolute_address();
    test_neg_l_al_uses_full_32_bit_absolute_address();

    test_neg_b_ai_basic();
    test_neg_b_ai_does_not_misdecode_w_l_shapes();
    test_neg_w_ai_basic();
    test_neg_w_ai_does_not_misdecode_b_l_shapes();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
