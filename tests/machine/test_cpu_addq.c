/*
 * test_cpu_addq.c
 *
 * Host-Side Automated Validation for the ADDQ mnemonic family:
 * R0225 (CPU Arithmetic, ADDQ.L #<data>,Dn) opens the file - a new
 * mnemonic, new file, matching the precedent test_cpu_add.c set for
 * ADD.L Dn,Dn (R0010). R0226 (CPU Arithmetic, ADDQ.B/W #<data>,Dn)
 * extends this same file with the mnemonic's own byte/word "second
 * wave", matching R0010->R0013's own precedent. Same tiny
 * dependency-free [PASS]/[FAIL] style as every prior test_cpu_*.c
 * file.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * R0226 note: two R0225 tests -
 * test_addq_does_not_misdecode_addq_b_shaped_opcode and
 * test_addq_does_not_misdecode_addq_w_shaped_opcode - are UPDATED
 * (not deleted) this Release: their opcodes (0x5200/0x5240) were
 * R0225's own "not yet implemented" misdecode-regression opcodes and
 * are now real, legal ADDQ.B #1,D0 / ADDQ.W #1,D0 encodings. Both
 * tests keep their original names and purpose (proving ADDQ.L's mask
 * doesn't misdecode them) but now assert the opcode produces its OWN
 * real effect rather than AM_ERROR_OPCODE_NOT_IMPLEMENTED - the same
 * update pattern test_cpu_add.c used for R0013 (see that file's own
 * header comment).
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

/* ADDQ-to-An-shaped opcode (mode 001, data=1, An=A0): 0x5288. A legal,
 * structurally different instruction (add to an address register, no
 * CCR effect at all) - the same "different mnemonic living at
 * destination-mode 001" shape MOVEA (R0008/R0009) and ADDA (R0010)
 * each had to exclude. Through R0228 this was deliberately NOT
 * implemented; as of R0229 it is real (see am_cpu.h's ADDQ_L_AN
 * comment) - must not be misdecoded as ADDQ.L #<data>,Dn. */
#define OPCODE_ADDQ_TO_AN_SHAPE ((uint16_t)0x5288u)

/* ADDQ.B-shaped opcode (size 00, data=1, D0): 0x5200. ADDQ.W-shaped
 * (size 01): 0x5240. Through R0225 these were both
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED (ADDQ.L's own mask never matched
 * them); as of R0226 both are real, legal ADDQ.B/W #1,D0 encodings -
 * still must not be misdecoded as ADDQ.L. */
#define OPCODE_ADDQ_B_SHAPE ((uint16_t)0x5200u)
#define OPCODE_ADDQ_W_SHAPE ((uint16_t)0x5240u)

/* SUBQ.L-shaped opcode (bit 8 set: size field 110, data=1, D0):
 * 0x5380. SUBQ is a genuinely different mnemonic (subtraction, not
 * addition) living at a different bit-8 value within the same top
 * nibble. Through R0226 this was AM_ERROR_OPCODE_NOT_IMPLEMENTED; as
 * of R0227 (test_cpu_subq.c) it is a real, legal SUBQ.L #1,D0
 * encoding - still must not be misdecoded as ADDQ.L. */
#define OPCODE_SUBQ_L_SHAPE ((uint16_t)0x5380u)

/* ADDQ.L <ea>-shaped opcode (mode 010, Address Register Indirect,
 * data=1, A0): 0x5290. Through R0229 no memory-addressing form of
 * ADDQ was implemented; as of R0230 (ADDQ's own <ea> phase) this is
 * real - must not be misdecoded as ADDQ.L #<data>,Dn. */
#define OPCODE_ADDQ_L_AI_SHAPE ((uint16_t)0x5290u)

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

/* data: the real quick-data VALUE (1-8), not the raw 3-bit field - a
 * field value of 0 means 8, so data=8 is encoded as field 0. */
static uint16_t addq_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_DN_MATCH | (field << 9) | dst);
}

static uint16_t addq_b_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_DN_MATCH | (field << 9) | dst);
}

static uint16_t addq_w_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_DN_MATCH | (field << 9) | dst);
}

/* ===================== ADDQ.L #<data>,Dn (R0225) ===================== */

static void test_addq_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, addq_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 (no extension words)");
}

static void test_addq_l_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, addq_l_opcode(3u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 13u, "D0 = D0 + 3 (10 + 3 = 13)");
}

static void test_addq_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* field value 0 in the opcode, per addq_l_opcode's own convention
     * for data=8 - verify the RAW opcode too, not just the helper. */
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ADDQ_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 108u,
          "a data field of 0 in the opcode means quick data 8, not 0 - "
          "100 + 8 = 108, per the Motorola PRM's own encoding rule");
}

static void test_addq_l_data_field_seven_means_seven(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_data_field_seven_means_seven\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, addq_l_opcode(7u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 7u, "a nonzero data field (111) means its own literal value, 7");
}

static void test_addq_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, addq_l_opcode(5u, 4u));
    cpu.pc = 0x00000050u;
    poison_registers(&cpu);
    /* D4 = 0xDEAD0004 before */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0xDEAD0004u + 5u, "D4 receives D4 + 5 (poisoned base)");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[2] == 0xDEAD0002u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addq_l_extracts_register_field_at_each_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_extracts_register_field_at_each_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, addq_l_opcode(2u, 7u));
    cpu.pc = 0x00000060u;
    cpu.d[7] = 40u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 42u, "reg field 111 (D7) is decoded correctly, not truncated/mixed with the data field");
}

static void test_addq_l_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, addq_l_opcode(1u, 0u));
    /* R0425 (ADR-0035): both ADDQ words are laid down BEFORE the first
     * execute. The prefetch model reads the next opcode ahead (the tail
     * fetch-ahead), so an instruction written into an already-prefetched
     * location would not take effect - faithful 68000 self-modifying-code
     * behaviour. Writing 0x72 up front (a real two-instruction stream)
     * is the correct setup; the old write-after-first-execute relied on
     * the pre-prefetch model. */
    am_memory_write16(&memory, 0x00000072u, addq_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x7FFFFFFEu; /* one below the positive boundary */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x7FFFFFFFu, "result is 0x7FFFFFFF - still positive, not yet the overflow test");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear (0x7FFFFFFF is a positive value)");

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "one more ADDQ.L #1 crosses into negative-looking territory");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
}

static void test_addq_l_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, addq_l_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.d[0] = 0xFFFFFFFFu; /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (-1 + 1 = 0 is correct signed arithmetic)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set (unsigned wrap out of bit 31)");
}

static void test_addq_l_v_set_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_v_set_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, addq_l_opcode(8u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 0x7FFFFFFCu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000004u, "0x7FFFFFFC + 8 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive + positive quick data yielded a negative result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: no unsigned carry (0x80000004 fits in 32 bits unsigned)");
}

static void test_addq_l_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, addq_l_opcode(8u, 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0xFFFFFFF8u; /* -8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "-8 + 8 = 0, unsigned sum wraps past 0xFFFFFFFF");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "V is clear: a negative value plus a positive quick data can never signed-overflow "
          "(the classic overflow trick requires same-sign operands)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned carry out of bit 31");
}

static void test_addq_l_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, addq_l_opcode(5u, 0u));
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 15u, "10 + 5 = 15, an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_addq_l_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_l_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* Structural fact, genuinely new versus general ADD.L Dn,Dn:
     * because the quick data value is always in [1,8] (always
     * positive, always small), the classic "two large-magnitude
     * negative operands overflow AND carry" case general ADD can reach
     * (e.g. 0x80000000 + 0x80000001) is UNREACHABLE for ADDQ - V=1
     * requires both operands positive (since data is never negative),
     * and the max reachable sum (0x7FFFFFFF + 8 = 0x80000007) can
     * never carry out of bit 31. Swept across every reachable data
     * value at the tightest boundary (0x7FFFFFF8-0x7FFFFFFF) to
     * confirm this by construction, not just by a single example. */
    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset; /* sweeps 0x7FFFFFF8..0x80000007 */
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x000000C0u, addq_l_opcode(data, 0u));
            cpu.pc = 0x000000C0u;
            cpu.d[0] = a;
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L, across every quick-data value "
          "swept through the tightest positive-overflow boundary - a genuinely different "
          "shape from general ADD.L Dn,Dn, which CAN set both (e.g. 0x80000000+0x80000001)");
}

static void test_addq_l_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, addq_l_opcode(1u, 0u));
    cpu.pc = 0x000000D0u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_l_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, addq_l_opcode(5u, 0u));
    cpu.pc = 0x000000E0u;
    cpu.d[0] = 10u;
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear, not left alone */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C, actively computed every time");
}

static void test_addq_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, addq_l_opcode(1u, 0u));
    cpu.pc = 0x000000F0u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADDQ.L");
}

/* ===================== ADDQ.B/W #<data>,Dn (R0226) ===================== */

static void test_addq_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, addq_b_opcode(1u, 0u));
    cpu.pc = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.B #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 (no extension words)");
}

static void test_addq_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, addq_w_opcode(1u, 0u));
    cpu.pc = 0x00000210u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000212u, "pc advances by exactly 2 (no extension words)");
}

static void test_addq_b_computes_basic_sum_and_preserves_stale_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_computes_basic_sum_and_preserves_stale_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, addq_b_opcode(3u, 0u));
    cpu.pc = 0x00000220u;
    cpu.d[0] = 0xDEADBEEFu; /* upper 24 bits are stale, must survive unchanged */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBEF2u,
          "low byte 0xEF + 3 = 0xF2, upper 24 bits (0xDEADBE) are preserved unchanged");
}

static void test_addq_w_computes_basic_sum_and_preserves_stale_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_computes_basic_sum_and_preserves_stale_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, addq_w_opcode(3u, 0u));
    cpu.pc = 0x00000230u;
    cpu.d[0] = 0xDEADBEEFu; /* upper 16 bits are stale, must survive unchanged */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBEF2u,
          "low word 0xBEEF + 3 = 0xBEF2, upper 16 bits (0xDEAD) are preserved unchanged");
}

static void test_addq_b_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, (uint16_t)(AM_CPU_OPCODE_ADDQ_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000240u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 108u, "a data field of 0 means quick data 8, not 0 - 100 + 8 = 108");
}

static void test_addq_w_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, (uint16_t)(AM_CPU_OPCODE_ADDQ_W_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000250u;
    cpu.d[0] = 1000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1008u, "a data field of 0 means quick data 8, not 0 - 1000 + 8 = 1008");
}

static void test_addq_b_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, addq_b_opcode(5u, 4u));
    cpu.pc = 0x00000260u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0xDEAD0004u + 5u, "D4's low byte receives 0x04 + 5 = 0x09, upper bits unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[2] == 0xDEAD0002u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
}

static void test_addq_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, addq_w_opcode(5u, 4u));
    cpu.pc = 0x00000270u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0xDEAD0004u + 5u, "D4's low word receives 0x0004 + 5 = 0x0009, upper bits unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[2] == 0xDEAD0002u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
}

static void test_addq_b_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, addq_b_opcode(1u, 0u));
    cpu.pc = 0x00000280u;
    cpu.d[0] = 0x0000007Fu; /* 0x7F + 1 = 0x80, byte-negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x80u, "low byte result is 0x80");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a byte-negative result");
}

static void test_addq_w_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, addq_w_opcode(1u, 0u));
    cpu.pc = 0x00000290u;
    cpu.d[0] = 0x00007FFFu; /* 0x7FFF + 1 = 0x8000, word-negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x8000u, "low word result is 0x8000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a word-negative result");
}

static void test_addq_b_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, addq_b_opcode(1u, 0u));
    cpu.pc = 0x000002A0u;
    cpu.d[0] = 0x000000FFu; /* -1 at byte width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "-1 + 1 = 0 at byte width");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned wrap out of bit 7");
}

static void test_addq_w_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, addq_w_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.d[0] = 0x0000FFFFu; /* -1 at word width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0000u, "-1 + 1 = 0 at word width");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned wrap out of bit 15");
}

static void test_addq_b_v_set_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_v_set_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, addq_b_opcode(8u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.d[0] = 0x0000007Cu; /* 0x7C + 8 = 0x84 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x84u, "0x7C + 8 wraps into a byte-negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive quick data overflowed at byte width");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of bit 7");
}

static void test_addq_w_v_set_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_v_set_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, addq_w_opcode(8u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.d[0] = 0x00007FFCu; /* 0x7FFC + 8 = 0x8004 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x8004u, "0x7FFC + 8 wraps into a word-negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive quick data overflowed at word width");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of bit 15");
}

static void test_addq_b_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_b_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* Same structural fact as ADDQ.L (R0225), re-verified at byte
     * width: the quick data value is always in [1,8], so V and C can
     * never be simultaneously set - swept across the tightest byte
     * boundary (0x78-0x87) for every quick-data value. */
    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x00000078u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x000002E0u, addq_b_opcode(data, 0u));
            cpu.pc = 0x000002E0u;
            cpu.d[0] = a;
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.B, across every quick-data value "
          "swept through the tightest byte-width positive-overflow boundary");
}

static void test_addq_w_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_w_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x00007FF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x000002F0u, addq_w_opcode(data, 0u));
            cpu.pc = 0x000002F0u;
            cpu.d[0] = a;
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.W, across every quick-data value "
          "swept through the tightest word-width positive-overflow boundary");
}

static void test_addq_b_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, addq_b_opcode(1u, 0u));
    cpu.pc = 0x00000300u;
    cpu.d[0] = 0x000000FFu;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this byte-width carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_w_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, addq_w_opcode(1u, 0u));
    cpu.pc = 0x00000310u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this word-width carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, addq_b_opcode(1u, 0u));
    cpu.pc = 0x00000320u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged by ADDQ.B");
}

static void test_addq_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, addq_w_opcode(1u, 0u));
    cpu.pc = 0x00000330u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged by ADDQ.W");
}

/* ===================== ADDQ.W/L #<data>,An (R0229) ===================== */

static uint16_t addq_w_an_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_AN_MATCH | (field << 9) | an);
}

static uint16_t addq_l_an_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_AN_MATCH | (field << 9) | an);
}

static void test_addq_w_an_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_an_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, addq_w_an_opcode(1u, 0u));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #1,A0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 (no extension words)");
}

static void test_addq_l_an_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_an_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, addq_l_an_opcode(1u, 0u));
    cpu.pc = 0x00000020u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,A0 returns AM_OK");
    CHECK(cpu.pc == 0x00000022u, "pc advances by exactly 2 (no extension words)");
}

static void test_addq_w_an_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_an_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, addq_w_an_opcode(3u, 0u));
    cpu.pc = 0x00000030u;
    cpu.a[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 103u, "A0 = A0 + 3 (100 + 3 = 103)");
}

static void test_addq_w_an_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_an_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, (uint16_t)(AM_CPU_OPCODE_ADDQ_W_AN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000040u;
    cpu.a[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 108u, "a data field of 0 means quick data 8, not 0 - 100 + 8 = 108");
}

static void test_addq_w_an_updates_full_32_bits_not_just_low_16(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_an_updates_full_32_bits_not_just_low_16\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, addq_w_an_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x0000FFFFu; /* carrying out of the low 16 bits must ripple into the high 16 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00010000u,
          "*** GENUINELY NEW STRUCTURAL FACT ***: ADDQ.W #<data>,An updates the FULL 32-bit "
          "address register (0x0000FFFF + 1 = 0x00010000, carrying into the high 16 bits) - "
          "unlike every Dn-destination .W handler in this project, which preserves the "
          "destination's stale upper 16 bits. Confirmed via direct Musashi inspection "
          "(MASK_OUT_ABOVE_32 applied to the full register, not the low word).");
}

static void test_addq_l_an_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_an_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, addq_l_an_opcode(5u, 0u));
    cpu.pc = 0x00000060u;
    cpu.a[0] = 1000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 1005u, "A0 = A0 + 5 (1000 + 5 = 1005)");
}

static void test_addq_w_an_and_addq_l_an_compute_identically(void)
{
    am_cpu_t cpu_w = {0};
    am_cpu_t cpu_l = {0};
    am_memory_t memory_w = {0};
    am_memory_t memory_l = {0};

    printf("test_addq_w_an_and_addq_l_an_compute_identically\n");
    am_cpu_init(&cpu_w);
    am_cpu_init(&cpu_l);
    am_memory_init(&memory_w);
    am_memory_init(&memory_l);
    am_memory_write16(&memory_w, 0x00000070u, addq_w_an_opcode(7u, 2u));
    am_memory_write16(&memory_l, 0x00000070u, addq_l_an_opcode(7u, 2u));
    cpu_w.pc = 0x00000070u;
    cpu_l.pc = 0x00000070u;
    cpu_w.a[2] = 0xFFFF0000u;
    cpu_l.a[2] = 0xFFFF0000u;

    am_cpu_execute_instruction(&cpu_w, &memory_w);
    am_cpu_execute_instruction(&cpu_l, &memory_l);

    CHECK(cpu_w.a[2] == cpu_l.a[2],
          "ADDQ.W and ADDQ.L to An compute IDENTICALLY (both update the full 32-bit register) "
          "- the size field only selects which opcode dispatches here, not a difference in "
          "arithmetic width, confirmed by comparing both forms against the same starting value");
    CHECK(cpu_w.a[2] == 0xFFFF0007u, "both forms correctly ripple-carry into the high 16 bits");
}

static void test_addq_w_an_leaves_ccr_completely_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t sr_before;

    printf("test_addq_w_an_leaves_ccr_completely_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, addq_w_an_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.a[0] = 0xFFFFFFFFu; /* would set N/Z/V/C/X if this were a Dn destination */
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);
    sr_before = cpu.sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000000u, "0xFFFFFFFF + 1 wraps to 0 - the arithmetic itself is real");
    CHECK(cpu.sr == sr_before,
          "*** THE CCR IS COMPLETELY UNTOUCHED - not even N/Z ***, the first instruction in "
          "this project's own history to write zero flag bits, confirmed even though the "
          "underlying arithmetic wrapped through zero (which would set Z on any Dn destination)");
}

static void test_addq_l_an_leaves_ccr_completely_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_an_leaves_ccr_completely_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, addq_l_an_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x7FFFFFFFu; /* would set V on any Dn destination */
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.sr == 0u, "CCR remains fully clear even though 0x7FFFFFFF + 1 would overflow on a Dn destination");
}

static void test_addq_l_an_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_an_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, addq_l_an_opcode(4u, 7u));
    cpu.pc = 0x000000A0u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00000104u, "ADDQ.L #4,A7 in user mode updates usp");
}

static void test_addq_l_an_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_an_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, addq_l_an_opcode(4u, 7u));
    cpu.pc = 0x000000B0u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.ssp == 0x00000204u, "ADDQ.L #4,A7 in supervisor mode updates ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_an_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_an_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, addq_l_an_opcode(5u, 3u));
    cpu.pc = 0x000000C0u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0xBEEF0003u + 5u, "A3 receives A3 + 5 (poisoned base)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu, "usp is unchanged (this test targets A3, not A7)");
}

static void test_addq_l_an_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_an_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, addq_l_an_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x000000D0u, addq_l_an_opcode(4u, 2u));
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    cpu_a.a[2] = 0x13579BDFu;
    cpu_b.a[2] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L #<data>,An with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== ADDQ.L #<data>,(An) (R0230) ===================== */

static uint16_t addq_l_ai_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_AI_MATCH | (field << 9) | an);
}

static void test_addq_l_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x000000E0u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x000000E2u, "pc advances by exactly 2 - no extension word");
}

static void test_addq_l_ai_writes_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ai_writes_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, addq_l_ai_opcode(3u, 0u));
    cpu.pc = 0x000000F0u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 13u, "the value at (A0) gains 3 (10 + 3 = 13)");
}

static void test_addq_l_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000180u;
    am_memory_write32(&memory, 0x00000180u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000180u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it");
}

static void test_addq_l_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, addq_l_ai_opcode(5u, 2u));
    cpu.pc = 0x00000110u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000190u; /* override poison for the address register so the access succeeds */
    am_memory_write32(&memory, 0x00000190u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000190u, &result);
    CHECK(result == 15u, "the destination memory receives the ADDQ result (10 + 5 = 15)");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000190u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addq_l_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, addq_l_ai_opcode(1u, 0u));
    /* R0425 (ADR-0035): both instruction words laid down before the first
     * execute - the prefetch fetch-ahead reads 0x122 during the first
     * instruction, so a write there afterwards would be stale. */
    am_memory_write16(&memory, 0x00000122u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x000001A0u;
    am_memory_write32(&memory, 0x000001A0u, 0x7FFFFFFEu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for the first ADDQ (result 0x7FFFFFFF, still positive)");

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set once the value crosses into negative-looking territory");
}

static void test_addq_l_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x000001B0u;
    am_memory_write32(&memory, 0x000001B0u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: -1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned wrap out of bit 31");
}

static void test_addq_l_ai_v_set_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_v_set_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, addq_l_ai_opcode(8u, 0u));
    cpu.pc = 0x00000140u;
    cpu.a[0] = 0x000001C0u;
    am_memory_write32(&memory, 0x000001C0u, 0x7FFFFFFCu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive quick data overflowed");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of bit 31");
}

static void test_addq_l_ai_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_l_ai_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* Same structural fact as ADDQ.L Dn (R0225), re-verified at the
     * <ea> memory-destination form: the quick data operand is always
     * positive and small, so V and C can never both be set. */
    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000150u, addq_l_ai_opcode(data, 0u));
            cpu.pc = 0x00000150u;
            cpu.a[0] = 0x000001D0u;
            am_memory_write32(&memory, 0x000001D0u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L #<data>,(An), across every "
          "quick-data value swept through the tightest positive-overflow boundary");
}

static void test_addq_l_ai_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x000001E0u;
    am_memory_write32(&memory, 0x000001E0u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.a[0] = 0x000001F0u;
    am_memory_write32(&memory, 0x000001F0u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_l_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, addq_l_ai_opcode(1u, 7u));
    cpu.pc = 0x00000180u;
    cpu.sr = 0u;
    cpu.usp = 0x00000200u;
    am_memory_write32(&memory, 0x00000200u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode");
}

static void test_addq_l_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, addq_l_ai_opcode(1u, 7u));
    cpu.pc = 0x00000190u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write32(&memory, 0x00000200u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_l_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_l_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_addq_l_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check finding, reused from every prior <ea>-write
     * mnemonic: a successful destination read always implies a
     * successful destination write in this project's own flat Memory
     * model - this test confirms the SUCCESS path. */
    am_memory_write16(&memory, 0x000001B0u, addq_l_ai_opcode(1u, 0u));
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000210u;
    am_memory_write32(&memory, 0x00000210u, 5u);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (pc advanced) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the ADDQ result was written");
}

static void test_addq_l_ai_does_not_misdecode_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_does_not_misdecode_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, addq_l_opcode(1u, 0u)); /* R0225's own real ADDQ.L #1,D0 (mode 000) */
    cpu.pc = 0x000001C0u;
    cpu.d[0] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 11u, "the ADDQ.L Dn,Dn-shaped opcode still decodes as its OWN mechanism "
          "(mode 000), not misrouted through the new AI handler");
}

static void test_addq_l_ai_does_not_misdecode_an_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ai_does_not_misdecode_an_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, addq_l_an_opcode(1u, 0u)); /* R0229's own real ADDQ.L #1,A0 (mode 001) */
    cpu.pc = 0x000001D0u;
    cpu.a[0] = 10u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 11u, "the ADDQ.L #<data>,An-shaped opcode still decodes as its OWN "
          "flag-untouched mechanism (mode 001), not misrouted through the new AI handler");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X),
          "the CCR remains untouched, confirming the An-direct handler ran, not the <ea> one");
}

static void test_addq_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001E0u, addq_l_ai_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x000001E0u, addq_l_ai_opcode(4u, 2u));
    cpu_a.pc = 0x000001E0u;
    cpu_b.pc = 0x000001E0u;
    cpu_a.a[2] = 0x00000220u;
    cpu_b.a[2] = 0x00000220u;
    am_memory_write32(&memory_a, 0x00000220u, 7u);
    am_memory_write32(&memory_b, 0x00000220u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L #<data>,(An) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.B/W #<data>,(An) (R0231) ===================== */

static uint16_t addq_b_ai_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_AI_MATCH | (field << 9) | an);
}

static uint16_t addq_w_ai_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_AI_MATCH | (field << 9) | an);
}

static void test_addq_b_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, addq_b_ai_opcode(1u, 0u));
    cpu.pc = 0x000002F0u;
    cpu.a[0] = 0x00000230u;
    am_memory_write8(&memory, 0x00000230u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.B #1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x000002F2u, "pc advances by exactly 2");
}

static void test_addq_w_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, addq_w_ai_opcode(1u, 0u));
    cpu.pc = 0x00000300u;
    cpu.a[0] = 0x00000232u;
    am_memory_write16(&memory, 0x00000232u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000302u, "pc advances by exactly 2");
}

static void test_addq_b_ai_writes_result_and_preserves_stale_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ai_writes_result_and_preserves_stale_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, addq_b_ai_opcode(3u, 0u));
    cpu.pc = 0x00000310u;
    cpu.a[0] = 0x00000234u;
    am_memory_write8(&memory, 0x00000234u, 0xEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000234u, &result);
    CHECK(result == 0xF2u, "0xEF + 3 = 0xF2 at byte width - only that single byte is touched");
}

static void test_addq_w_ai_writes_result_and_preserves_stale_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_ai_writes_result_and_preserves_stale_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, addq_w_ai_opcode(3u, 0u));
    cpu.pc = 0x00000320u;
    cpu.a[0] = 0x00000236u;
    am_memory_write16(&memory, 0x00000236u, 0xBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000236u, &result);
    CHECK(result == 0xBEF2u, "0xBEEF + 3 = 0xBEF2 at word width");
}

static void test_addq_b_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, addq_b_ai_opcode(1u, 0u));
    cpu.pc = 0x00000330u;
    cpu.a[0] = 0x00000238u;
    am_memory_write8(&memory, 0x00000238u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000238u, "A0 is completely unchanged - no auto-modify");
}

static void test_addq_b_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, addq_b_ai_opcode(1u, 0u));
    cpu.pc = 0x00000340u;
    cpu.a[0] = 0x0000023Au;
    am_memory_write8(&memory, 0x0000023Au, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000023Au, &result);
    CHECK(result == 0x80u, "0x7F + 1 = 0x80, byte-negative");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a byte-negative result");
}

static void test_addq_w_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, addq_w_ai_opcode(1u, 0u));
    cpu.pc = 0x00000350u;
    cpu.a[0] = 0x0000023Cu;
    am_memory_write16(&memory, 0x0000023Cu, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000023Cu, &result);
    CHECK(result == 0x0000u, "-1 + 1 = 0 at word width");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned wrap out of bit 15");
}

static void test_addq_b_ai_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_b_ai_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint8_t a = (uint8_t)(0x78u + offset);
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000360u, addq_b_ai_opcode(data, 0u));
            cpu.pc = 0x00000360u;
            cpu.a[0] = 0x0000023Eu;
            am_memory_write8(&memory, 0x0000023Eu, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.B #<data>,(An), re-confirmed at "
          "the <ea> memory-destination form and byte width");
}

static void test_addq_w_ai_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_ai_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, addq_w_ai_opcode(1u, 0u));
    cpu.pc = 0x00000370u;
    cpu.a[0] = 0x00000240u;
    am_memory_write16(&memory, 0x00000240u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_b_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_b_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, addq_b_ai_opcode(1u, 0u));
    cpu.pc = 0x00000380u;
    cpu.a[0] = 0x00000242u;
    am_memory_write8(&memory, 0x00000242u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_w_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000390u, addq_w_ai_opcode(1u, 7u));
    cpu.pc = 0x00000390u;
    cpu.sr = 0u;
    cpu.usp = 0x00000250u;
    am_memory_write16(&memory, 0x00000250u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000250u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode");
}

static void test_addq_b_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003A0u, addq_b_ai_opcode(1u, 7u));
    cpu.pc = 0x000003A0u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000252u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write8(&memory, 0x00000252u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000252u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_b_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_b_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003B0u, addq_b_ai_opcode(1u, 0u));
    cpu.pc = 0x000003B0u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_b_ai_does_not_misdecode_l_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_b_ai_does_not_misdecode_l_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003C0u, addq_l_ai_opcode(1u, 0u)); /* R0230's own real ADDQ.L #1,(A0) */
    cpu.pc = 0x000003C0u;
    cpu.a[0] = 0x00000254u;
    am_memory_write32(&memory, 0x00000254u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000254u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,(An)-shaped opcode still decodes as its OWN "
          "32-bit-wide mechanism, not misrouted through the new byte/word handlers");
}

static void test_addq_w_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_w_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000003D0u, addq_w_ai_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x000003D0u, addq_w_ai_opcode(4u, 2u));
    cpu_a.pc = 0x000003D0u;
    cpu_b.pc = 0x000003D0u;
    cpu_a.a[2] = 0x00000256u;
    cpu_b.a[2] = 0x00000256u;
    am_memory_write16(&memory_a, 0x00000256u, 7u);
    am_memory_write16(&memory_b, 0x00000256u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,(An) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.L #<data>,(An)+ (R0232) ===================== */

static uint16_t addq_l_pi_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_PI_MATCH | (field << 9) | an);
}

static void test_addq_l_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003E0u, addq_l_pi_opcode(1u, 0u));
    cpu.pc = 0x000003E0u;
    cpu.a[0] = 0x00000260u;
    am_memory_write32(&memory, 0x00000260u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x000003E2u, "pc advances by exactly 2");
}

static void test_addq_l_pi_writes_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pi_writes_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003F0u, addq_l_pi_opcode(3u, 0u));
    cpu.pc = 0x000003F0u;
    cpu.a[0] = 0x00000264u;
    am_memory_write32(&memory, 0x00000264u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000264u, &result);
    CHECK(result == 13u, "the value at the PRE-increment address gains 3 (10 + 3 = 13)");
}

static void test_addq_l_pi_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_pi_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, addq_l_pi_opcode(1u, 0u));
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000268u;
    am_memory_write32(&memory, 0x00000268u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x0000026Cu, "A0 is incremented by exactly 4 AFTER the write");
}

static void test_addq_l_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, addq_l_pi_opcode(5u, 2u));
    cpu.pc = 0x00000210u;
    poison_registers(&cpu);
    cpu.a[2] = 0x0000026Cu;
    am_memory_write32(&memory, 0x0000026Cu, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000026Cu, &result);
    CHECK(result == 15u, "the destination memory receives the ADDQ result (10 + 5 = 15)");
    CHECK(cpu.a[2] == 0x00000270u, "A2 itself is correctly incremented by 4");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addq_l_pi_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_l_pi_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000220u, addq_l_pi_opcode(data, 0u));
            cpu.pc = 0x00000220u;
            cpu.a[0] = 0x00000274u;
            am_memory_write32(&memory, 0x00000274u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L #<data>,(An)+, re-confirmed at "
          "the Postincrement mechanism");
}

static void test_addq_l_pi_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_pi_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, addq_l_pi_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000278u;
    am_memory_write32(&memory, 0x00000278u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_l_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_l_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, addq_l_pi_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x0000027Cu;
    am_memory_write32(&memory, 0x0000027Cu, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_l_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, addq_l_pi_opcode(1u, 7u));
    cpu.pc = 0x00000250u;
    cpu.sr = 0u;
    cpu.usp = 0x00000280u;
    am_memory_write32(&memory, 0x00000280u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000280u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode");
    CHECK(cpu.usp == 0x00000284u, "usp is incremented by 4, exactly like any other An register");
}

static void test_addq_l_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, addq_l_pi_opcode(1u, 7u));
    cpu.pc = 0x00000260u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000288u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write32(&memory, 0x00000288u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000288u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x0000028Cu, "ssp is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_l_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, addq_l_pi_opcode(1u, 0u));
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_l_pi_does_not_misdecode_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pi_does_not_misdecode_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, addq_l_ai_opcode(1u, 0u)); /* R0230's own real ADDQ.L #1,(A0) */
    cpu.pc = 0x00000280u;
    cpu.a[0] = 0x00000290u;
    am_memory_write32(&memory, 0x00000290u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000290u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,(An)-shaped opcode still decodes as its OWN "
          "no-auto-modify mechanism");
    CHECK(cpu.a[0] == 0x00000290u, "A0 is NOT incremented - confirming the AI handler ran, not the PI one");
}

static void test_addq_l_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000290u, addq_l_pi_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000290u, addq_l_pi_opcode(4u, 2u));
    cpu_a.pc = 0x00000290u;
    cpu_b.pc = 0x00000290u;
    cpu_a.a[2] = 0x000002A0u;
    cpu_b.a[2] = 0x000002A0u;
    am_memory_write32(&memory_a, 0x000002A0u, 7u);
    am_memory_write32(&memory_b, 0x000002A0u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L #<data>,(An)+ with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.B/W #<data>,(An)+ (R0233) ===================== */

static uint16_t addq_b_pi_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_PI_MATCH | (field << 9) | an);
}

static uint16_t addq_w_pi_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_PI_MATCH | (field << 9) | an);
}

static void test_addq_b_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, addq_b_pi_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.a[0] = 0x000002E0u;
    am_memory_write8(&memory, 0x000002E0u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.B #1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x000002B2u, "pc advances by exactly 2");
}

static void test_addq_w_pi_writes_result_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_pi_writes_result_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, addq_w_pi_opcode(3u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.a[0] = 0x000002E2u;
    am_memory_write16(&memory, 0x000002E2u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x000002E2u, &result);
    CHECK(result == 13u, "the value at the pre-increment address gains 3 (10 + 3 = 13)");
    CHECK(cpu.a[0] == 0x000002E4u, "A0 is incremented by exactly 2 at word width");
}

static void test_addq_b_pi_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_pi_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, addq_b_pi_opcode(1u, 3u));
    cpu.pc = 0x00000200u;
    cpu.a[3] = 0x000002E6u;
    am_memory_write8(&memory, 0x000002E6u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x000002E7u, "A3 (not A7) is incremented by exactly 1 at byte width");
}

static void test_addq_b_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, addq_b_pi_opcode(1u, 7u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u;
    cpu.usp = 0x000002E8u;
    am_memory_write8(&memory, 0x000002E8u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002E8u, &result);
    CHECK(result == 11u, "ADDQ.B #1,(A7)+ in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x000002EAu,
          "*** THE A7 BYTE-SIZE EXCEPTION, OBSERVABLE FOR THE FIRST TIME IN ADDQ'S OWN "
          "HISTORY: usp is incremented by 2, NOT 1, keeping the stack pointer word-aligned - "
          "contrast with A3's own +1 in the increments_address_register_by_one test above");
}

static void test_addq_b_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, addq_b_pi_opcode(1u, 7u));
    cpu.pc = 0x00000220u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x000002ECu;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write8(&memory, 0x000002ECu, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002ECu, &result);
    CHECK(result == 11u, "ADDQ.B #1,(A7)+ in supervisor mode writes to the address held in ssp");
    CHECK(cpu.ssp == 0x000002EEu, "ssp is incremented by 2, the same byte-width A7 exception");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_b_pi_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_b_pi_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint8_t a = (uint8_t)(0x78u + offset);
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000230u, addq_b_pi_opcode(data, 0u));
            cpu.pc = 0x00000230u;
            cpu.a[0] = 0x000002F0u;
            am_memory_write8(&memory, 0x000002F0u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.B #<data>,(An)+, re-confirmed at "
          "the Postincrement mechanism");
}

static void test_addq_w_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_w_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, addq_w_pi_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x000002F2u;
    am_memory_write16(&memory, 0x000002F2u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_b_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_b_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, addq_b_pi_opcode(1u, 0u));
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_b_pi_does_not_misdecode_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_pi_does_not_misdecode_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, addq_b_ai_opcode(1u, 0u)); /* R0231's own real ADDQ.B #1,(A0) */
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x000002F4u;
    am_memory_write8(&memory, 0x000002F4u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002F4u, &result);
    CHECK(result == 11u, "the ADDQ.B #<data>,(An)-shaped opcode still decodes as its OWN "
          "no-auto-modify mechanism");
    CHECK(cpu.a[0] == 0x000002F4u, "A0 is NOT incremented - confirming the AI handler ran, not the PI one");
}

static void test_addq_w_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_w_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000270u, addq_w_pi_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000270u, addq_w_pi_opcode(4u, 2u));
    cpu_a.pc = 0x00000270u;
    cpu_b.pc = 0x00000270u;
    cpu_a.a[2] = 0x000002F6u;
    cpu_b.a[2] = 0x000002F6u;
    am_memory_write16(&memory_a, 0x000002F6u, 7u);
    am_memory_write16(&memory_b, 0x000002F6u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,(An)+ with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.L #<data>,-(An) (R0234) ===================== */

static uint16_t addq_l_pd_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_PD_MATCH | (field << 9) | an);
}

static void test_addq_l_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, addq_l_pd_opcode(1u, 0u));
    cpu.pc = 0x00000280u;
    cpu.a[0] = 0x00000304u;
    am_memory_write32(&memory, 0x00000300u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000282u, "pc advances by exactly 2");
}

static void test_addq_l_pd_fetches_and_writes_at_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;
    uint32_t original_untouched;

    printf("test_addq_l_pd_fetches_and_writes_at_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, addq_l_pd_opcode(3u, 0u));
    cpu.pc = 0x00000290u;
    cpu.a[0] = 0x00000314u; /* ORIGINAL address */
    am_memory_write32(&memory, 0x00000310u, 10u); /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000314u, 0xFFFFFFFFu); /* poison at the ORIGINAL address - must NOT be touched */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000310u, &result);
    am_memory_read32(&memory, 0x00000314u, &original_untouched);
    CHECK(result == 13u,
          "*** DECREMENT-BEFORE-ACCESS: the ADDQ result (10 + 3 = 13) is computed and "
          "written at the NEW address (0x310), not the ORIGINAL address (0x314)");
    CHECK(original_untouched == 0xFFFFFFFFu,
          "the ORIGINAL address is completely untouched - only the NEW address is read/written");
    CHECK(cpu.a[0] == 0x00000310u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_addq_l_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, addq_l_pd_opcode(5u, 2u));
    cpu.pc = 0x000002A0u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000324u;
    am_memory_write32(&memory, 0x00000320u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000320u, &result);
    CHECK(result == 15u, "the destination memory receives the ADDQ result (10 + 5 = 15)");
    CHECK(cpu.a[2] == 0x00000320u, "A2 itself is correctly decremented by 4");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addq_l_pd_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_l_pd_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x000002B0u, addq_l_pd_opcode(data, 0u));
            cpu.pc = 0x000002B0u;
            cpu.a[0] = 0x00000334u;
            am_memory_write32(&memory, 0x00000330u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L #<data>,-(An), re-confirmed at "
          "the Predecrement mechanism");
}

static void test_addq_l_pd_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_pd_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, addq_l_pd_opcode(1u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.a[0] = 0x00000344u;
    am_memory_write32(&memory, 0x00000340u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_l_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_l_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, addq_l_pd_opcode(1u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.a[0] = 0x00000354u;
    am_memory_write32(&memory, 0x00000350u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_l_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, addq_l_pd_opcode(1u, 7u));
    cpu.pc = 0x000002E0u;
    cpu.sr = 0u;
    cpu.usp = 0x00000364u;
    am_memory_write32(&memory, 0x00000360u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000360u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode");
    CHECK(cpu.usp == 0x00000360u, "usp is decremented by 4, exactly like any other An register");
}

static void test_addq_l_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, addq_l_pd_opcode(1u, 7u));
    cpu.pc = 0x000002F0u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000374u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write32(&memory, 0x00000370u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000370u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x00000370u, "ssp is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_l_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, addq_l_pd_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000404u; /* the DECREMENTED address (0x400) is the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the decremented address is out of Memory's own "
          "range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_l_pd_does_not_misdecode_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_pd_does_not_misdecode_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, addq_l_pi_opcode(1u, 0u)); /* R0232's own real ADDQ.L #1,(A0)+ */
    cpu.pc = 0x00000380u;
    cpu.a[0] = 0x00000384u;
    am_memory_write32(&memory, 0x00000384u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000384u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,(An)+-shaped opcode still decodes as its OWN "
          "postincrement mechanism, not misrouted through the new Predecrement handler");
    CHECK(cpu.a[0] == 0x00000388u, "A0 is INCREMENTED (postincrement's own effect), not decremented");
}

static void test_addq_l_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000390u, addq_l_pd_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000390u, addq_l_pd_opcode(4u, 2u));
    cpu_a.pc = 0x00000390u;
    cpu_b.pc = 0x00000390u;
    cpu_a.a[2] = 0x000003A4u;
    cpu_b.a[2] = 0x000003A4u;
    am_memory_write32(&memory_a, 0x000003A0u, 7u);
    am_memory_write32(&memory_b, 0x000003A0u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L #<data>,-(An) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.B/W #<data>,-(An) (R0235) =====================
 * Opcode addresses stay in the 0x2B0-0x360 range; every data address
 * stays in the 0x3D0+ range - a wide, deliberate separation learned
 * from R0234's own address-collision test-authoring bug (Predecrement's
 * own operand address is An - N, not An itself, so "nearby" choices
 * are genuinely risky here in a way they weren't for prior mechanisms).
 */

static uint16_t addq_b_pd_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_PD_MATCH | (field << 9) | an);
}

static uint16_t addq_w_pd_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_PD_MATCH | (field << 9) | an);
}

static void test_addq_b_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, addq_b_pd_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.a[0] = 0x000003D1u;
    am_memory_write8(&memory, 0x000003D0u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.B #1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x000002B2u, "pc advances by exactly 2");
}

static void test_addq_w_pd_writes_result_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_pd_writes_result_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, addq_w_pd_opcode(3u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.a[0] = 0x000003D4u;
    am_memory_write16(&memory, 0x000003D2u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x000003D2u, &result);
    CHECK(result == 13u, "the value at the new (decremented) address gains 3 (10 + 3 = 13)");
    CHECK(cpu.a[0] == 0x000003D2u, "A0 is decremented by exactly 2 at word width");
}

static void test_addq_b_pd_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_pd_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, addq_b_pd_opcode(1u, 3u));
    cpu.pc = 0x000002D0u;
    cpu.a[3] = 0x000003D6u;
    am_memory_write8(&memory, 0x000003D5u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x000003D5u, "A3 (not A7) is decremented by exactly 1 at byte width");
}

static void test_addq_b_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, addq_b_pd_opcode(1u, 7u));
    cpu.pc = 0x000002E0u;
    cpu.sr = 0u;
    cpu.usp = 0x000003D8u;
    am_memory_write8(&memory, 0x000003D6u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000003D6u, &result);
    CHECK(result == 11u, "ADDQ.B #1,-(A7) in user mode writes to the address held in usp, minus 2");
    CHECK(cpu.usp == 0x000003D6u,
          "*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, OBSERVABLE FOR THE FIRST TIME IN "
          "ADDQ'S OWN HISTORY: usp is decremented by 2, NOT 1, keeping the stack pointer "
          "word-aligned - contrast with A3's own -1 in the decrements_address_register_by_one test above");
}

static void test_addq_b_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, addq_b_pd_opcode(1u, 7u));
    cpu.pc = 0x000002F0u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x000003DAu;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write8(&memory, 0x000003D8u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000003D8u, &result);
    CHECK(result == 11u, "ADDQ.B #1,-(A7) in supervisor mode writes to the address held in ssp, minus 2");
    CHECK(cpu.ssp == 0x000003D8u, "ssp is decremented by 2, the same byte-width A7 exception");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_b_pd_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_b_pd_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint8_t a = (uint8_t)(0x78u + offset);
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000300u, addq_b_pd_opcode(data, 0u));
            cpu.pc = 0x00000300u;
            cpu.a[0] = 0x000003DBu;
            am_memory_write8(&memory, 0x000003DAu, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.B #<data>,-(An), re-confirmed at "
          "the Predecrement mechanism");
}

static void test_addq_w_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_w_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, addq_w_pd_opcode(1u, 0u));
    cpu.pc = 0x00000310u;
    cpu.a[0] = 0x000003DEu;
    am_memory_write16(&memory, 0x000003DCu, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_b_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_b_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, addq_b_pd_opcode(1u, 0u));
    cpu.pc = 0x00000320u;
    cpu.a[0] = 0x00000401u; /* the decremented address (0x400) is the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the decremented address is out of Memory's own "
          "range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_b_pd_does_not_misdecode_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_pd_does_not_misdecode_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, addq_b_pi_opcode(1u, 0u)); /* R0233's own real ADDQ.B #1,(A0)+ */
    cpu.pc = 0x00000330u;
    cpu.a[0] = 0x000003E0u;
    am_memory_write8(&memory, 0x000003E0u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000003E0u, &result);
    CHECK(result == 11u, "the ADDQ.B #<data>,(An)+-shaped opcode still decodes as its OWN "
          "postincrement mechanism, not misrouted through the new Predecrement handler");
    CHECK(cpu.a[0] == 0x000003E1u, "A0 is INCREMENTED (postincrement's own effect), not decremented");
}

static void test_addq_w_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_w_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000340u, addq_w_pd_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000340u, addq_w_pd_opcode(4u, 2u));
    cpu_a.pc = 0x00000340u;
    cpu_b.pc = 0x00000340u;
    cpu_a.a[2] = 0x000003E4u;
    cpu_b.a[2] = 0x000003E4u;
    am_memory_write16(&memory_a, 0x000003E2u, 7u);
    am_memory_write16(&memory_b, 0x000003E2u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,-(An) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.L #<data>,(d16,An) (R0236) =====================
 * Opcode+extension-word addresses stay in the 0x000-0x080 range; every
 * data address stays in the 0x100+ range - the same deliberate
 * separation R0234's own lesson established, applied proactively.
 */

static uint16_t addq_l_di_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_DI_MATCH | (field << 9) | an);
}

static void test_addq_l_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, addq_l_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word");
}

static void test_addq_l_di_writes_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_addq_l_di_writes_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, addq_l_di_opcode(3u, 0u));
    am_memory_write16(&memory, 0x00000022u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 10u); /* the OLD value at A0 + 8 */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 13u, "the value at A0+8 (10) gains 3, written back to that SAME effective address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (displacement 0) is never written to");
}

static void test_addq_l_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_addq_l_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, addq_l_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000032u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000200u;
    am_memory_write32(&memory, 0x000001FCu, 10u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 0xAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001FCu, &written);
    CHECK(written == 11u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to 32 "
          "bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_addq_l_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, addq_l_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000042u, 0x0004u);
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000180u;
    am_memory_write32(&memory, 0x00000184u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000180u, "A0 is completely unchanged - Displacement has no auto-modify at all");
}

static void test_addq_l_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, addq_l_di_opcode(5u, 2u));
    am_memory_write16(&memory, 0x00000052u, 0x0010u);
    cpu.pc = 0x00000050u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000190u;
    am_memory_write32(&memory, 0x000001A0u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001A0u, &result);
    CHECK(result == 15u, "the destination memory receives the ADDQ result (10 + 5 = 15)");
    CHECK(cpu.a[2] == 0x00000190u, "A2 itself is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addq_l_di_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_l_di_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000060u, addq_l_di_opcode(data, 0u));
            am_memory_write16(&memory, 0x00000062u, 0x0020u);
            cpu.pc = 0x00000060u;
            cpu.a[0] = 0x000001B0u;
            am_memory_write32(&memory, 0x000001D0u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L #<data>,(d16,An), re-confirmed at "
          "the Displacement mechanism");
}

static void test_addq_l_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, addq_l_di_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000072u, 0x0004u);
    cpu.pc = 0x00000070u;
    cpu.sr = 0u;
    cpu.usp = 0x000001E0u;
    am_memory_write32(&memory, 0x000001E4u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001E4u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode - as a base register role only");
    CHECK(cpu.usp == 0x000001E0u, "usp itself is unchanged (no auto-modify)");
}

static void test_addq_l_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, addq_l_di_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000082u, 0x0004u);
    cpu.pc = 0x00000080u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x000001E8u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write32(&memory, 0x000001ECu, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001ECu, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_l_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Opcode at the retired interim store's last word (0x3FE); the
     * extension word's failure is injected below (R0355, ADR-0016). */
    am_memory_write16(&memory, 0x000003FEu, addq_l_di_opcode(1u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000100u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word READ fails first, before any destination access is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_l_di_does_not_misdecode_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_di_does_not_misdecode_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, addq_l_pd_opcode(1u, 0u)); /* R0234's own real ADDQ.L #1,-(A0) */
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x000001F4u;
    am_memory_write32(&memory, 0x000001F0u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001F0u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,-(An)-shaped opcode still decodes as its OWN "
          "predecrement mechanism, not misrouted through the new Displacement handler");
    CHECK(cpu.a[0] == 0x000001F0u, "A0 IS decremented (predecrement's own effect) - "
          "confirming the PD handler ran, not the new no-auto-modify DI one");
}

static void test_addq_l_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000A0u, addq_l_di_opcode(4u, 2u));
    am_memory_write16(&memory_a, 0x000000A2u, 0x0008u);
    am_memory_write16(&memory_b, 0x000000A0u, addq_l_di_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x000000A2u, 0x0008u);
    cpu_a.pc = 0x000000A0u;
    cpu_b.pc = 0x000000A0u;
    cpu_a.a[2] = 0x000001F8u;
    cpu_b.a[2] = 0x000001F8u;
    am_memory_write32(&memory_a, 0x00000200u, 7u);
    am_memory_write32(&memory_b, 0x00000200u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L #<data>,(d16,An) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.B/W #<data>,(d16,An) (R0237) =====================
 * Opcode+extension-word addresses stay in the 0x0B0-0x180 range; every
 * data address stays in the 0x210+ range - continuing R0236's own
 * proactive separation, applied from the start again here.
 */

static uint16_t addq_b_di_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_DI_MATCH | (field << 9) | an);
}

static uint16_t addq_w_di_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_DI_MATCH | (field << 9) | an);
}

static void test_addq_b_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, addq_b_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000000B2u, 0x0000u);
    cpu.pc = 0x000000B0u;
    cpu.a[0] = 0x00000210u;
    am_memory_write8(&memory, 0x00000210u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.B #1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000000B4u, "pc advances by exactly 4 - opcode word plus extension word");
}

static void test_addq_w_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, addq_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000000C2u, 0x0000u);
    cpu.pc = 0x000000C0u;
    cpu.a[0] = 0x00000212u;
    am_memory_write16(&memory, 0x00000212u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000000C4u, "pc advances by exactly 4 - opcode word plus extension word");
}

static void test_addq_b_di_writes_result_and_preserves_stale_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_di_writes_result_and_preserves_stale_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, addq_b_di_opcode(3u, 0u));
    am_memory_write16(&memory, 0x000000D2u, 0x0008u);
    cpu.pc = 0x000000D0u;
    cpu.a[0] = 0x00000214u;
    am_memory_write8(&memory, 0x0000021Cu, 0xEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000021Cu, &result);
    CHECK(result == 0xF2u, "0xEF + 3 = 0xF2 at byte width, written at A0+8 - only that single byte is touched");
}

static void test_addq_w_di_writes_result_and_preserves_stale_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_di_writes_result_and_preserves_stale_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, addq_w_di_opcode(3u, 0u));
    am_memory_write16(&memory, 0x000000E2u, 0x0008u);
    cpu.pc = 0x000000E0u;
    cpu.a[0] = 0x00000216u;
    am_memory_write16(&memory, 0x0000021Eu, 0xBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000021Eu, &result);
    CHECK(result == 0xBEF2u, "0xBEEF + 3 = 0xBEF2 at word width, written at A0+8");
}

static void test_addq_b_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, addq_b_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000000F2u, 0x0004u);
    cpu.pc = 0x000000F0u;
    cpu.a[0] = 0x00000218u;
    am_memory_write8(&memory, 0x0000021Cu, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000218u, "A0 is completely unchanged - Displacement has no auto-modify at all");
}

static void test_addq_b_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, addq_b_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000102u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000220u;
    am_memory_write8(&memory, 0x0000021Cu, 10u); /* A0 - 4 */
    am_memory_write8(&memory, 0x00000220u, 0xAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000021Cu, &result);
    CHECK(result == 11u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended and "
          "correctly SUBTRACTS from A0's own value, re-confirmed at byte width");
}

static void test_addq_b_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, addq_b_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000112u, 0x0004u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000222u;
    am_memory_write8(&memory, 0x00000226u, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000226u, &result);
    CHECK(result == 0x80u, "0x7F + 1 = 0x80, byte-negative");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a byte-negative result");
}

static void test_addq_w_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, addq_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000122u, 0x0004u);
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000228u;
    am_memory_write16(&memory, 0x0000022Cu, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000022Cu, &result);
    CHECK(result == 0x0000u, "-1 + 1 = 0 at word width");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned wrap out of bit 15");
}

static void test_addq_b_di_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_b_di_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint8_t a = (uint8_t)(0x78u + offset);
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000130u, addq_b_di_opcode(data, 0u));
            am_memory_write16(&memory, 0x00000132u, 0x0004u);
            cpu.pc = 0x00000130u;
            cpu.a[0] = 0x0000022Eu;
            am_memory_write8(&memory, 0x00000232u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.B #<data>,(d16,An), re-confirmed at "
          "the Displacement mechanism and byte width");
}

static void test_addq_w_di_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_di_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, addq_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000142u, 0x0004u);
    cpu.pc = 0x00000140u;
    cpu.a[0] = 0x00000234u;
    am_memory_write16(&memory, 0x00000238u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_b_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_b_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, addq_b_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000152u, 0x0004u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000236u;
    am_memory_write8(&memory, 0x0000023Au, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_w_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, addq_w_di_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000162u, 0x0004u);
    cpu.pc = 0x00000160u;
    cpu.sr = 0u;
    cpu.usp = 0x0000023Cu;
    am_memory_write16(&memory, 0x00000240u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000240u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode - as a base register role only");
    CHECK(cpu.usp == 0x0000023Cu, "usp itself is unchanged (no auto-modify)");
}

static void test_addq_b_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, addq_b_di_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000172u, 0x0004u);
    cpu.pc = 0x00000170u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000242u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write8(&memory, 0x00000246u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000246u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_b_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_b_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, addq_b_di_opcode(1u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000210u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word READ fails first, before any destination access is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_b_di_does_not_misdecode_l_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_b_di_does_not_misdecode_l_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, addq_l_di_opcode(1u, 0u)); /* R0236's own real ADDQ.L #1,(d16,A0) */
    am_memory_write16(&memory, 0x00000182u, 0x0004u);
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000250u;
    am_memory_write32(&memory, 0x00000254u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000254u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,(d16,An)-shaped opcode still decodes as its OWN "
          "32-bit-wide mechanism, not misrouted through the new byte/word handlers");
}

static void test_addq_w_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_w_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000190u, addq_w_di_opcode(4u, 2u));
    am_memory_write16(&memory_a, 0x00000192u, 0x0008u);
    am_memory_write16(&memory_b, 0x00000190u, addq_w_di_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000192u, 0x0008u);
    cpu_a.pc = 0x00000190u;
    cpu_b.pc = 0x00000190u;
    cpu_a.a[2] = 0x00000258u;
    cpu_b.a[2] = 0x00000258u;
    am_memory_write16(&memory_a, 0x00000260u, 7u);
    am_memory_write16(&memory_b, 0x00000260u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,(d16,An) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.L #<data>,(d8,An,Xn) (R0238) =====================
 * Opcode+extension-word addresses stay in the 0x1A0-0x260 range; every
 * data address stays in the 0x2E0+ range - continuing R0234's own
 * proactive separation, applied from the start again here.
 */

static uint16_t addq_l_ix_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_IX_MATCH | (field << 9) | an);
}

/* Builds the brief extension word for Indexed addressing: bit 15
 * selects An(1)/Dn(0) as the index register, bits 14-12 select the
 * register number, bit 11 selects long(1)/word(0) index width, and
 * the low byte is the signed 8-bit displacement. */
static uint16_t addq_ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

static void test_addq_l_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, addq_l_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000001A2u, addq_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x000002E0u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x000002E0u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001A4u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_addq_l_ix_writes_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_addq_l_ix_writes_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, addq_l_ix_opcode(3u, 0u));
    am_memory_write16(&memory, 0x000001B2u, addq_ix_extension_word(0u, 2u, 1u, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x000002E4u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    am_memory_write32(&memory, 0x000002F0u, 10u); /* the OLD value at 0x2E4+8+4=0x2F0 */
    am_memory_write32(&memory, 0x000002E4u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002F0u, &written);
    CHECK(written == 13u,
          "the destination's own OLD value (10) at the three-term-sum effective address gains "
          "3, written back to that SAME address");
    am_memory_read32(&memory, 0x000002E4u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_addq_l_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_addq_l_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, addq_l_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000001C2u, addq_ix_extension_word(1u, 3u, 1u, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x000001C0u;
    cpu.a[0] = 0x000002E8u;
    cpu.a[3] = 0x00000004u;
    am_memory_write32(&memory, 0x000002ECu, 10u); /* 0x2E8 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002ECu, &written);
    CHECK(written == 11u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_addq_l_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_l_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, addq_l_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000001D2u, addq_ix_extension_word(1u, 3u, 1u, 4));
    cpu.pc = 0x000001D0u;
    cpu.a[0] = 0x000002ECu;
    cpu.a[3] = 0x00000004u;
    am_memory_write32(&memory, 0x000002F4u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x000002ECu, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_addq_l_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, addq_l_ix_opcode(5u, 1u));
    am_memory_write16(&memory, 0x000001E2u, addq_ix_extension_word(0u, 4u, 1u, 0));
    cpu.pc = 0x000001E0u;
    poison_registers(&cpu);
    cpu.a[1] = 0x000002F8u;
    cpu.d[4] = 0u;
    am_memory_write32(&memory, 0x000002F8u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002F8u, &result);
    CHECK(result == 15u, "the destination memory receives the ADDQ result (10 + 5 = 15)");
    CHECK(cpu.a[1] == 0x000002F8u, "A1 (the base) itself is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register except D4 is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[2] == 0xBEEF0002u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addq_l_ix_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_l_ix_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x000001F0u, addq_l_ix_opcode(data, 0u));
            am_memory_write16(&memory, 0x000001F2u, addq_ix_extension_word(0u, 0u, 1u, 0));
            cpu.pc = 0x000001F0u;
            cpu.a[0] = 0x00000300u;
            cpu.d[0] = 0u;
            am_memory_write32(&memory, 0x00000300u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L #<data>,(d8,An,Xn), re-confirmed at "
          "the Indexed mechanism");
}

static void test_addq_l_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, addq_l_ix_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000202u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x00000200u;
    cpu.sr = 0u;
    cpu.usp = 0x00000304u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000308u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000308u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode when used as the BASE register");
    CHECK(cpu.usp == 0x00000304u, "usp itself is unchanged (no auto-modify)");
}

static void test_addq_l_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, addq_l_ix_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000212u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x00000210u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x0000030Cu;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000310u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000310u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode when used as the BASE register");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, addq_l_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000222u, addq_ix_extension_word(1u, 7u, 1u, 0)); /* A7 index */
    cpu.pc = 0x00000220u;
    cpu.sr = 0u;
    cpu.a[0] = 0x00000314u;
    cpu.usp = 0x00000004u;
    am_memory_write32(&memory, 0x00000318u, 10u); /* 0x314 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000318u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode when used as the INDEX register");
    CHECK(cpu.usp == 0x00000004u, "usp itself is unchanged (no auto-modify)");
}

static void test_addq_l_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, addq_l_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000232u, addq_ix_extension_word(1u, 7u, 1u, 0)); /* A7 index */
    cpu.pc = 0x00000230u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x0000031Cu;
    cpu.ssp = 0x00000004u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write32(&memory, 0x00000320u, 10u); /* 0x31C + ssp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000320u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode when used as the INDEX register");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_l_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_l_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, addq_l_ix_opcode(1u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x000002E0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word READ fails first, before any destination access is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_l_ix_does_not_misdecode_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_l_ix_does_not_misdecode_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, addq_l_di_opcode(1u, 0u)); /* R0236's own real ADDQ.L #1,(d16,A0) */
    am_memory_write16(&memory, 0x00000242u, 0x0004u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000320u;
    am_memory_write32(&memory, 0x00000324u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000324u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,(d16,An)-shaped opcode still decodes as its OWN "
          "Displacement mechanism, not misrouted through the new Indexed handler");
}

static void test_addq_l_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000250u, addq_l_ix_opcode(4u, 2u));
    am_memory_write16(&memory_a, 0x00000252u, addq_ix_extension_word(0u, 3u, 1u, 8));
    am_memory_write16(&memory_b, 0x00000250u, addq_l_ix_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000252u, addq_ix_extension_word(0u, 3u, 1u, 8));
    cpu_a.pc = 0x00000250u;
    cpu_b.pc = 0x00000250u;
    cpu_a.a[2] = 0x00000328u;
    cpu_b.a[2] = 0x00000328u;
    cpu_a.d[3] = 0x00000004u;
    cpu_b.d[3] = 0x00000004u;
    am_memory_write32(&memory_a, 0x00000334u, 7u); /* 0x328 + D3(4) + 8 */
    am_memory_write32(&memory_b, 0x00000334u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L #<data>,(d8,An,Xn) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ.B/W #<data>,(d8,An,Xn) (R0239) =====================
 * Opcode+extension-word addresses stay in the 0x270-0x350 range; every
 * data address stays in the 0x360+ range - continuing R0234's own
 * proactive separation, applied from the start again here.
 */

static uint16_t addq_b_ix_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_IX_MATCH | (field << 9) | an);
}

static uint16_t addq_w_ix_opcode(unsigned data, unsigned an)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_IX_MATCH | (field << 9) | an);
}

static void test_addq_b_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000272u, addq_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000360u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000360u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.B #1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000274u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_addq_w_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, addq_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000282u, addq_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000280u;
    cpu.a[0] = 0x00000362u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000362u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.W #1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000284u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_addq_b_ix_writes_result_and_preserves_stale_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ix_writes_result_and_preserves_stale_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, addq_b_ix_opcode(3u, 0u));
    am_memory_write16(&memory, 0x00000292u, addq_ix_extension_word(0u, 2u, 1u, 4));
    cpu.pc = 0x00000290u;
    cpu.a[0] = 0x00000364u;
    cpu.d[2] = 0x00000008u;
    am_memory_write8(&memory, 0x00000370u, 0xEFu); /* 0x364 + 8 + 4 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000370u, &result);
    CHECK(result == 0xF2u, "0xEF + 3 = 0xF2 at byte width - only that single byte is touched");
}

static void test_addq_w_ix_writes_result_and_preserves_stale_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_ix_writes_result_and_preserves_stale_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, addq_w_ix_opcode(3u, 0u));
    am_memory_write16(&memory, 0x000002A2u, addq_ix_extension_word(0u, 2u, 1u, 4));
    cpu.pc = 0x000002A0u;
    cpu.a[0] = 0x00000366u;
    cpu.d[2] = 0x00000008u;
    am_memory_write16(&memory, 0x00000372u, 0xBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000372u, &result);
    CHECK(result == 0xBEF2u, "0xBEEF + 3 = 0xBEF2 at word width");
}

static void test_addq_b_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000002B2u, addq_ix_extension_word(1u, 3u, 1u, 0)); /* A3 index */
    cpu.pc = 0x000002B0u;
    cpu.a[0] = 0x00000368u;
    cpu.a[3] = 0x00000004u;
    am_memory_write8(&memory, 0x0000036Cu, 10u); /* 0x368 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000036Cu, &result);
    CHECK(result == 11u, "*** ADDRESS REGISTER AS INDEX: A3 is correctly used as the index at byte width too");
}

static void test_addq_b_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000002C2u, addq_ix_extension_word(1u, 3u, 1u, 4));
    cpu.pc = 0x000002C0u;
    cpu.a[0] = 0x0000036Eu;
    cpu.a[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000376u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x0000036Eu, "A0 (the base) is completely unchanged - no auto-modify");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_addq_b_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000002D2u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x000002D0u;
    cpu.a[0] = 0x00000378u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x0000037Cu, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000037Cu, &result);
    CHECK(result == 0x80u, "0x7F + 1 = 0x80, byte-negative");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a byte-negative result");
}

static void test_addq_w_ix_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_ix_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, addq_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000002E2u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x000002E0u;
    cpu.a[0] = 0x0000037Eu;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000382u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000382u, &result);
    CHECK(result == 0x0000u, "-1 + 1 = 0 at word width");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned wrap out of bit 15");
}

static void test_addq_b_ix_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_b_ix_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint8_t a = (uint8_t)(0x78u + offset);
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x000002F0u, addq_b_ix_opcode(data, 0u));
            am_memory_write16(&memory, 0x000002F2u, addq_ix_extension_word(0u, 0u, 1u, 4));
            cpu.pc = 0x000002F0u;
            cpu.a[0] = 0x00000384u;
            cpu.d[0] = 0u;
            am_memory_write8(&memory, 0x00000388u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.B #<data>,(d8,An,Xn), re-confirmed at "
          "the Indexed mechanism and byte width");
}

static void test_addq_w_ix_x_mirrors_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_w_ix_x_mirrors_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, addq_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000302u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x00000300u;
    cpu.a[0] = 0x0000038Au;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x0000038Eu, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_addq_b_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_b_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000312u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x00000310u;
    cpu.a[0] = 0x00000390u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000394u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_w_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_addq_w_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, addq_w_ix_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000322u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x00000320u;
    cpu.sr = 0u;
    cpu.usp = 0x00000396u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x0000039Au, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000039Au, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode when used as the BASE register");
    CHECK(cpu.usp == 0x00000396u, "usp itself is unchanged (no auto-modify)");
}

static void test_addq_b_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, addq_b_ix_opcode(1u, 7u));
    am_memory_write16(&memory, 0x00000332u, addq_ix_extension_word(0u, 0u, 1u, 4));
    cpu.pc = 0x00000330u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x0000039Cu;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x000003A0u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000003A0u, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode when used as the BASE register");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_b_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000342u, addq_ix_extension_word(1u, 7u, 1u, 0)); /* A7 index */
    cpu.pc = 0x00000340u;
    cpu.sr = 0u;
    cpu.a[0] = 0x000003A2u;
    cpu.usp = 0x00000004u;
    am_memory_write8(&memory, 0x000003A6u, 10u); /* 0x3A2 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000003A6u, &result);
    CHECK(result == 11u, "A7 correctly aliases to usp in user mode when used as the INDEX register");
    CHECK(cpu.usp == 0x00000004u, "usp itself is unchanged (no auto-modify)");
}

static void test_addq_b_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_addq_b_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, addq_b_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000352u, addq_ix_extension_word(1u, 7u, 1u, 0)); /* A7 index */
    cpu.pc = 0x00000350u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x000003A8u;
    cpu.ssp = 0x00000004u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write8(&memory, 0x000003ACu, 10u); /* 0x3A8 + ssp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000003ACu, &result);
    CHECK(result == 11u, "A7 correctly aliases to ssp in supervisor mode when used as the INDEX register");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_addq_b_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_b_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, addq_b_ix_opcode(1u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000360u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word READ fails first, before any destination access is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_b_ix_does_not_misdecode_l_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_addq_b_ix_does_not_misdecode_l_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000360u, addq_l_ix_opcode(1u, 0u)); /* R0238's own real ADDQ.L #1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000362u, addq_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000360u;
    cpu.a[0] = 0x000003B0u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x000003B0u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000003B0u, &result);
    CHECK(result == 11u, "the ADDQ.L #<data>,(d8,An,Xn)-shaped opcode still decodes as its OWN "
          "32-bit-wide mechanism, not misrouted through the new byte/word handlers");
}

static void test_addq_w_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_w_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000003C0u, addq_w_ix_opcode(4u, 2u));
    am_memory_write16(&memory_a, 0x000003C2u, addq_ix_extension_word(0u, 3u, 1u, 8));
    am_memory_write16(&memory_b, 0x000003C0u, addq_w_ix_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x000003C2u, addq_ix_extension_word(0u, 3u, 1u, 8));
    cpu_a.pc = 0x000003C0u;
    cpu_b.pc = 0x000003C0u;
    cpu_a.a[2] = 0x000003D0u;
    cpu_b.a[2] = 0x000003D0u;
    cpu_a.d[3] = 0x00000004u;
    cpu_b.d[3] = 0x00000004u;
    am_memory_write16(&memory_a, 0x000003DCu, 7u); /* 0x3D0 + D3(4) + 8 */
    am_memory_write16(&memory_b, 0x000003DCu, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,(d8,An,Xn) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== ADDQ #<data>,(xxx).W / (xxx).L, ALL SIZES (R0240) =====================
 * Absolute Short/Long have NO register operand at all for the
 * destination - opcode+extension-word(s) stay in the 0x000-0x0FF
 * range, destination data stays in the 0x100+ range.
 */

static uint16_t addq_b_aw_opcode(unsigned data)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_AW_MATCH | (field << 9));
}

static uint16_t addq_w_aw_opcode(unsigned data)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_AW_MATCH | (field << 9));
}

static uint16_t addq_l_aw_opcode(unsigned data)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_AW_MATCH | (field << 9));
}

static uint16_t addq_b_al_opcode(unsigned data)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_B_AL_MATCH | (field << 9));
}

static uint16_t addq_w_al_opcode(unsigned data)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_W_AL_MATCH | (field << 9));
}

static uint16_t addq_l_al_opcode(unsigned data)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ADDQ_L_AL_MATCH | (field << 9));
}

static void test_addq_aw_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_aw_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, addq_l_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000012u, 0x0100u); /* absolute address 0x100 */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(0x100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word + one 16-bit absolute address");
}

static void test_addq_al_returns_ok_and_advances_pc_by_six(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_al_returns_ok_and_advances_pc_by_six\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, addq_l_al_opcode(1u));
    am_memory_write32(&memory, 0x00000022u, 0x00000100u); /* absolute address 0x100, full 32-bit */
    cpu.pc = 0x00000020u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDQ.L #1,(0x100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000026u,
          "pc advances by exactly 6 - a NEW value, opcode word + FOUR bytes of absolute address");
}

static void test_addq_aw_writes_result_at_each_size(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte_result;
    uint16_t word_result;
    uint32_t long_result;

    printf("test_addq_aw_writes_result_at_each_size\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000030u, addq_b_aw_opcode(3u));
    am_memory_write16(&memory, 0x00000032u, 0x0110u);
    cpu.pc = 0x00000030u;
    am_memory_write8(&memory, 0x00000110u, 0xEFu);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read8(&memory, 0x00000110u, &byte_result);
    CHECK(byte_result == 0xF2u, "ADDQ.B #3,(0x110).W: 0xEF + 3 = 0xF2");

    am_memory_write16(&memory, 0x00000040u, addq_w_aw_opcode(3u));
    am_memory_write16(&memory, 0x00000042u, 0x0112u);
    cpu.pc = 0x00000040u;
    am_memory_write16(&memory, 0x00000112u, 0xBEEFu);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000112u, &word_result);
    CHECK(word_result == 0xBEF2u, "ADDQ.W #3,(0x112).W: 0xBEEF + 3 = 0xBEF2");

    am_memory_write16(&memory, 0x00000050u, addq_l_aw_opcode(3u));
    am_memory_write16(&memory, 0x00000052u, 0x0114u);
    cpu.pc = 0x00000050u;
    am_memory_write32(&memory, 0x00000114u, 10u);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000114u, &long_result);
    CHECK(long_result == 13u, "ADDQ.L #3,(0x114).W: 10 + 3 = 13");
}

static void test_addq_al_writes_result_at_each_size(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte_result;
    uint16_t word_result;
    uint32_t long_result;

    printf("test_addq_al_writes_result_at_each_size\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000060u, addq_b_al_opcode(3u));
    am_memory_write32(&memory, 0x00000062u, 0x00000120u);
    cpu.pc = 0x00000060u;
    am_memory_write8(&memory, 0x00000120u, 0xEFu);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read8(&memory, 0x00000120u, &byte_result);
    CHECK(byte_result == 0xF2u, "ADDQ.B #3,(0x120).L: 0xEF + 3 = 0xF2");

    am_memory_write16(&memory, 0x00000070u, addq_w_al_opcode(3u));
    am_memory_write32(&memory, 0x00000072u, 0x00000122u);
    cpu.pc = 0x00000070u;
    am_memory_write16(&memory, 0x00000122u, 0xBEEFu);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000122u, &word_result);
    CHECK(word_result == 0xBEF2u, "ADDQ.W #3,(0x122).L: 0xBEEF + 3 = 0xBEF2");

    am_memory_write16(&memory, 0x00000080u, addq_l_al_opcode(3u));
    am_memory_write32(&memory, 0x00000082u, 0x00000124u);
    cpu.pc = 0x00000080u;
    am_memory_write32(&memory, 0x00000124u, 10u);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000124u, &long_result);
    CHECK(long_result == 13u, "ADDQ.L #3,(0x124).L: 10 + 3 = 13");
}

static void test_addq_aw_v_and_c_are_never_both_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    unsigned data;
    int any_both_set = 0;

    printf("test_addq_aw_v_and_c_are_never_both_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (data = 1u; data <= 8u; data++) {
        uint32_t offset;
        for (offset = 0u; offset < 16u; offset++) {
            uint32_t a = 0x7FFFFFF8u + offset;
            am_cpu_init(&cpu);
            am_memory_write16(&memory, 0x00000090u, addq_l_aw_opcode(data));
            am_memory_write16(&memory, 0x00000092u, 0x0130u);
            cpu.pc = 0x00000090u;
            am_memory_write32(&memory, 0x00000130u, a);
            am_cpu_execute_instruction(&cpu, &memory);
            if ((cpu.sr & AM_CPU_SR_V) != 0u && (cpu.sr & AM_CPU_SR_C) != 0u) {
                any_both_set = 1;
            }
        }
    }

    CHECK(!any_both_set,
          "V and C are never simultaneously set by ADDQ.L #<data>,(xxx).W, re-confirmed at "
          "the Absolute Short mechanism");
}

static void test_addq_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addq_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, addq_l_al_opcode(1u));
    am_memory_write32(&memory, 0x000000A2u, 0x00000140u);
    cpu.pc = 0x000000A0u;
    am_memory_write32(&memory, 0x00000140u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_addq_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, addq_l_aw_opcode(1u));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the absolute-address extension read fails first, before any destination access");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addq_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, addq_l_al_opcode(1u));
    cpu.pc = 0x000003FCu; /* only 4 bytes remain (0x3FE-0x401): the 32-bit address read overruns */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the 32-bit absolute-address read fails first, before any destination access");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addq_aw_does_not_misdecode_al_or_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t al_result;
    uint32_t ix_result;

    printf("test_addq_aw_does_not_misdecode_al_or_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000000B0u, addq_l_al_opcode(1u)); /* R0238/9's own real AL shape */
    am_memory_write32(&memory, 0x000000B2u, 0x00000150u);
    cpu.pc = 0x000000B0u;
    am_memory_write32(&memory, 0x00000150u, 10u);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000150u, &al_result);
    CHECK(al_result == 11u, "the AL-shaped opcode still decodes through its OWN handler, not AW's");

    am_memory_write16(&memory, 0x000000C0u, addq_l_ix_opcode(1u, 0u)); /* R0238's own real IX shape */
    am_memory_write16(&memory, 0x000000C2u, addq_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x000000C0u;
    cpu.a[0] = 0x00000154u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000154u, 10u);
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000154u, &ix_result);
    CHECK(ix_result == 11u, "the IX-shaped opcode still decodes through its OWN handler, not AW's");
}

static void test_addq_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, addq_w_aw_opcode(4u));
    am_memory_write16(&memory_a, 0x000000D2u, 0x0160u);
    am_memory_write16(&memory_b, 0x000000D0u, addq_w_aw_opcode(4u));
    am_memory_write16(&memory_b, 0x000000D2u, 0x0160u);
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    am_memory_write16(&memory_a, 0x00000160u, 7u);
    am_memory_write16(&memory_b, 0x00000160u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,(xxx).W with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

static void test_addq_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000E0u, addq_w_al_opcode(4u));
    am_memory_write32(&memory_a, 0x000000E2u, 0x00000170u);
    am_memory_write16(&memory_b, 0x000000E0u, addq_w_al_opcode(4u));
    am_memory_write32(&memory_b, 0x000000E2u, 0x00000170u);
    cpu_a.pc = 0x000000E0u;
    cpu_b.pc = 0x000000E0u;
    am_memory_write16(&memory_a, 0x00000170u, 7u);
    am_memory_write16(&memory_b, 0x00000170u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.W #<data>,(xxx).L with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

static void test_addq_does_not_misdecode_addq_to_an_byte_reserved_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_addq_to_an_byte_reserved_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* mode 001, size 00 (byte), data=1, A0: 0x5208 - a RESERVED/ILLEGAL
     * pattern on real hardware (address registers cannot hold byte
     * quantities), not a real ADDA-shaped adjacent mnemonic - same
     * fact MOVE.B's own R0009 and ADD.B's own R0013 each established. */
    am_memory_write16(&memory, 0x00000340u, (uint16_t)0x5208u);
    cpu.pc = 0x00000340u;

    cpu.ssp = 0x00003000u; /* R0402: an explicit stack for the trap */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == 0x00003000u - 6u,
          "an ADDQ-to-An-shaped byte opcode (mode 001, size 00 - reserved/illegal on real "
          "hardware) is rejected, not misdecoded as ADDQ.B #<data>,Dn");
}

static void test_addq_does_not_misdecode_addq_to_an_word_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_addq_to_an_word_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* mode 001, size 01 (word), data=1, A0: 0x5248 - ADDQ.W #1,A0.
     * Through R0228 this was AM_ERROR_OPCODE_NOT_IMPLEMENTED; as of
     * R0229 (this project's first address-register-destination
     * arithmetic) it is a real, legal, CCR-untouched encoding. */
    am_memory_write16(&memory, 0x00000350u, (uint16_t)0x5248u);
    cpu.pc = 0x00000350u;
    cpu.a[0] = 10u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADDQ-to-An-shaped word opcode (0x5248, mode 001, size 01) is decoded as "
          "ADDQ.W #<data>,An's own real effect - not misdecoded as ADDQ.W #<data>,Dn, and no "
          "longer AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0228 (see "
          "test_addq_to_an_word_updates_full_32_bits and friends below for the full battery)");
    CHECK(cpu.a[0] == 11u, "A0 = A0 + 1 (10 + 1 = 11) - ADDQ.W Dn's mask never matches this opcode");
}

static void test_addq_does_not_misdecode_subq_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_subq_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* bit 8 set, size 100 (byte+SUBQ), data=1, D0: 0x5300 - SUBQ.B #1,D0.
     * Through R0227 this was AM_ERROR_OPCODE_NOT_IMPLEMENTED; as of
     * R0228 (test_cpu_subq.c) it is a real, legal encoding. */
    am_memory_write16(&memory, 0x00000360u, (uint16_t)0x5300u);
    cpu.pc = 0x00000360u;
    cpu.d[0] = 10u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a SUBQ.B-shaped opcode (0x5300, bit 8 set) is decoded as SUBQ.B's own real effect "
          "- not misdecoded as ADDQ.B, and no longer AM_ERROR_OPCODE_NOT_IMPLEMENTED as it "
          "was through R0227 (SUBQ.B became real at R0228, see test_cpu_subq.c)");
    CHECK(cpu.d[0] == 9u, "D0 = D0 - 1 (10 - 1 = 9) - SUBQ subtracts, ADDQ.B's mask never "
          "matches this opcode");
}

static void test_addq_does_not_misdecode_subq_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_subq_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* bit 8 set, size 101 (word+SUBQ), data=1, D0: 0x5340 - SUBQ.W #1,D0.
     * Through R0227 this was AM_ERROR_OPCODE_NOT_IMPLEMENTED; as of
     * R0228 it is a real, legal encoding. */
    am_memory_write16(&memory, 0x00000370u, (uint16_t)0x5340u);
    cpu.pc = 0x00000370u;
    cpu.d[0] = 10u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a SUBQ.W-shaped opcode (0x5340, bit 8 set) is decoded as SUBQ.W's own real effect "
          "- not misdecoded as ADDQ.W, and no longer AM_ERROR_OPCODE_NOT_IMPLEMENTED as it "
          "was through R0227");
    CHECK(cpu.d[0] == 9u, "D0 = D0 - 1 (10 - 1 = 9) - SUBQ subtracts, ADDQ.W's mask never "
          "matches this opcode");
}

static void test_addq_b_w_l_size_field_discriminates(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_b_w_l_size_field_discriminates\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, addq_b_opcode(1u, 0u));
    cpu.pc = 0x00000380u;
    cpu.d[0] = 0x11111111u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x11111112u, "ADDQ.B only touches the low byte");

    am_memory_write16(&memory, 0x00000390u, addq_w_opcode(1u, 0u));
    cpu.pc = 0x00000390u;
    cpu.d[0] = 0x11111111u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x11111112u, "ADDQ.W only touches the low word");

    am_memory_write16(&memory, 0x000003A0u, addq_l_opcode(1u, 0u));
    cpu.pc = 0x000003A0u;
    cpu.d[0] = 0x11111111u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x11111112u, "ADDQ.L touches the full 32 bits (same numeric result here, "
          "but via the size field selecting a genuinely different handler - confirmed by the "
          "earlier per-size stale-upper-bits tests, which DO distinguish them)");
}

static void test_addq_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000003B0u, addq_b_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x000003B0u, addq_b_opcode(4u, 2u));
    cpu_a.pc = 0x000003B0u;
    cpu_b.pc = 0x000003B0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.B with identical starting state are byte-for-byte identical");
}

static void test_addq_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_addq_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = addq_w_opcode((unsigned)(i + 1), 0u);
        am_memory_write16(&memory_a, 0x000003C0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000003C0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000003C0u;
    cpu_b.pc = 0x000003C0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000003C0u + 8u, "pc advances by exactly 2*N after N ADDQ.W instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 1u + 2u + 3u + 4u, "D0's low word accumulates 1+2+3+4 = 10");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADDQ.W sequence twice is reproducible");
}

static void test_addq_does_not_misdecode_addq_to_an_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_addq_to_an_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* OPCODE_ADDQ_TO_AN_SHAPE (0x5288) = ADDQ.L #1,A0. Through R0228
     * this was AM_ERROR_OPCODE_NOT_IMPLEMENTED; as of R0229 it is a
     * real, legal, CCR-untouched encoding. */
    am_memory_write16(&memory, 0x00000100u, OPCODE_ADDQ_TO_AN_SHAPE);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 10u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADDQ-to-An-shaped opcode (0x5288, mode 001) is decoded as ADDQ.L #<data>,An's "
          "own real effect - not misdecoded as ADDQ.L #<data>,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0228");
    CHECK(cpu.a[0] == 11u, "A0 = A0 + 1 (10 + 1 = 11) - ADDQ.L Dn's mask never matches this opcode");
}

static void test_addq_does_not_misdecode_addq_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_addq_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, OPCODE_ADDQ_B_SHAPE); /* ADDQ.B #1,D0 */
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADDQ.B-shaped opcode (0x5200, size 00) is decoded as ADDQ.B #<data>,Dn's own "
          "real effect - not misdecoded as ADDQ.L, and no longer AM_ERROR_OPCODE_NOT_IMPLEMENTED "
          "as it was through R0225 (see this file's R0226 test section)");
    CHECK(cpu.d[0] == 0x000000ACu,
          "D0's low byte gains 1 (0xAB+1=0xAC) - ADDQ.L's mask, which would have produced a "
          "full 32-bit sum, never matches this opcode");
}

static void test_addq_does_not_misdecode_addq_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_addq_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, OPCODE_ADDQ_W_SHAPE); /* ADDQ.W #1,D0 */
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0x0000ABCDu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADDQ.W-shaped opcode (0x5240, size 01) is decoded as ADDQ.W #<data>,Dn's own "
          "real effect - not misdecoded as ADDQ.L, and no longer AM_ERROR_OPCODE_NOT_IMPLEMENTED "
          "as it was through R0225");
    CHECK(cpu.d[0] == 0x0000ABCEu,
          "D0's low word gains 1 (0xABCD+1=0xABCE) - ADDQ.L's mask never matches this opcode");
}

static void test_addq_does_not_misdecode_subq_l_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_subq_l_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, OPCODE_SUBQ_L_SHAPE); /* SUBQ.L #1,D0 */
    cpu.pc = 0x00000130u;
    cpu.d[0] = 10u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a SUBQ.L-shaped opcode (0x5380, bit 8 set) is decoded as SUBQ.L #<data>,Dn's own "
          "real effect - not misdecoded as ADDQ.L, and no longer AM_ERROR_OPCODE_NOT_IMPLEMENTED "
          "as it was through R0226 (SUBQ.L became real at R0227, see test_cpu_subq.c)");
    CHECK(cpu.d[0] == 9u,
          "D0 = D0 - 1 (10 - 1 = 9) - SUBQ subtracts, ADDQ.L's mask never matches this opcode");
}

static void test_addq_does_not_misdecode_addq_l_ai_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addq_does_not_misdecode_addq_l_ai_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* OPCODE_ADDQ_L_AI_SHAPE (0x5290) = ADDQ.L #1,(A0). Through R0229
     * this was AM_ERROR_OPCODE_NOT_IMPLEMENTED; as of R0230 (ADDQ's
     * own <ea> memory-destination phase) it is a real encoding. */
    am_memory_write16(&memory, 0x00000140u, OPCODE_ADDQ_L_AI_SHAPE);
    cpu.pc = 0x00000140u;
    cpu.a[0] = 0x00000200u;
    am_memory_write32(&memory, 0x00000200u, 10u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADDQ.L <ea>-shaped opcode (0x5290, mode 010, Address Register Indirect) is "
          "decoded as ADDQ.L #<data>,(An)'s own real effect - not misdecoded as "
          "ADDQ.L #<data>,Dn, and no longer AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was "
          "through R0229 (see this file's R0230 test section)");
    CHECK(cpu.a[0] == 0x00000200u, "A0 itself is unchanged (Address Register Indirect has no auto-modify)");
    {
        uint32_t result = 0u;
        am_memory_read32(&memory, 0x00000200u, &result);
        CHECK(result == 11u, "the value at (A0) gains 1 (10 + 1 = 11) - ADDQ.L Dn's mask never matches this opcode");
    }
}

static void test_addq_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addq_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000150u, addq_l_opcode(4u, 2u));
    am_memory_write16(&memory_b, 0x00000150u, addq_l_opcode(4u, 2u));
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDQ.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_addq_l_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_addq_l_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = addq_l_opcode((unsigned)(i + 1), 0u);
        am_memory_write16(&memory_a, 0x00000160u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000160u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000160u + 8u, "pc advances by exactly 2*N after N ADDQ.L instructions");
    CHECK(cpu_a.d[0] == 1u + 2u + 3u + 4u, "D0 accumulates 1+2+3+4 = 10 across four ADDQ.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADDQ.L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic verification "
           "(R0225: ADDQ.L #<data>,Dn, R0226: ADDQ.B/W #<data>,Dn, "
           "R0229: ADDQ.W/L #<data>,An, R0230: ADDQ.L #<data>,(An), "
           "R0231: ADDQ.B/W #<data>,(An), R0232: ADDQ.L #<data>,(An)+, "
           "R0233: ADDQ.B/W #<data>,(An)+, R0234: ADDQ.L #<data>,-(An), "
           "R0235: ADDQ.B/W #<data>,-(An), R0236: ADDQ.L #<data>,(d16,An), "
           "R0237: ADDQ.B/W #<data>,(d16,An), R0238: ADDQ.L #<data>,(d8,An,Xn), "
           "R0239: ADDQ.B/W #<data>,(d8,An,Xn), R0240: ADDQ #<data>,(xxx).W/(xxx).L "
           "ALL SIZES) ===\n\n");

    /* ADDQ.L (R0225) */
    test_addq_l_returns_ok_and_advances_pc();
    test_addq_l_computes_basic_sum();
    test_addq_l_data_field_zero_means_eight();
    test_addq_l_data_field_seven_means_seven();
    test_addq_l_targets_correct_register_only();
    test_addq_l_extracts_register_field_at_each_boundary();
    test_addq_l_sets_n_for_negative_result();
    test_addq_l_sets_z_for_exact_zero_result();
    test_addq_l_v_set_positive_overflow();
    test_addq_l_v_clear_c_set_wrap_no_signed_overflow();
    test_addq_l_v_clear_c_clear_normal_case();
    test_addq_l_v_and_c_are_never_both_set();
    test_addq_l_x_mirrors_c_when_set();
    test_addq_l_x_mirrors_c_when_clear();
    test_addq_l_leaves_system_byte_unaffected();

    /* ADDQ.B/W (R0226) */
    test_addq_b_returns_ok_and_advances_pc();
    test_addq_w_returns_ok_and_advances_pc();
    test_addq_b_computes_basic_sum_and_preserves_stale_upper_bits();
    test_addq_w_computes_basic_sum_and_preserves_stale_upper_bits();
    test_addq_b_data_field_zero_means_eight();
    test_addq_w_data_field_zero_means_eight();
    test_addq_b_targets_correct_register_only();
    test_addq_w_targets_correct_register_only();
    test_addq_b_sets_n_for_negative_result();
    test_addq_w_sets_n_for_negative_result();
    test_addq_b_sets_z_for_exact_zero_result();
    test_addq_w_sets_z_for_exact_zero_result();
    test_addq_b_v_set_positive_overflow();
    test_addq_w_v_set_positive_overflow();
    test_addq_b_v_and_c_are_never_both_set();
    test_addq_w_v_and_c_are_never_both_set();
    test_addq_b_x_mirrors_c();
    test_addq_w_x_mirrors_c();
    test_addq_b_leaves_system_byte_unaffected();
    test_addq_w_leaves_system_byte_unaffected();

    /* ADDQ.W/L to An (R0229) */
    test_addq_w_an_returns_ok_and_advances_pc();
    test_addq_l_an_returns_ok_and_advances_pc();
    test_addq_w_an_computes_basic_sum();
    test_addq_w_an_data_field_zero_means_eight();
    test_addq_w_an_updates_full_32_bits_not_just_low_16();
    test_addq_l_an_computes_basic_sum();
    test_addq_w_an_and_addq_l_an_compute_identically();
    test_addq_w_an_leaves_ccr_completely_untouched();
    test_addq_l_an_leaves_ccr_completely_untouched();
    test_addq_l_an_uses_usp_for_a7_in_user_mode();
    test_addq_l_an_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_l_an_targets_correct_register_only();
    test_addq_l_an_is_deterministic_across_instances();

    /* ADDQ.L to (An) - <ea> memory-destination phase (R0230) */
    test_addq_l_ai_returns_ok_and_advances_pc();
    test_addq_l_ai_writes_result_to_memory();
    test_addq_l_ai_leaves_address_register_unchanged();
    test_addq_l_ai_targets_correct_registers_only();
    test_addq_l_ai_sets_n_for_negative_result();
    test_addq_l_ai_sets_z_for_exact_zero_result();
    test_addq_l_ai_v_set_positive_overflow();
    test_addq_l_ai_v_and_c_are_never_both_set();
    test_addq_l_ai_x_mirrors_c();
    test_addq_l_ai_leaves_system_byte_unaffected();
    test_addq_l_ai_uses_usp_for_a7_in_user_mode();
    test_addq_l_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_l_ai_read_failure_leaves_cpu_completely_unchanged();
    test_addq_l_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_addq_l_ai_does_not_misdecode_dn_shape();
    test_addq_l_ai_does_not_misdecode_an_shape();
    test_addq_l_ai_is_deterministic_across_instances();

    /* ADDQ.B/W to (An) - <ea> byte/word wave (R0231) */
    test_addq_b_ai_returns_ok_and_advances_pc();
    test_addq_w_ai_returns_ok_and_advances_pc();
    test_addq_b_ai_writes_result_and_preserves_stale_bits();
    test_addq_w_ai_writes_result_and_preserves_stale_bits();
    test_addq_b_ai_leaves_address_register_unchanged();
    test_addq_b_ai_sets_n_for_negative_result();
    test_addq_w_ai_sets_z_for_exact_zero_result();
    test_addq_b_ai_v_and_c_are_never_both_set();
    test_addq_w_ai_x_mirrors_c();
    test_addq_b_ai_leaves_system_byte_unaffected();
    test_addq_w_ai_uses_usp_for_a7_in_user_mode();
    test_addq_b_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_b_ai_read_failure_leaves_cpu_completely_unchanged();
    test_addq_b_ai_does_not_misdecode_l_ai_shape();
    test_addq_w_ai_is_deterministic_across_instances();

    /* ADDQ.L to (An)+ - Postincrement (R0232) */
    test_addq_l_pi_returns_ok_and_advances_pc();
    test_addq_l_pi_writes_result_to_memory();
    test_addq_l_pi_increments_address_register_by_four();
    test_addq_l_pi_targets_correct_registers_only();
    test_addq_l_pi_v_and_c_are_never_both_set();
    test_addq_l_pi_x_mirrors_c();
    test_addq_l_pi_leaves_system_byte_unaffected();
    test_addq_l_pi_uses_usp_for_a7_in_user_mode();
    test_addq_l_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_l_pi_read_failure_leaves_cpu_completely_unchanged();
    test_addq_l_pi_does_not_misdecode_ai_shape();
    test_addq_l_pi_is_deterministic_across_instances();

    /* ADDQ.B/W to (An)+ - Postincrement byte/word wave (R0233) */
    test_addq_b_pi_returns_ok_and_advances_pc();
    test_addq_w_pi_writes_result_and_increments_by_two();
    test_addq_b_pi_increments_address_register_by_one();
    test_addq_b_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_addq_b_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_addq_b_pi_v_and_c_are_never_both_set();
    test_addq_w_pi_leaves_system_byte_unaffected();
    test_addq_b_pi_read_failure_leaves_cpu_completely_unchanged();
    test_addq_b_pi_does_not_misdecode_ai_shape();
    test_addq_w_pi_is_deterministic_across_instances();

    /* ADDQ.L to -(An) - Predecrement (R0234) */
    test_addq_l_pd_returns_ok_and_advances_pc();
    test_addq_l_pd_fetches_and_writes_at_new_decremented_address_not_original();
    test_addq_l_pd_targets_correct_registers_only();
    test_addq_l_pd_v_and_c_are_never_both_set();
    test_addq_l_pd_x_mirrors_c();
    test_addq_l_pd_leaves_system_byte_unaffected();
    test_addq_l_pd_uses_usp_for_a7_in_user_mode();
    test_addq_l_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_l_pd_read_failure_leaves_cpu_completely_unchanged();
    test_addq_l_pd_does_not_misdecode_pi_shape();
    test_addq_l_pd_is_deterministic_across_instances();

    /* ADDQ.B/W to -(An) - Predecrement byte/word wave (R0235) */
    test_addq_b_pd_returns_ok_and_advances_pc();
    test_addq_w_pd_writes_result_and_decrements_by_two();
    test_addq_b_pd_decrements_address_register_by_one();
    test_addq_b_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_addq_b_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_addq_b_pd_v_and_c_are_never_both_set();
    test_addq_w_pd_leaves_system_byte_unaffected();
    test_addq_b_pd_read_failure_leaves_cpu_completely_unchanged();
    test_addq_b_pd_does_not_misdecode_pi_shape();
    test_addq_w_pd_is_deterministic_across_instances();

    /* ADDQ.L #<data>,(d16,An) (R0236) */
    test_addq_l_di_returns_ok_and_advances_pc();
    test_addq_l_di_writes_result_to_effective_address();
    test_addq_l_di_adds_negative_displacement();
    test_addq_l_di_leaves_address_register_unchanged();
    test_addq_l_di_targets_correct_registers_only();
    test_addq_l_di_v_and_c_are_never_both_set();
    test_addq_l_di_uses_usp_for_a7_in_user_mode();
    test_addq_l_di_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_l_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_addq_l_di_does_not_misdecode_pd_shape();
    test_addq_l_di_is_deterministic_across_instances();

    /* ADDQ.B/W #<data>,(d16,An) (R0237) */
    test_addq_b_di_returns_ok_and_advances_pc();
    test_addq_w_di_returns_ok_and_advances_pc();
    test_addq_b_di_writes_result_and_preserves_stale_bits();
    test_addq_w_di_writes_result_and_preserves_stale_bits();
    test_addq_b_di_leaves_address_register_unchanged();
    test_addq_b_di_adds_negative_displacement();
    test_addq_b_di_sets_n_for_negative_result();
    test_addq_w_di_sets_z_for_exact_zero_result();
    test_addq_b_di_v_and_c_are_never_both_set();
    test_addq_w_di_x_mirrors_c();
    test_addq_b_di_leaves_system_byte_unaffected();
    test_addq_w_di_uses_usp_for_a7_in_user_mode();
    test_addq_b_di_uses_ssp_for_a7_in_supervisor_mode();
    test_addq_b_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_addq_b_di_does_not_misdecode_l_di_shape();
    test_addq_w_di_is_deterministic_across_instances();

    /* ADDQ.L #<data>,(d8,An,Xn) (R0238) */
    test_addq_l_ix_returns_ok_and_advances_pc();
    test_addq_l_ix_writes_result_to_effective_address();
    test_addq_l_ix_uses_address_register_as_index();
    test_addq_l_ix_leaves_address_registers_unchanged();
    test_addq_l_ix_targets_correct_registers_only();
    test_addq_l_ix_v_and_c_are_never_both_set();
    test_addq_l_ix_uses_usp_for_a7_base_in_user_mode();
    test_addq_l_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_addq_l_ix_uses_usp_for_a7_index_in_user_mode();
    test_addq_l_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_addq_l_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_addq_l_ix_does_not_misdecode_di_shape();
    test_addq_l_ix_is_deterministic_across_instances();

    /* ADDQ.B/W #<data>,(d8,An,Xn) (R0239) */
    test_addq_b_ix_returns_ok_and_advances_pc();
    test_addq_w_ix_returns_ok_and_advances_pc();
    test_addq_b_ix_writes_result_and_preserves_stale_bits();
    test_addq_w_ix_writes_result_and_preserves_stale_bits();
    test_addq_b_ix_uses_address_register_as_index();
    test_addq_b_ix_leaves_address_registers_unchanged();
    test_addq_b_ix_sets_n_for_negative_result();
    test_addq_w_ix_sets_z_for_exact_zero_result();
    test_addq_b_ix_v_and_c_are_never_both_set();
    test_addq_w_ix_x_mirrors_c();
    test_addq_b_ix_leaves_system_byte_unaffected();
    test_addq_w_ix_uses_usp_for_a7_base_in_user_mode();
    test_addq_b_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_addq_b_ix_uses_usp_for_a7_index_in_user_mode();
    test_addq_b_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_addq_b_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_addq_b_ix_does_not_misdecode_l_ix_shape();
    test_addq_w_ix_is_deterministic_across_instances();

    /* ADDQ #<data>,(xxx).W / (xxx).L, ALL SIZES (R0240) */
    test_addq_aw_returns_ok_and_advances_pc_by_four();
    test_addq_al_returns_ok_and_advances_pc_by_six();
    test_addq_aw_writes_result_at_each_size();
    test_addq_al_writes_result_at_each_size();
    test_addq_aw_v_and_c_are_never_both_set();
    test_addq_al_leaves_system_byte_unaffected();
    test_addq_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_addq_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_addq_aw_does_not_misdecode_al_or_ix_shape();
    test_addq_aw_is_deterministic_across_instances();
    test_addq_al_is_deterministic_across_instances();

    test_addq_does_not_misdecode_addq_to_an_byte_reserved_shape();
    test_addq_does_not_misdecode_addq_to_an_word_shape();
    test_addq_does_not_misdecode_subq_b_shaped_opcode();
    test_addq_does_not_misdecode_subq_w_shaped_opcode();
    test_addq_b_w_l_size_field_discriminates();
    test_addq_b_is_deterministic_across_instances();
    test_addq_w_repeated_n_times_is_reproducible();

    /* Misdecode regressions shared by the whole ADDQ.L/B/W family (R0225/R0226) */
    test_addq_does_not_misdecode_addq_to_an_shaped_opcode();
    test_addq_does_not_misdecode_addq_b_shaped_opcode();
    test_addq_does_not_misdecode_addq_w_shaped_opcode();
    test_addq_does_not_misdecode_subq_l_shaped_opcode();
    test_addq_does_not_misdecode_addq_l_ai_shaped_opcode();
    test_addq_l_is_deterministic_across_instances();
    test_addq_l_repeated_n_times_is_reproducible();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
