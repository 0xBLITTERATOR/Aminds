/*
 * test_cpu_chk.c
 *
 * Host-Side Automated Validation for R0298 (CHK.W Dy,Dx) and R0299
 * (CHK.W <ea>,Dx - the remaining ten source addressing forms). Same
 * tiny dependency-free [PASS]/[FAIL] style as test_cpu_trapv.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * CHK reuses am_cpu_raise_exception (vector 6) exactly like TRAP's/
 * TRAPV's own already-established pattern when it actually traps. N
 * is written only in the two trapping cases (per the Motorola
 * manual's own defined rule); the no-trap path touches nothing beyond
 * pc, and Z/V/C are never touched in ANY case - this codebase's own
 * documented resolution of the manual's "Undefined" status. R0299's
 * own memory forms reuse the identical bounds-check-and-trap core
 * (chk_check_bounds) - only the source operand's own addressing-mode
 * computation differs - so full depth (in-bounds, both trap cases,
 * fallible read) is exercised via (An) alone; the remaining nine
 * forms each get one basic correctness test confirming their own
 * addressing math, mirroring this codebase's own established economy
 * for large memory-form batches.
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

static uint16_t chk_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_MATCH | (dx << 9) | dy); }
static uint16_t chk_w_ai_opcode(unsigned dx, unsigned an) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_AI_MATCH | (dx << 9) | an); }
static uint16_t chk_w_pi_opcode(unsigned dx, unsigned an) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_PI_MATCH | (dx << 9) | an); }
static uint16_t chk_w_pd_opcode(unsigned dx, unsigned an) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_PD_MATCH | (dx << 9) | an); }
static uint16_t chk_w_di_opcode(unsigned dx, unsigned an) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_DI_MATCH | (dx << 9) | an); }
static uint16_t chk_w_ix_opcode(unsigned dx, unsigned an) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_IX_MATCH | (dx << 9) | an); }
static uint16_t chk_w_aw_opcode(unsigned dx) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_AW_MATCH | (dx << 9)); }
static uint16_t chk_w_al_opcode(unsigned dx) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_AL_MATCH | (dx << 9)); }
static uint16_t chk_w_pcdi_opcode(unsigned dx) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_PCDI_MATCH | (dx << 9)); }
static uint16_t chk_w_pcix_opcode(unsigned dx) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_PCIX_MATCH | (dx << 9)); }
static uint16_t chk_w_imm_opcode(unsigned dx) { return (uint16_t)(AM_CPU_OPCODE_CHK_W_IMM_MATCH | (dx << 9)); }

static void test_chk_in_bounds_is_genuine_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    am_cpu_t before;

    printf("test_chk_in_bounds_is_genuine_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, chk_w_opcode(1, 2));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 5u;  /* value */
    cpu.d[2] = 10u; /* bound */
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C); /* poisoned */
    cpu.usp = 0x00000300u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK D2,D1 (in bounds) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc simply advances by 2");
    CHECK(cpu.usp == before.usp, "*** the stack pointer is completely untouched - no exception frame is ever written when in bounds");
    CHECK(cpu.sr == before.sr, "*** N/Z/V/C are all left completely untouched (not cleared, not recomputed) when in bounds");
}

static void test_chk_exactly_zero_is_in_bounds(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_exactly_zero_is_in_bounds\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, chk_w_opcode(1, 2));
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0u; /* exactly zero: the lower bound is inclusive */
    cpu.d[2] = 10u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK with value==0 does not trap");
    CHECK(cpu.pc == 0x00000112u, "pc simply advances by 2");
    CHECK(cpu.usp == 0x00000300u, "no exception frame written");
}

static void test_chk_exactly_at_bound_is_in_bounds(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_exactly_at_bound_is_in_bounds\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, chk_w_opcode(1, 2));
    cpu.pc = 0x00000120u;
    cpu.d[1] = 10u; /* exactly equal to the bound: the upper bound is inclusive */
    cpu.d[2] = 10u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK with value==bound does not trap");
    CHECK(cpu.pc == 0x00000122u, "pc simply advances by 2");
    CHECK(cpu.usp == 0x00000300u, "no exception frame written");
}

static void test_chk_negative_value_traps_with_n_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t pushed_sr;
    uint32_t pushed_pc;

    printf("test_chk_negative_value_traps_with_n_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, chk_w_opcode(1, 2));
    am_memory_write32(&memory, 6u * 4u, 0x00000360u); /* vector 6's own handler address */
    cpu.pc = 0x00000130u;
    cpu.d[1] = (uint32_t)(int32_t)(int16_t)(-5); /* value: -5, below zero */
    cpu.d[2] = 10u; /* bound */
    cpu.sr = 0u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK with a negative value returns AM_OK (the trap itself completes normally)");
    CHECK(cpu.pc == 0x00000360u, "pc is loaded from vector 6's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "*** N is SET: value < 0");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor mode is entered, the same as every other exception");
    am_memory_read16(&memory, 0x000002FAu, &pushed_sr);
    am_memory_read32(&memory, 0x000002FCu, &pushed_pc);
    CHECK(pushed_pc == 0x00000132u,
          "the pushed pc is the address of the NEXT instruction, matching TRAP's/TRAPV's own convention");
    CHECK((pushed_sr & AM_CPU_SR_N) != 0u, "the pushed (pre-handler) sr already shows N set");
}

static void test_chk_value_exceeds_bound_traps_with_n_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_value_exceeds_bound_traps_with_n_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, chk_w_opcode(1, 2));
    am_memory_write32(&memory, 6u * 4u, 0x00000360u);
    cpu.pc = 0x00000140u;
    cpu.d[1] = 20u; /* value: 20, exceeds the bound */
    cpu.d[2] = 10u; /* bound */
    cpu.sr = AM_CPU_SR_N; /* deliberately poisoned set beforehand */
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000360u, "pc is loaded from vector 6's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "*** N is CLEARED: value > bound, even though it started poisoned set");
}

static void test_chk_x_never_affected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_chk_x_never_affected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, chk_w_opcode(1, 2));
    am_memory_write32(&memory, 6u * 4u, 0x00000360u);
    cpu.pc = 0x00000150u;
    cpu.d[1] = (uint32_t)(int32_t)(int16_t)(-1); /* triggers a trap */
    cpu.d[2] = 10u;
    cpu.sr = bit_x;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "*** X stays set even through a genuine trap - never affected by CHK");
}

static void test_chk_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, chk_w_opcode(3, 1));
    cpu.pc = 0x00000160u;
    cpu.d[0] = 0xDEAD0000u;
    cpu.d[1] = 10u; /* bound (source) */
    cpu.d[2] = 0xDEAD0002u;
    cpu.d[3] = 5u; /* value (destination) - in bounds */
    cpu.d[4] = 0xDEAD0004u;
    cpu.a[0] = 0xBEEF0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 5u, "the destination register (value) is completely unchanged - CHK never writes it");
    CHECK(cpu.d[1] == 10u, "the source register (bound) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[2] == 0xDEAD0002u && cpu.d[4] == 0xDEAD0004u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u, "A0 is unchanged");
}

static void test_chk_raise_exception_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_chk_raise_exception_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, chk_w_opcode(1, 2));
    am_memory_write32(&memory, 6u * 4u, 0x00000360u); /* vector 6's own table entry: valid */
    /* the vector read itself succeeds; instead force failure via an ssp too small for the push,
     * the same technique test_cpu_trap.c's own via-dispatch failure test already established */
    cpu.pc = 0x00000170u;
    cpu.d[1] = (uint32_t)(int32_t)(int16_t)(-1); /* triggers a trap */
    cpu.d[2] = 10u;
    cpu.sr = 0u;
    cpu.ssp = 0x00000003u; /* new_ssp underflows; the pc push fails */
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "CHK fails when the underlying push fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "*** cpu state is completely unchanged, INCLUDING sr - the tentative N update handle_chk_w "
          "applies before calling am_cpu_raise_exception is correctly rolled back on failure");
    memfault_reset();
}

static void test_chk_does_not_misdecode_lea(void)
{
    printf("test_chk_does_not_misdecode_lea\n");
    CHECK((AM_CPU_OPCODE_LEA_AI_MATCH & AM_CPU_OPCODE_CHK_W_MASK) != AM_CPU_OPCODE_CHK_W_MATCH,
          "LEA (An)'s own opcode (opmode 111) does not collide with CHK.W Dy,Dx (opmode 110)");
}

static void test_chk_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_chk_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000180u, chk_w_opcode(1, 2));
    am_memory_write16(&memory2, 0x00000180u, chk_w_opcode(1, 2));
    cpu1.pc = cpu2.pc = 0x00000180u;
    cpu1.d[1] = cpu2.d[1] = 5u;
    cpu1.d[2] = cpu2.d[2] = 10u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* CHK.W (An),Dx - full depth, the memory-form template              */
/* ---------------------------------------------------------------- */

static void test_chk_ai_in_bounds_is_genuine_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_ai_in_bounds_is_genuine_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, chk_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u); /* bound */
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 5u; /* value: in bounds */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (A0),D1 (in bounds) returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_chk_ai_negative_value_traps_with_n_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_ai_negative_value_traps_with_n_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, chk_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    am_memory_write32(&memory, 6u * 4u, 0x00000360u);
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = (uint32_t)(int32_t)(int16_t)(-5);
    cpu.sr = 0u;
    cpu.ssp = 0x00000380u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000360u, "pc is loaded from vector 6's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: value < 0, read through memory");
}

static void test_chk_ai_value_exceeds_bound_traps_with_n_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_ai_value_exceeds_bound_traps_with_n_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, chk_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    am_memory_write32(&memory, 6u * 4u, 0x00000360u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 20u; /* exceeds the bound */
    cpu.sr = AM_CPU_SR_N;
    cpu.ssp = 0x00000380u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000360u, "pc is loaded from vector 6's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is cleared: value > bound, even though it started poisoned set");
}

static void test_chk_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_chk_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, chk_w_ai_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* CHK.W - the remaining nine memory/PC-relative/immediate forms:    */
/* one basic correctness test each, confirming addressing math only  */
/* ---------------------------------------------------------------- */

static void test_chk_pi_postincrements_and_computes_correctly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_pi_postincrements_and_computes_correctly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, chk_w_pi_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000302u, "A0 postincremented by 2 (word width)");
    CHECK(cpu.pc == 0x00000242u, "pc advances by exactly 2 - Postincrement has no extension word");
}

static void test_chk_pd_predecrements_and_computes_correctly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_pd_predecrements_and_computes_correctly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, chk_w_pd_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000302u;
    cpu.d[1] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000300u, "A0 predecremented by 2 (word width) before the access");
    CHECK(cpu.pc == 0x00000252u, "pc advances by exactly 2 - Predecrement has no extension word");
}

static void test_chk_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, chk_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000262u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 10u);
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (d16,A0),D1 returns AM_OK: A0+16 holds a valid bound");
    CHECK(cpu.pc == 0x00000264u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_chk_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_chk_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000270u, chk_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000272u, ext_word);
    am_memory_write16(&memory, 0x00000314u, 10u);
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (d8,A0,D2),D1 returns AM_OK: A0+D2+4 == 0x314 holds a valid bound");
    CHECK(cpu.pc == 0x00000274u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_chk_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, chk_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000282u, 0x0320u);
    am_memory_write16(&memory, 0x00000320u, 10u);
    cpu.pc = 0x00000280u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (xxx).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000284u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_chk_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, chk_w_al_opcode(1u));
    am_memory_write32(&memory, 0x00000292u, 0x00000330u);
    am_memory_write16(&memory, 0x00000330u, 10u);
    cpu.pc = 0x00000290u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (xxx).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000296u, "pc advances by 6: opcode word + four address bytes");
}

static void test_chk_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, chk_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x000002A2u, 0x0010u); /* base = pc+2 = 0x2A2; +16 = 0x2B2 */
    am_memory_write16(&memory, 0x000002B2u, 10u);
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (d16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x000002A4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_chk_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_chk_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000002B0u, chk_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000002B2u, ext_word); /* base = pc+2 = 0x2B2; +D2+4 */
    am_memory_write16(&memory, 0x000002C6u, 10u); /* 0x2B2 + 0x10 + 4 == 0x2C6 */
    cpu.pc = 0x000002B0u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK (d8,PC,D2),D1 returns AM_OK");
    CHECK(cpu.pc == 0x000002B4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_chk_imm_reads_the_bound_directly_from_the_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_imm_reads_the_bound_directly_from_the_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, chk_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000002C2u, 10u); /* the bound is the immediate value itself */
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CHK #10,D1 (in bounds) returns AM_OK");
    CHECK(cpu.pc == 0x000002C4u, "pc advances by 4: opcode word + one immediate extension word");
}

static void test_chk_imm_traps_when_value_exceeds_the_immediate_bound(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_chk_imm_traps_when_value_exceeds_the_immediate_bound\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, chk_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000002D2u, 10u);
    am_memory_write32(&memory, 6u * 4u, 0x00000360u);
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 20u; /* exceeds the immediate bound */
    cpu.sr = 0u;
    cpu.ssp = 0x00000380u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000360u, "CHK #10,D1 (out of bounds) traps to vector 6's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is cleared: value > the immediate bound");
}

int main(void)
{
    printf("=== Aminds CPU CHK.W Dy,Dx and <ea>,Dx verification (R0298/R0299) ===\n");

    test_chk_in_bounds_is_genuine_no_op();
    test_chk_exactly_zero_is_in_bounds();
    test_chk_exactly_at_bound_is_in_bounds();
    test_chk_negative_value_traps_with_n_set();
    test_chk_value_exceeds_bound_traps_with_n_clear();
    test_chk_x_never_affected();
    test_chk_targets_correct_registers_only();
    test_chk_raise_exception_failure_leaves_cpu_completely_unchanged();
    test_chk_does_not_misdecode_lea();
    test_chk_is_deterministic_across_instances();

    test_chk_ai_in_bounds_is_genuine_no_op();
    test_chk_ai_negative_value_traps_with_n_set();
    test_chk_ai_value_exceeds_bound_traps_with_n_clear();
    test_chk_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();

    test_chk_pi_postincrements_and_computes_correctly();
    test_chk_pd_predecrements_and_computes_correctly();
    test_chk_di_uses_an_plus_displacement();
    test_chk_ix_uses_an_plus_index_plus_disp8();
    test_chk_aw_uses_sign_extended_absolute_address();
    test_chk_al_uses_full_32_bit_absolute_address();
    test_chk_pcdi_uses_extension_word_address_as_base();
    test_chk_pcix_uses_extension_word_address_as_base();
    test_chk_imm_reads_the_bound_directly_from_the_extension_word();
    test_chk_imm_traps_when_value_exceeds_the_immediate_bound();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
