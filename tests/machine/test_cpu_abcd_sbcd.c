/*
 * test_cpu_abcd_sbcd.c
 *
 * Host-Side Automated Validation for R0293 - CPU ABCD and SBCD,
 * Dy,Dx AND -(Ay),-(Ax). Same tiny dependency-free [PASS]/[FAIL]
 * style as test_cpu_addx_subx.c, following test_cpu_bsr_rts.c's own
 * bundled-pair structure.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * Both mnemonics reuse R0291's own sticky-Z rule and R0292's own
 * X-as-input/full-atomicity predecrement discipline, applied to
 * packed BCD decimal correction instead of binary arithmetic. N is
 * computed from the result's own sign bit and V is unconditionally
 * cleared - this codebase's own documented, deterministic resolution
 * of the Motorola manual's "Undefined" N/V status for these two
 * mnemonics (see AM_CPU_OPCODE_ABCD_MASK's own doc comment in
 * am_cpu.h).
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

static uint16_t abcd_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_ABCD_MATCH | (dx << 9) | dy); }
static uint16_t abcd_pd_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_ABCD_PD_MATCH | (ax << 9) | ay); }
static uint16_t sbcd_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_SBCD_MATCH | (dx << 9) | dy); }
static uint16_t sbcd_pd_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_SBCD_PD_MATCH | (ax << 9) | ay); }

/* ---------------------------------------------------------------- */
/* ABCD Dy,Dx                                                         */
/* ---------------------------------------------------------------- */

static void test_abcd_basic_no_carry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_basic_no_carry\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, abcd_opcode(1, 2));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x15u; /* BCD 15 */
    cpu.d[2] = 0x27u; /* BCD 27 */
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ABCD D2,D1 returns AM_OK");
    CHECK((cpu.d[1] & 0xFFu) == 0x42u, "BCD 15 + 27 == BCD 42 (decimal 15+27=42)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no decimal carry");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_abcd_low_nibble_correction(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_low_nibble_correction\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, abcd_opcode(1, 2));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 0x08u; /* BCD 8 */
    cpu.d[2] = 0x07u; /* BCD 7 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x15u, "BCD 8 + 7 == BCD 15 (decimal 8+7=15, low-nibble correction fires)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: still within a single BCD byte's own range");
}

static void test_abcd_decimal_carry_wraps_and_sets_carry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_decimal_carry_wraps_and_sets_carry\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, abcd_opcode(1, 2));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0x99u; /* BCD 99 */
    cpu.d[2] = 0x01u; /* BCD 1 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x00u, "BCD 99 + 1 wraps to BCD 00 (decimal 99+1=100, mod 100)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u, "C and X are both set: genuine decimal carry");
}

static void test_abcd_x_set_consumes_incoming_extend(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_x_set_consumes_incoming_extend\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, abcd_opcode(1, 2));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0x15u;
    cpu.d[2] = 0x27u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x43u, "BCD 15 + 27 + 1(incoming X) == BCD 43: X is a genuine decimal input");
}

static void test_abcd_zero_result_leaves_z_completely_untouched(void)
{
    am_cpu_t cpu_z_was_set = {0};
    am_cpu_t cpu_z_was_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_abcd_zero_result_leaves_z_completely_untouched\n");
    am_cpu_init(&cpu_z_was_set);
    am_cpu_init(&cpu_z_was_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000050u, abcd_opcode(1, 2));
    am_memory_write16(&memory2, 0x00000050u, abcd_opcode(1, 2));
    cpu_z_was_set.pc = cpu_z_was_clear.pc = 0x00000050u;
    /* BCD 0 + BCD 0 + X=0 == BCD 0: the only true value+flags no-op operand pair */
    cpu_z_was_set.d[1] = cpu_z_was_clear.d[1] = 0x00u;
    cpu_z_was_set.d[2] = cpu_z_was_clear.d[2] = 0x00u;
    cpu_z_was_set.sr = AM_CPU_SR_Z;
    cpu_z_was_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_was_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_was_clear, &memory2);

    CHECK((cpu_z_was_set.sr & AM_CPU_SR_Z) != 0u, "*** STICKY Z: stays SET for a zero result when it started set");
    CHECK((cpu_z_was_clear.sr & AM_CPU_SR_Z) == 0u, "*** STICKY Z: stays CLEAR for a zero result when it started clear");
}

static void test_abcd_nonzero_result_always_clears_z(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_nonzero_result_always_clears_z\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, abcd_opcode(1, 2));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 0x15u;
    cpu.d[2] = 0x27u;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared for a nonzero result, even though it started set");
}

static void test_abcd_v_unconditionally_cleared_and_n_from_result_sign(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_v_unconditionally_cleared_and_n_from_result_sign\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, abcd_opcode(1, 2));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 0x89u; /* BCD 89: any packed-BCD byte with its own top nibble >= 8 has bit7 set */
    cpu.d[2] = 0x00u;
    cpu.sr = AM_CPU_SR_V;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x89u, "BCD 89 + 0 == BCD 89 (value unchanged)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "*** this codebase's own documented resolution: V is unconditionally cleared for the "
          "Motorola manual's architecturally Undefined field, not left untouched or bit-derived");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "*** this codebase's own documented resolution: N is computed from the result's own "
          "sign bit (0x89 has bit 7 set), the same rule every other flag-setting instruction uses");
}

static void test_abcd_does_not_misdecode_sbcd_or_and(void)
{
    printf("test_abcd_does_not_misdecode_sbcd_or_and\n");
    CHECK((AM_CPU_OPCODE_SBCD_MATCH & AM_CPU_OPCODE_ABCD_MASK) != AM_CPU_OPCODE_ABCD_MATCH,
          "SBCD's own opcode (different top nibble) does not collide with ABCD");
    CHECK((AM_CPU_OPCODE_ABCD_PD_MATCH & AM_CPU_OPCODE_ABCD_MASK) != AM_CPU_OPCODE_ABCD_MATCH,
          "ABCD's own predecrement form does not satisfy the Dy,Dx form's own mask/match pair");
    CHECK((AM_CPU_OPCODE_AND_B_DN_DN_MATCH & AM_CPU_OPCODE_ABCD_MASK) != AM_CPU_OPCODE_ABCD_MATCH,
          "AND.B Dn,Dn's own opcode does not collide with ABCD");
    CHECK((AM_CPU_OPCODE_AND_B_DN_PD_MATCH & AM_CPU_OPCODE_ABCD_PD_MASK) != AM_CPU_OPCODE_ABCD_PD_MATCH,
          "*** the load-bearing check: AND.B Dn,-(An)'s own real memory-destination opcode "
          "(0xC120) does not collide with ABCD's own predecrement form (0xC108) - confirming "
          "the bit-3 R/M position was derived correctly, mirroring R0292's own ADDX/ADD check");
}

static void test_abcd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_abcd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000080u, abcd_opcode(1, 2));
    am_memory_write16(&memory2, 0x00000080u, abcd_opcode(1, 2));
    cpu1.pc = cpu2.pc = 0x00000080u;
    cpu1.d[1] = cpu2.d[1] = 0x15u;
    cpu1.d[2] = cpu2.d[2] = 0x27u;
    cpu1.sr = cpu2.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* ABCD -(Ay),-(Ax)                                                   */
/* ---------------------------------------------------------------- */

static void test_abcd_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_abcd_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, abcd_pd_opcode(1u, 2u));
    am_memory_write8(&memory, 0x00000200u, 0x27u); /* source */
    am_memory_write8(&memory, 0x00000300u, 0x15u); /* destination */
    cpu.pc = 0x00000090u;
    cpu.a[2] = 0x00000201u;
    cpu.a[1] = 0x00000301u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ABCD -(A2),-(A1) returns AM_OK");
    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0x42u, "BCD 15 + 27 == BCD 42 written back at the predecremented destination address");
    CHECK(cpu.a[2] == 0x00000200u && cpu.a[1] == 0x00000300u, "both address registers predecremented by 1 (byte width)");
    CHECK(cpu.pc == 0x00000092u, "pc advances by exactly 2; predecrement has no extension word");
}

static void test_abcd_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_abcd_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, abcd_pd_opcode(1u, 2u));
    am_memory_write8(&memory, 0x00000200u, 0x27u);
    cpu.pc = 0x000000A0u;
    cpu.a[2] = 0x00000201u; /* Ay: valid source */
    cpu.a[1] = 0x00000000u; /* Ax-1 underflows and wraps - the injected fault's target (R0355) */
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails after a successful source read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - Ay is NOT committed ahead of the destination "
          "read's own possible failure, the same full-atomicity discipline R0292 established");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* SBCD Dy,Dx                                                         */
/* ---------------------------------------------------------------- */

static void test_sbcd_basic_no_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sbcd_basic_no_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, sbcd_opcode(1, 2));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 0x42u; /* BCD 42 */
    cpu.d[2] = 0x27u; /* BCD 27 */
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SBCD D2,D1 returns AM_OK");
    CHECK((cpu.d[1] & 0xFFu) == 0x15u, "BCD 42 - 27 == BCD 15 (decimal 42-27=15)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no decimal borrow");
}

static void test_sbcd_low_nibble_borrow_correction(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sbcd_low_nibble_borrow_correction\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, sbcd_opcode(1, 2));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 0x20u; /* BCD 20 */
    cpu.d[2] = 0x01u; /* BCD 1 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x19u, "BCD 20 - 1 == BCD 19 (decimal 20-1=19, low-nibble borrow fires)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no overall decimal borrow");
}

static void test_sbcd_decimal_borrow_wraps_and_sets_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sbcd_decimal_borrow_wraps_and_sets_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, sbcd_opcode(1, 2));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 0x10u; /* BCD 10 */
    cpu.d[2] = 0x11u; /* BCD 11 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x99u, "BCD 10 - 11 wraps to BCD 99 (decimal 10-11=-1, mod 100)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u, "C and X are both set: genuine decimal borrow");
}

static void test_sbcd_x_set_consumes_incoming_extend(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sbcd_x_set_consumes_incoming_extend\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, sbcd_opcode(1, 2));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 0x42u;
    cpu.d[2] = 0x27u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x14u, "BCD 42 - 27 - 1(incoming X) == BCD 14: X is a genuine decimal input");
}

static void test_sbcd_zero_result_leaves_z_completely_untouched(void)
{
    am_cpu_t cpu_z_was_set = {0};
    am_cpu_t cpu_z_was_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_sbcd_zero_result_leaves_z_completely_untouched\n");
    am_cpu_init(&cpu_z_was_set);
    am_cpu_init(&cpu_z_was_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x000000F0u, sbcd_opcode(1, 2));
    am_memory_write16(&memory2, 0x000000F0u, sbcd_opcode(1, 2));
    cpu_z_was_set.pc = cpu_z_was_clear.pc = 0x000000F0u;
    cpu_z_was_set.d[1] = cpu_z_was_clear.d[1] = 0x15u;
    cpu_z_was_set.d[2] = cpu_z_was_clear.d[2] = 0x15u;
    cpu_z_was_set.sr = AM_CPU_SR_Z;
    cpu_z_was_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_was_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_was_clear, &memory2);

    CHECK((cpu_z_was_set.sr & AM_CPU_SR_Z) != 0u, "*** STICKY Z: stays SET for a zero result when it started set");
    CHECK((cpu_z_was_clear.sr & AM_CPU_SR_Z) == 0u, "*** STICKY Z: stays CLEAR for a zero result when it started clear");
}

static void test_sbcd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sbcd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, sbcd_opcode(3, 1));
    cpu.pc = 0x00000100u;
    cpu.d[0] = 0xDEAD0000u;
    cpu.d[1] = 0x05u;
    cpu.d[2] = 0xDEAD0002u;
    cpu.d[3] = 0x20u;
    cpu.d[4] = 0xDEAD0004u;
    cpu.a[0] = 0xBEEF0000u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 0x15u, "D3 (destination) becomes BCD 20 - 5 = BCD 15");
    CHECK((cpu.d[1] & 0xFFu) == 0x05u, "D1 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[2] == 0xDEAD0002u && cpu.d[4] == 0xDEAD0004u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u, "A0 is unchanged");
}

static void test_sbcd_does_not_misdecode_abcd(void)
{
    printf("test_sbcd_does_not_misdecode_abcd\n");
    CHECK((AM_CPU_OPCODE_ABCD_MATCH & AM_CPU_OPCODE_SBCD_MASK) != AM_CPU_OPCODE_SBCD_MATCH,
          "ABCD's own opcode (different top nibble) does not collide with SBCD");
    CHECK((AM_CPU_OPCODE_OR_B_DN_DN_MATCH & AM_CPU_OPCODE_SBCD_MASK) != AM_CPU_OPCODE_SBCD_MATCH,
          "OR.B Dn,Dn's own opcode does not collide with SBCD");
}

/* ---------------------------------------------------------------- */
/* SBCD -(Ay),-(Ax)                                                   */
/* ---------------------------------------------------------------- */

static void test_sbcd_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_sbcd_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, sbcd_pd_opcode(1u, 2u));
    am_memory_write8(&memory, 0x00000200u, 0x05u);  /* source */
    am_memory_write8(&memory, 0x00000300u, 0x20u);  /* destination */
    cpu.pc = 0x00000110u;
    cpu.a[2] = 0x00000201u;
    cpu.a[1] = 0x00000301u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0x15u, "BCD 20 - 5 == BCD 15 written back at the predecremented destination address");
    CHECK(cpu.a[2] == 0x00000200u && cpu.a[1] == 0x00000300u, "both address registers predecremented by 1 (byte width)");
}

static void test_sbcd_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_sbcd_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, sbcd_pd_opcode(1u, 2u));
    cpu.pc = 0x00000120u;
    cpu.a[2] = 0x00000000u; /* Ay-1 underflows and wraps - the injected fault's target (R0355) */
    cpu.a[1] = 0x00000301u;
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails before any register or memory mutation is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged - neither Ay nor Ax was committed");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}


/* ---------------------------------------------------------------- */
/* R0370: the decimal correction, and the same-register predecrement */
/*                                                                   */
/* Two independent defects, both found by instruments this project   */
/* did not write, and neither visible to a test written by the same  */
/* hand as the code.                                                 */
/* ---------------------------------------------------------------- */

static void test_abcd_valid_bcd_is_plain_decimal_arithmetic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned a_tens, a_ones, b_tens, b_ones;
    int failures = 0;

    printf("test_abcd_valid_bcd_is_plain_decimal_arithmetic\n");

    /* The whole DEFINED domain, exhaustively: every valid-BCD operand
     * pair. This is the manual's own definition of ABCD - Source(10) +
     * Destination(10) + X - and nothing about the undefined domain may
     * be allowed to disturb it. */
    for (a_tens = 0; a_tens <= 9u; a_tens++) {
    for (a_ones = 0; a_ones <= 9u; a_ones++) {
    for (b_tens = 0; b_tens <= 9u; b_tens++) {
    for (b_ones = 0; b_ones <= 9u; b_ones++) {
        unsigned a = (a_tens << 4) | a_ones;
        unsigned b = (b_tens << 4) | b_ones;
        unsigned sum = (a_tens * 10u + a_ones) + (b_tens * 10u + b_ones);
        unsigned expect = (((sum / 10u) % 10u) << 4) | (sum % 10u);
        unsigned expect_c = (sum > 99u) ? 1u : 0u;

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, 0xC300u); /* ABCD D0,D1 */
        cpu.pc = 0x00000010u;
        cpu.d[0] = (uint32_t)b;
        cpu.d[1] = (uint32_t)a;
        if (am_cpu_execute_instruction(&cpu, &memory) != AM_OK) { failures++; continue; }
        if ((cpu.d[1] & 0xFFu) != expect) { failures++; }
        if (((cpu.sr & AM_CPU_SR_C) ? 1u : 0u) != expect_c) { failures++; }
    }}}}
    CHECK(failures == 0,
          "all 10,000 valid-BCD ABCD pairs reproduce plain decimal arithmetic");
}

static void test_abcd_low_digit_correction_can_carry_twice(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_abcd_low_digit_correction_can_carry_twice\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, 0xC300u); /* ABCD D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0x0Fu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ABCD $0F,$0F executes");
    /* $F + $F is 30; the +6 correction makes 36, which carries TWO into
     * the high digit. The pre-R0370 algorithm subtracted 10 exactly once
     * and then masked, producing $14. */
    CHECK((cpu.d[1] & 0xFFu) == 0x24u,
          "the low-digit correction carries twice: $24, not the single-subtract $14");
}

static void test_abcd_predecrement_same_register_decrements_twice(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0u;

    printf("test_abcd_predecrement_same_register_decrements_twice\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ABCD -(A3),-(A3): source at A3-1, destination at A3-2. */
    am_memory_write16(&memory, 0x00000010u, 0xC70Bu);
    am_memory_write8(&memory, 0x000001FFu, 0x01u); /* the source byte, at A3-1 */
    am_memory_write8(&memory, 0x000001FEu, 0x02u); /* the destination byte, at A3-2 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ABCD -(A3),-(A3) executes");
    CHECK(cpu.a[3] == 0x000001FEu,
          "A3 was predecremented TWICE - once per operand - ending at $1FE");
    CHECK(am_memory_read8(&memory, 0x000001FEu, &byte) == AM_OK, "destination readable");
    CHECK(byte == 0x03u,
          "the result was written at A3-2 and is $02 + $01: the two operands "
          "are DIFFERENT bytes, not the same one read twice");
}

static void test_sbcd_predecrement_same_register_decrements_twice(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0u;

    printf("test_sbcd_predecrement_same_register_decrements_twice\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, 0x870Bu); /* SBCD -(A3),-(A3) */
    am_memory_write8(&memory, 0x000001FFu, 0x01u); /* source */
    am_memory_write8(&memory, 0x000001FEu, 0x05u); /* destination */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SBCD -(A3),-(A3) executes");
    CHECK(cpu.a[3] == 0x000001FEu, "A3 predecremented twice, ending at $1FE");
    CHECK(am_memory_read8(&memory, 0x000001FEu, &byte) == AM_OK, "destination readable");
    CHECK(byte == 0x04u, "$05 - $01 = $04, computed from two distinct bytes");
}

static void test_sbcd_valid_bcd_is_plain_decimal_arithmetic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned a_tens, a_ones, b_tens, b_ones;
    int failures = 0;

    printf("test_sbcd_valid_bcd_is_plain_decimal_arithmetic\n");
    for (a_tens = 0; a_tens <= 9u; a_tens++) {
    for (a_ones = 0; a_ones <= 9u; a_ones++) {
    for (b_tens = 0; b_tens <= 9u; b_tens++) {
    for (b_ones = 0; b_ones <= 9u; b_ones++) {
        unsigned a = (a_tens << 4) | a_ones;
        unsigned b = (b_tens << 4) | b_ones;
        int diff = (int)(a_tens * 10u + a_ones) - (int)(b_tens * 10u + b_ones);
        unsigned wrapped = (unsigned)((diff % 100 + 100) % 100);
        unsigned expect = ((wrapped / 10u) << 4) | (wrapped % 10u);
        unsigned expect_c = (diff < 0) ? 1u : 0u;

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, 0x8300u); /* SBCD D0,D1 */
        cpu.pc = 0x00000010u;
        cpu.d[0] = (uint32_t)b;
        cpu.d[1] = (uint32_t)a;
        if (am_cpu_execute_instruction(&cpu, &memory) != AM_OK) { failures++; continue; }
        if ((cpu.d[1] & 0xFFu) != expect) { failures++; }
        if (((cpu.sr & AM_CPU_SR_C) ? 1u : 0u) != expect_c) { failures++; }
    }}}}
    CHECK(failures == 0,
          "all 10,000 valid-BCD SBCD pairs reproduce plain decimal arithmetic");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic - ABCD and SBCD, "
           "Dy,Dx and -(Ay),-(Ax) verification (R0293) ===\n");

    test_abcd_valid_bcd_is_plain_decimal_arithmetic();
    test_sbcd_valid_bcd_is_plain_decimal_arithmetic();
    test_abcd_low_digit_correction_can_carry_twice();
    test_abcd_predecrement_same_register_decrements_twice();
    test_sbcd_predecrement_same_register_decrements_twice();
    test_abcd_basic_no_carry();
    test_abcd_low_nibble_correction();
    test_abcd_decimal_carry_wraps_and_sets_carry();
    test_abcd_x_set_consumes_incoming_extend();
    test_abcd_zero_result_leaves_z_completely_untouched();
    test_abcd_nonzero_result_always_clears_z();
    test_abcd_v_unconditionally_cleared_and_n_from_result_sign();
    test_abcd_does_not_misdecode_sbcd_or_and();
    test_abcd_is_deterministic_across_instances();

    test_abcd_pd_basic();
    test_abcd_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged();

    test_sbcd_basic_no_borrow();
    test_sbcd_low_nibble_borrow_correction();
    test_sbcd_decimal_borrow_wraps_and_sets_borrow();
    test_sbcd_x_set_consumes_incoming_extend();
    test_sbcd_zero_result_leaves_z_completely_untouched();
    test_sbcd_targets_correct_registers_only();
    test_sbcd_does_not_misdecode_abcd();

    test_sbcd_pd_basic();
    test_sbcd_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
