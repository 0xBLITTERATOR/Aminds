/*
 * test_cpu_addx_subx.c
 *
 * Host-Side Automated Validation for R0292 - CPU ADDX.B/.W/.L and
 * SUBX.B/.W/.L, Dy,Dx AND -(Ay),-(Ax). Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_negx.c, following
 * test_cpu_bsr_rts.c's own bundled-pair structure.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * Both mnemonics reuse R0291's own extend-arithmetic mechanism: X is
 * consumed as a genuine computational input, and Z is sticky (cleared
 * on nonzero, left untouched on zero). The predecrement forms commit
 * BOTH address registers only after every fallible step succeeds.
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

static uint16_t addx_b_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_ADDX_B_MATCH | (dx << 9) | dy); }
static uint16_t addx_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_ADDX_W_MATCH | (dx << 9) | dy); }
static uint16_t addx_l_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_ADDX_L_MATCH | (dx << 9) | dy); }
static uint16_t addx_l_pd_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_ADDX_L_PD_MATCH | (ax << 9) | ay); }
static uint16_t addx_b_pd_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_ADDX_B_PD_MATCH | (ax << 9) | ay); }

static uint16_t subx_b_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_SUBX_B_MATCH | (dx << 9) | dy); }
static uint16_t subx_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_SUBX_W_MATCH | (dx << 9) | dy); }
static uint16_t subx_l_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_SUBX_L_MATCH | (dx << 9) | dy); }
static uint16_t subx_l_pd_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_SUBX_L_PD_MATCH | (ax << 9) | ay); }

/* ---------------------------------------------------------------- */
/* ADDX.L Dy,Dx                                                       */
/* ---------------------------------------------------------------- */

static void test_addx_l_basic_x_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_l_basic_x_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, addx_l_opcode(1, 2));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    cpu.d[2] = 20u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDX.L D2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "10 + 20 + 0(X) == 30");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no carry");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_addx_l_x_set_consumes_incoming_extend(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_l_x_set_consumes_incoming_extend\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, addx_l_opcode(1, 2));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 10u;
    cpu.d[2] = 20u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 31u, "10 + 20 + 1(incoming X) == 31: X is a genuine input");
}

static void test_addx_l_carry_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_l_carry_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, addx_l_opcode(1, 2));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[2] = 1u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFFFFFF + 1 wraps to 0");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u, "C and X are both set: genuine carry out");
}

static void test_addx_l_zero_plus_zero_plus_x_set_still_carries(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_l_zero_plus_zero_plus_x_set_still_carries\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, addx_l_opcode(1, 2));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[2] = 0u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFFFFFF + 0 + 1(X) wraps to 0");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: the incoming X alone can trigger a carry");
}

static void test_addx_l_zero_result_leaves_z_completely_untouched(void)
{
    am_cpu_t cpu_z_was_set = {0};
    am_cpu_t cpu_z_was_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_addx_l_zero_result_leaves_z_completely_untouched\n");
    am_cpu_init(&cpu_z_was_set);
    am_cpu_init(&cpu_z_was_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000050u, addx_l_opcode(1, 2));
    am_memory_write16(&memory2, 0x00000050u, addx_l_opcode(1, 2));
    cpu_z_was_set.pc = cpu_z_was_clear.pc = 0x00000050u;
    /* 0 + 0 + 0 == 0: the only true value+flags no-op operand pair */
    cpu_z_was_set.d[1] = cpu_z_was_clear.d[1] = 0u;
    cpu_z_was_set.d[2] = cpu_z_was_clear.d[2] = 0u;
    cpu_z_was_set.sr = AM_CPU_SR_Z;
    cpu_z_was_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_was_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_was_clear, &memory2);

    CHECK((cpu_z_was_set.sr & AM_CPU_SR_Z) != 0u, "*** STICKY Z: stays SET for a zero result when it started set");
    CHECK((cpu_z_was_clear.sr & AM_CPU_SR_Z) == 0u, "*** STICKY Z: stays CLEAR for a zero result when it started clear");
}

static void test_addx_l_nonzero_result_always_clears_z(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_l_nonzero_result_always_clears_z\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, addx_l_opcode(1, 2));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 5u;
    cpu.d[2] = 3u;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared for a nonzero result, even though it started set");
}

static void test_addx_l_overflow_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_l_overflow_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, addx_l_opcode(1, 2));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 0x7FFFFFFFu;
    cpu.d[2] = 1u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 == 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: two positive operands producing a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out at this boundary");
}

static void test_addx_l_does_not_misdecode_size_or_subx(void)
{
    printf("test_addx_l_does_not_misdecode_size_or_subx\n");
    CHECK((AM_CPU_OPCODE_ADDX_B_MATCH & AM_CPU_OPCODE_ADDX_L_MASK) != AM_CPU_OPCODE_ADDX_L_MATCH,
          "ADDX.B's own match does not satisfy ADDX.L's own mask/match pair");
    CHECK((AM_CPU_OPCODE_ADDX_L_PD_MATCH & AM_CPU_OPCODE_ADDX_L_MASK) != AM_CPU_OPCODE_ADDX_L_MATCH,
          "ADDX.L's own predecrement form does not satisfy the Dn,Dn form's own mask/match pair");
    CHECK((AM_CPU_OPCODE_SUBX_L_MATCH & AM_CPU_OPCODE_ADDX_L_MASK) != AM_CPU_OPCODE_ADDX_L_MATCH,
          "SUBX.L's own opcode (different top nibble) does not collide with ADDX.L");
    CHECK((AM_CPU_OPCODE_ADD_L_DN_DN_MATCH & AM_CPU_OPCODE_ADDX_L_MASK) != AM_CPU_OPCODE_ADDX_L_MATCH,
          "ADD.L Dn,Dn's own opcode does not collide with ADDX.L");
    CHECK((AM_CPU_OPCODE_ADD_B_DN_PD_MATCH & AM_CPU_OPCODE_ADDX_B_PD_MASK) != AM_CPU_OPCODE_ADDX_B_PD_MATCH,
          "*** the load-bearing check: ADD.B Dn,-(An)'s own real memory-destination opcode "
          "(0xD120) does not collide with ADDX.B's own predecrement form (0xD108) - confirming "
          "the bit-3 R/M position was derived correctly");
}

static void test_addx_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_addx_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000080u, addx_l_opcode(1, 2));
    am_memory_write16(&memory2, 0x00000080u, addx_l_opcode(1, 2));
    cpu1.pc = cpu2.pc = 0x00000080u;
    cpu1.d[1] = cpu2.d[1] = 10u;
    cpu1.d[2] = cpu2.d[2] = 20u;
    cpu1.sr = cpu2.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* ADDX.B / ADDX.W Dy,Dx                                              */
/* ---------------------------------------------------------------- */

static void test_addx_b_preserves_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_b_preserves_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, addx_b_opcode(1, 2));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 0xAABBCC05u;
    cpu.d[2] = 0x11223303u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x09u, "5 + 3 + 1(X) == 9 (byte width)");
    CHECK((cpu.d[1] & 0xFFFFFF00u) == 0xAABBCC00u, "the upper 24 bits of Dx are preserved");
}

static void test_addx_w_preserves_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_w_preserves_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, addx_w_opcode(1, 2));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 0xAABB0005u;
    cpu.d[2] = 0x11220003u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0009u, "5 + 3 + 1(X) == 9 (word width)");
    CHECK((cpu.d[1] & 0xFFFF0000u) == 0xAABB0000u, "the upper 16 bits of Dx are preserved");
}

/* ---------------------------------------------------------------- */
/* ADDX.L -(Ay),-(Ax)                                                 */
/* ---------------------------------------------------------------- */

static void test_addx_l_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addx_l_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, addx_l_pd_opcode(1u, 2u));
    am_memory_write32(&memory, 0x00000200u, 20u); /* source, at Ay-4 */
    am_memory_write32(&memory, 0x00000300u, 10u); /* destination, at Ax-4 */
    cpu.pc = 0x000000B0u;
    cpu.a[2] = 0x00000204u; /* Ay */
    cpu.a[1] = 0x00000304u; /* Ax */
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDX.L -(A2),-(A1) returns AM_OK");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 30u, "10 + 20 + 0(X) == 30 written back at the predecremented destination address");
    CHECK(cpu.a[2] == 0x00000200u, "Ay (source) is predecremented by 4");
    CHECK(cpu.a[1] == 0x00000300u, "Ax (destination) is predecremented by 4");
    CHECK(cpu.pc == 0x000000B2u, "pc advances by exactly 2; predecrement has no extension word");
}

static void test_addx_l_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_addx_l_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, addx_l_pd_opcode(1u, 2u));
    cpu.pc = 0x000000C0u;
    cpu.a[2] = 0x00000000u; /* Ay-4 underflows and wraps - the injected fault's target (R0355) */
    cpu.a[1] = 0x00000304u;
    memfault_fail_address(0x00FFFFFCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails before any register or memory mutation is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged - neither Ay nor Ax was committed");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_addx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_addx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, addx_l_pd_opcode(1u, 2u));
    am_memory_write32(&memory, 0x00000200u, 20u);
    cpu.pc = 0x000000D0u;
    cpu.a[2] = 0x00000204u; /* Ay: valid source */
    cpu.a[1] = 0x00000000u; /* Ax-4 underflows and wraps - the injected fault's target (R0355) */
    memfault_fail_address(0x00FFFFFCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails after a successful source read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "*** cpu state is completely unchanged even though the source read already succeeded - "
          "Ay is NOT committed ahead of the destination read's own possible failure, the full-"
          "atomicity discipline deliberately chosen over CMPM's own partial-commit precedent");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_addx_b_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_addx_b_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, addx_b_pd_opcode(1u, 2u));
    am_memory_write8(&memory, 0x00000200u, 20u);
    am_memory_write8(&memory, 0x00000300u, 10u);
    cpu.pc = 0x000000E0u;
    cpu.a[2] = 0x00000201u;
    cpu.a[1] = 0x00000301u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 31u, "10 + 20 + 1(X) == 31 (byte width) through the predecrement path");
    CHECK(cpu.a[2] == 0x00000200u && cpu.a[1] == 0x00000300u, "both address registers predecremented by 1 (byte width)");
}

/* ---------------------------------------------------------------- */
/* SUBX.L Dy,Dx                                                       */
/* ---------------------------------------------------------------- */

static void test_subx_l_basic_x_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_l_basic_x_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, subx_l_opcode(1, 2));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 30u;
    cpu.d[2] = 20u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBX.L D2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 10u, "30 - 20 - 0(X) == 10");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no borrow");
}

static void test_subx_l_x_set_consumes_incoming_extend(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_l_x_set_consumes_incoming_extend\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, subx_l_opcode(1, 2));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 30u;
    cpu.d[2] = 20u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 9u, "30 - 20 - 1(incoming X) == 9: X is a genuine input");
}

static void test_subx_l_borrow_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_l_borrow_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, subx_l_opcode(1, 2));
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0u;
    cpu.d[2] = 1u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to 0xFFFFFFFF");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u, "C and X are both set: genuine borrow");
}

static void test_subx_l_zero_result_leaves_z_completely_untouched(void)
{
    am_cpu_t cpu_z_was_set = {0};
    am_cpu_t cpu_z_was_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_subx_l_zero_result_leaves_z_completely_untouched\n");
    am_cpu_init(&cpu_z_was_set);
    am_cpu_init(&cpu_z_was_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000120u, subx_l_opcode(1, 2));
    am_memory_write16(&memory2, 0x00000120u, subx_l_opcode(1, 2));
    cpu_z_was_set.pc = cpu_z_was_clear.pc = 0x00000120u;
    cpu_z_was_set.d[1] = cpu_z_was_clear.d[1] = 5u;
    cpu_z_was_set.d[2] = cpu_z_was_clear.d[2] = 5u;
    cpu_z_was_set.sr = AM_CPU_SR_Z;
    cpu_z_was_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_was_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_was_clear, &memory2);

    CHECK((cpu_z_was_set.sr & AM_CPU_SR_Z) != 0u, "*** STICKY Z: stays SET for a zero result when it started set");
    CHECK((cpu_z_was_clear.sr & AM_CPU_SR_Z) == 0u, "*** STICKY Z: stays CLEAR for a zero result when it started clear");
}

static void test_subx_l_overflow_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_l_overflow_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, subx_l_opcode(1, 2));
    cpu.pc = 0x00000130u;
    cpu.d[1] = 0x80000000u;
    cpu.d[2] = 1u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x7FFFFFFFu, "0x80000000 - 1 == 0x7FFFFFFF");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: a negative operand minus a positive one producing a positive result");
}

static void test_subx_l_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_l_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, subx_l_opcode(3, 1));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0xDEAD0000u;
    cpu.d[1] = 5u;
    cpu.d[2] = 0xDEAD0002u;
    cpu.d[3] = 20u;
    cpu.d[4] = 0xDEAD0004u;
    cpu.a[0] = 0xBEEF0000u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 15u, "D3 (destination) becomes 20 - 5 - 0");
    CHECK(cpu.d[1] == 5u, "D1 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[2] == 0xDEAD0002u && cpu.d[4] == 0xDEAD0004u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u, "A0 is unchanged");
}

static void test_subx_b_preserves_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_b_preserves_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, subx_b_opcode(1, 2));
    cpu.pc = 0x00000140u; /* R0310: must be even - real hardware rejects an odd-pc instruction fetch */
    cpu.d[1] = 0xAABBCC14u;
    cpu.d[2] = 0x11223303u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x10u, "0x14 - 3 - 1(X) == 0x10 (byte width)");
    CHECK((cpu.d[1] & 0xFFFFFF00u) == 0xAABBCC00u, "the upper 24 bits of Dx are preserved");
}

static void test_subx_w_preserves_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_w_preserves_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000142u, subx_w_opcode(1, 2));
    cpu.pc = 0x00000142u; /* R0310: must be even - real hardware rejects an odd-pc instruction fetch */
    cpu.d[1] = 0xAABB0014u;
    cpu.d[2] = 0x11220003u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0010u, "0x14 - 3 - 1(X) == 0x10 (word width)");
    CHECK((cpu.d[1] & 0xFFFF0000u) == 0xAABB0000u, "the upper 16 bits of Dx are preserved");
}

static void test_subx_l_does_not_misdecode_addx(void)
{
    printf("test_subx_l_does_not_misdecode_addx\n");
    CHECK((AM_CPU_OPCODE_ADDX_L_MATCH & AM_CPU_OPCODE_SUBX_L_MASK) != AM_CPU_OPCODE_SUBX_L_MATCH,
          "ADDX.L's own opcode (different top nibble) does not collide with SUBX.L");
    CHECK((AM_CPU_OPCODE_SUB_L_DN_DN_MATCH & AM_CPU_OPCODE_SUBX_L_MASK) != AM_CPU_OPCODE_SUBX_L_MATCH,
          "SUB.L Dn,Dn's own opcode does not collide with SUBX.L");
}

/* ---------------------------------------------------------------- */
/* SUBX.L -(Ay),-(Ax)                                                 */
/* ---------------------------------------------------------------- */

static void test_subx_l_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_subx_l_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, subx_l_pd_opcode(1u, 2u));
    am_memory_write32(&memory, 0x00000200u, 5u);  /* source */
    am_memory_write32(&memory, 0x00000300u, 20u); /* destination */
    cpu.pc = 0x00000150u;
    cpu.a[2] = 0x00000204u;
    cpu.a[1] = 0x00000304u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 15u, "20 - 5 - 0(X) == 15 written back at the predecremented destination address");
    CHECK(cpu.a[2] == 0x00000200u && cpu.a[1] == 0x00000300u, "both address registers predecremented by 4");
}

static void test_subx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_subx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, subx_l_pd_opcode(1u, 2u));
    am_memory_write32(&memory, 0x00000200u, 5u);
    cpu.pc = 0x00000160u;
    cpu.a[2] = 0x00000204u; /* Ay: valid source */
    cpu.a[1] = 0x00000000u; /* Ax-4 underflows and wraps - the injected fault's target (R0355) */
    memfault_fail_address(0x00FFFFFCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails after a successful source read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - Ay is NOT committed ahead of the destination "
          "read's own possible failure, mirroring ADDX's own full-atomicity discipline");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}


/* ---------------------------------------------------------------- */
/* R0370: the same-register predecrement.                            */
/*                                                                   */
/* ADDX/SUBX -(Ay),-(Ax) with Ay == Ax predecrements the register    */
/* TWICE: the source is fetched from An-size and the destination     */
/* from An-2*size. Before R0370 both operands were taken from the    */
/* SAME address, because the register was read a second time before  */
/* the first predecrement had been written back. Found by the R0367  */
/* reference vectors, which reported every same-register case as a   */
/* divergence.                                                       */
/* ---------------------------------------------------------------- */

static void test_addx_b_predecrement_same_register_decrements_twice(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0u;

    printf("test_addx_b_predecrement_same_register_decrements_twice\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, 0xD70Bu); /* ADDX.B -(A3),-(A3) */
    am_memory_write8(&memory, 0x000001FFu, 0x11u);    /* source, at A3-1 */
    am_memory_write8(&memory, 0x000001FEu, 0x22u);    /* destination, at A3-2 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDX.B -(A3),-(A3) executes");
    CHECK(cpu.a[3] == 0x000001FEu, "A3 predecremented twice, ending at $1FE");
    CHECK(am_memory_read8(&memory, 0x000001FEu, &byte) == AM_OK, "destination readable");
    CHECK(byte == 0x33u,
          "$22 + $11 = $33: two DISTINCT bytes, not one byte added to itself");
}

static void test_subx_w_predecrement_same_register_decrements_twice(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t word = 0u;

    printf("test_subx_w_predecrement_same_register_decrements_twice\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, 0x974Bu); /* SUBX.W -(A3),-(A3) */
    am_memory_write16(&memory, 0x000001FEu, 0x0011u); /* source, at A3-2 */
    am_memory_write16(&memory, 0x000001FCu, 0x0099u); /* destination, at A3-4 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBX.W -(A3),-(A3) executes");
    CHECK(cpu.a[3] == 0x000001FCu,
          "A3 predecremented twice by the OPERAND size, ending at $1FC");
    CHECK(am_memory_read16(&memory, 0x000001FCu, &word) == AM_OK, "destination readable");
    CHECK(word == 0x0088u, "$0099 - $0011 = $0088, from two distinct words");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic - ADDX.B/.W/.L and SUBX.B/.W/.L, "
           "Dy,Dx and -(Ay),-(Ax) verification (R0292) ===\n");

    test_addx_b_predecrement_same_register_decrements_twice();
    test_subx_w_predecrement_same_register_decrements_twice();
    test_addx_l_basic_x_clear();
    test_addx_l_x_set_consumes_incoming_extend();
    test_addx_l_carry_boundary();
    test_addx_l_zero_plus_zero_plus_x_set_still_carries();
    test_addx_l_zero_result_leaves_z_completely_untouched();
    test_addx_l_nonzero_result_always_clears_z();
    test_addx_l_overflow_boundary();
    test_addx_l_does_not_misdecode_size_or_subx();
    test_addx_l_is_deterministic_across_instances();

    test_addx_b_preserves_upper_bits();
    test_addx_w_preserves_upper_bits();

    test_addx_l_pd_basic();
    test_addx_l_pd_source_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_addx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_addx_b_pd_basic();

    test_subx_l_basic_x_clear();
    test_subx_l_x_set_consumes_incoming_extend();
    test_subx_l_borrow_boundary();
    test_subx_l_zero_result_leaves_z_completely_untouched();
    test_subx_l_overflow_boundary();
    test_subx_b_preserves_upper_bits();
    test_subx_w_preserves_upper_bits();
    test_subx_l_targets_correct_registers_only();
    test_subx_l_does_not_misdecode_addx();

    test_subx_l_pd_basic();
    test_subx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
