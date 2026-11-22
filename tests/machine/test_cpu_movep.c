/*
 * test_cpu_movep.c
 *
 * Host-Side Automated Validation for R0309 - CPU MOVEP.W/.L, both
 * directions. Same tiny dependency-free [PASS]/[FAIL] style as every
 * other test file in this project.
 *
 * MOVEP is an entirely unrelated mnemonic from MOVEM despite the
 * naming similarity: a BYTE-INTERLEAVED transfer between a data
 * register and Memory, where each byte occupies its own separate
 * 16-bit-spaced location - the first CPU handler in this codebase's
 * own history to call am_memory_write8 directly, rather than as part
 * of a wider partial-width register update.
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

static uint16_t movep_w_er_opcode(unsigned dx, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_MOVEP_W_ER_MATCH | (dx << 9) | ay); }
static uint16_t movep_l_er_opcode(unsigned dx, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_MOVEP_L_ER_MATCH | (dx << 9) | ay); }
static uint16_t movep_w_re_opcode(unsigned dx, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_MOVEP_W_RE_MATCH | (dx << 9) | ay); }
static uint16_t movep_l_re_opcode(unsigned dx, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_MOVEP_L_RE_MATCH | (dx << 9) | ay); }

/* ---------------------------------------------------------------- */
/* MOVEP.W (d16,Ay),Dx - read direction, word size                   */
/* ---------------------------------------------------------------- */

static void test_movep_w_er_reads_two_interleaved_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movep_w_er_reads_two_interleaved_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, movep_w_er_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    am_memory_write8(&memory, 0x00000110u, 0x12u);
    am_memory_write8(&memory, 0x00000112u, 0x34u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEP.W (d16,A0),D1 returns AM_OK");
    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x1234u, "*** the two interleaved bytes (at ea and ea+2) assemble into 0x1234 - high byte first, low byte second");
    CHECK(cpu.pc == 0x00000014u, "pc advances by 4: opcode word + one displacement extension word");
    CHECK(cpu.a[0] == 0x00000100u, "A0 itself is unchanged (MOVEP has no side effect on the address register)");
}

static void test_movep_w_er_preserves_the_destination_registers_own_upper_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movep_w_er_preserves_the_destination_registers_own_upper_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, movep_w_er_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000022u, 0x0010u);
    am_memory_write8(&memory, 0x00000110u, 0x12u);
    am_memory_write8(&memory, 0x00000112u, 0x34u);
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u; /* upper word poisoned */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFF1234u, "*** the upper word of D1 is UNCHANGED - MOVEP.W only ever affects the low word, matching MOVE.W's own partial-width idiom");
}

static void test_movep_w_er_uses_signed_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movep_w_er_uses_signed_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, movep_w_er_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000032u, 0xFFF0u); /* -16 */
    am_memory_write8(&memory, 0x000000F0u, 0x56u);
    am_memory_write8(&memory, 0x000000F2u, 0x78u);
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEP.W (-16,A0),D1 returns AM_OK: A0-16 == 0xF0");
    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x5678u, "the displacement is correctly sign-extended and applied");
}

static void test_movep_w_er_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_movep_w_er_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, movep_w_er_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000042u, 0x0300u); /* displacement pushes ea to 0x400: invalid */
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000100u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the first byte read fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_movep_w_er_never_touches_ccr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t before_sr;

    printf("test_movep_w_er_never_touches_ccr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, movep_w_er_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000052u, 0x0010u);
    am_memory_write8(&memory, 0x00000110u, 0x00u); /* a zero value, which would set Z if MOVEP computed flags */
    am_memory_write8(&memory, 0x00000112u, 0x00u);
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x00000100u;
    cpu.sr = 0x001Fu;
    before_sr = cpu.sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == before_sr, "*** sr is completely untouched, even loading a zero value - MOVEP never computes flags");
}

/* ---------------------------------------------------------------- */
/* MOVEP.L (d16,Ay),Dx - read direction, long size                   */
/* ---------------------------------------------------------------- */

static void test_movep_l_er_reads_four_interleaved_bytes_and_replaces_the_full_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movep_l_er_reads_four_interleaved_bytes_and_replaces_the_full_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, movep_l_er_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000062u, 0x0010u);
    am_memory_write8(&memory, 0x00000110u, 0x12u);
    am_memory_write8(&memory, 0x00000112u, 0x34u);
    am_memory_write8(&memory, 0x00000114u, 0x56u);
    am_memory_write8(&memory, 0x00000116u, 0x78u);
    cpu.pc = 0x00000060u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* the entire register must be replaced, unlike .W's own partial write */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEP.L (d16,A0),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x12345678u, "*** the four interleaved bytes (at ea, ea+2, ea+4, ea+6) assemble MOST-significant-first into 0x12345678, replacing the ENTIRE register");
    CHECK(cpu.pc == 0x00000064u, "pc advances by 4: opcode word + one displacement extension word, same as the .W form");
}

/* ---------------------------------------------------------------- */
/* MOVEP.W Dx,(d16,Ay) - write direction, word size                  */
/* ---------------------------------------------------------------- */

static void test_movep_w_re_writes_two_interleaved_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t b_hi, b_lo;

    printf("test_movep_w_re_writes_two_interleaved_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, movep_w_re_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000072u, 0x0010u);
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABC1234u; /* only the low word (0x1234) should be transferred */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEP.W D1,(d16,A0) returns AM_OK");
    am_memory_read8(&memory, 0x00000110u, &b_hi);
    am_memory_read8(&memory, 0x00000112u, &b_lo);
    CHECK(b_hi == 0x12u, "*** the HIGH byte of D1's own low word (0x12) is written FIRST, at ea");
    CHECK(b_lo == 0x34u, "the LOW byte (0x34) is written SECOND, at ea+2");
    CHECK(cpu.pc == 0x00000074u, "pc advances by 4");
    CHECK(cpu.a[0] == 0x00000100u, "A0 itself is unchanged");
}

static void test_movep_w_re_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_movep_w_re_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, movep_w_re_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000082u, 0x0300u); /* displacement pushes ea to 0x400: invalid */
    cpu.pc = 0x00000080u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x1234u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the first byte write fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_movep_w_re_mid_transfer_failure_leaves_earlier_byte_committed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t b_hi;

    printf("test_movep_w_re_mid_transfer_failure_leaves_earlier_byte_committed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, movep_w_re_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000092u, 0x0000u); /* zero displacement: ea == A0 directly */
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x000003FEu; /* high byte at 0x3FE (valid), low byte would be at 0x400 (invalid) */
    cpu.d[1] = 0x1234u;

memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the second byte write fails (its address is the 0x400 boundary)");
    am_memory_read8(&memory, 0x000003FEu, &b_hi);
    CHECK(b_hi == 0x12u, "*** the FIRST byte (already committed before the failure) remains in memory - the deliberately non-atomic policy, matching MOVEM's own established precedent");
    CHECK(cpu.pc == 0x00000090u, "pc is NOT advanced");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* MOVEP.L Dx,(d16,Ay) - write direction, long size                  */
/* ---------------------------------------------------------------- */

static void test_movep_l_re_writes_four_interleaved_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t b0, b1, b2, b3;

    printf("test_movep_l_re_writes_four_interleaved_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, movep_l_re_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000000A2u, 0x0010u);
    cpu.pc = 0x000000A0u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEP.L D1,(d16,A0) returns AM_OK");
    am_memory_read8(&memory, 0x00000110u, &b0);
    am_memory_read8(&memory, 0x00000112u, &b1);
    am_memory_read8(&memory, 0x00000114u, &b2);
    am_memory_read8(&memory, 0x00000116u, &b3);
    CHECK(b0 == 0x12u && b1 == 0x34u && b2 == 0x56u && b3 == 0x78u,
          "*** all four bytes of D1 are written MOST-significant-first, at ea, ea+2, ea+4, ea+6");
    CHECK(cpu.pc == 0x000000A4u, "pc advances by 4, same as every other MOVEP form");
}

/* ---------------------------------------------------------------- */
/* Register isolation, misdecode regression, determinism             */
/* ---------------------------------------------------------------- */

static void test_movep_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movep_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, movep_w_er_opcode(3u, 1u));
    am_memory_write16(&memory, 0x000000B2u, 0x0010u);
    am_memory_write8(&memory, 0x00000110u, 0x12u);
    am_memory_write8(&memory, 0x00000112u, 0x34u);
    cpu.pc = 0x000000B0u;
    poison_registers(&cpu);
    cpu.a[1] = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0x0000FFFFu) == 0x1234u, "D3 (destination) receives the transferred word");
    CHECK(cpu.a[1] == 0x00000100u, "A1 (source address register) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u, "A0 is unchanged");
}

static void test_movep_does_not_misdecode_each_other_or_ori_b(void)
{
    printf("test_movep_does_not_misdecode_each_other_or_ori_b\n");
    CHECK(AM_CPU_OPCODE_MOVEP_W_ER_MATCH != AM_CPU_OPCODE_MOVEP_L_ER_MATCH, "MOVEP.W ER's own opcode is distinct from MOVEP.L ER's own");
    CHECK(AM_CPU_OPCODE_MOVEP_W_ER_MATCH != AM_CPU_OPCODE_MOVEP_W_RE_MATCH, "MOVEP.W ER's own opcode is distinct from MOVEP.W RE's own");
    CHECK(AM_CPU_OPCODE_MOVEP_L_ER_MATCH != AM_CPU_OPCODE_MOVEP_L_RE_MATCH, "MOVEP.L ER's own opcode is distinct from MOVEP.L RE's own");
    CHECK((AM_CPU_OPCODE_ORI_B_DN_MATCH & AM_CPU_OPCODE_MOVEP_W_ER_MASK) != AM_CPU_OPCODE_MOVEP_W_ER_MATCH,
          "ORI.B #imm,Dn's own opcode does not collide with MOVEP.W ER");
}

static void test_movep_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_movep_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x000000C0u, movep_l_re_opcode(1u, 0u));
    am_memory_write16(&memory2, 0x000000C0u, movep_l_re_opcode(1u, 0u));
    am_memory_write16(&memory1, 0x000000C2u, 0x0010u);
    am_memory_write16(&memory2, 0x000000C2u, 0x0010u);
    cpu1.pc = cpu2.pc = 0x000000C0u;
    cpu1.a[0] = cpu2.a[0] = 0x00000100u;
    cpu1.d[1] = cpu2.d[1] = 0xABCDEF01u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
    CHECK(memcmp(&memory1, &memory2, sizeof(memory1)) == 0, "and identical memory contents");
}

int main(void)
{
    printf("=== Aminds CPU MOVEP.W/.L verification (R0309) ===\n");

    test_movep_w_er_reads_two_interleaved_bytes();
    test_movep_w_er_preserves_the_destination_registers_own_upper_word();
    test_movep_w_er_uses_signed_displacement();
    test_movep_w_er_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_movep_w_er_never_touches_ccr();

    test_movep_l_er_reads_four_interleaved_bytes_and_replaces_the_full_register();

    test_movep_w_re_writes_two_interleaved_bytes();
    test_movep_w_re_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_movep_w_re_mid_transfer_failure_leaves_earlier_byte_committed();

    test_movep_l_re_writes_four_interleaved_bytes();

    test_movep_targets_correct_registers_only();
    test_movep_does_not_misdecode_each_other_or_ori_b();
    test_movep_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
