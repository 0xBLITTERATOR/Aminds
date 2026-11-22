/*
 * test_cpu_cmp.c
 *
 * Host-Side Automated Validation for the CMP Dn,Dn mnemonic family:
 * R0012 (CPU Arithmetic, CMP.L Dn,Dn) and R0015 (CPU Arithmetic,
 * CMP.B/W Dn,Dn) both contribute test functions to this single file -
 * one file per mnemonic, matching the precedent test_cpu_add.c and
 * test_cpu_sub.c set for ADD.L/B/W (R0010/R0013) and SUB.L/B/W
 * (R0011/R0014). Same tiny dependency-free [PASS]/[FAIL] style as
 * every prior test_cpu_*.c file. NULL/uninitialized-argument handling
 * is opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * R0015 note: two R0012 tests - test_cmp_does_not_misdecode_cmp_b_shaped_opcode
 * and test_cmp_does_not_misdecode_cmp_w_shaped_opcode - are UPDATED
 * (not deleted) this Release: their opcodes (0xB000/0xB040) were
 * R0012's own "not yet implemented" misdecode-regression opcodes and
 * are now real, legal CMP.B D0,D0 / CMP.W D0,D0 encodings. This is
 * the sharpest version of the pattern seen three times now
 * (R0013/ADD.B-W, R0014/SUB.B-W): D0 compared to itself is always
 * equal (Z set) and - CMP's own defining property (R0012) - NOTHING
 * is ever modified, not even to a computed value the way SUB.B/W's
 * always-zero case still involved a write. Both tests keep their
 * original names and purpose but now assert the opcode produces its
 * OWN real effect rather than AM_ERROR_OPCODE_NOT_IMPLEMENTED -
 * planned, Gate-0-anticipated correction, not an unplanned Gate-4
 * discovery - see
 * releases/R0015_CPU_Cmp_Byte_Word/R0015_CPU_Cmp_Byte_Word.md,
 * Section 2.
 *
 * V/C formulas are reused verbatim from SUB.L's (same underlying
 * subtraction) but re-verified independently here, not assumed
 * correct by inheritance - see
 * releases/R0012_CPU_Cmp_Long/specs/cmp_semantics.md.
 *
 * R0018 note: test_cmp_does_not_misdecode_opmode_100_shaped_opcode
 * (constant OPCODE_CMP_OPMODE_100_SHAPE = 0xB100) is UPDATED this
 * Release too, but unlike every prior occurrence of this pattern
 * (R0013/R0014/R0015, all within a mnemonic's own file), this is the
 * first CROSS-MNEMONIC case: 0xB100 becomes real not because CMP
 * implements anything new, but because EOR.B Dn,Dn (a different
 * mnemonic, sharing only the top nibble 0xB) does. Same treatment:
 * name kept, purpose kept, assertion updated from
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED to the real EOR.B self-XOR-to-zero
 * effect - see
 * releases/R0018_CPU_Logical_Eor_Byte_Word/R0018_CPU_Logical_Eor_Byte_Word.md,
 * Section 2.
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

/* CMPA.L-shaped opcode (opmode 111, dst=A0, src=D0 direct): 0xB1C0.
 * A genuinely different mnemonic (compare against an address
 * register, different CCR behavior) living at a different opmode
 * value entirely - must not be misdecoded as CMP.L Dn,Dn. */
#define OPCODE_CMPA_L_SHAPE ((uint16_t)0xB1C0u)

/* CMPA.W-shaped opcode (opmode 011, dst=A0, src=D0 direct): 0xB0C0.
 * CMP.W's own adjacency check - R0015's analogue to R0012's CMPA.L
 * regression. CMP.B has no equivalent: CMPA.B does not exist. */
#define OPCODE_CMPA_W_SHAPE ((uint16_t)0xB0C0u)

/* Opmode 100 (dst=D0,src=D0, mode=000): 0xB100. R0016/R0017 both
 * flagged this constant's original "CMPM's territory" framing as
 * imprecise and deferred the fix to whichever Release actually
 * implements EOR.B - R0018. The precise fact: this is EOR.B Dn,Dn's
 * own real opcode (EOR D0,D0 at byte size) - top nibble 0xB is shared
 * by CMP/CMPA/CMPM/EOR, and opmode 100 at mode-000 belongs to EOR.B,
 * not to CMP.L or to any legal CMPM encoding (CMPM requires
 * postincrement addressing, mode 001, never mode 000). This file's
 * own test below now asserts EOR.B's real self-XOR-to-zero effect
 * instead of AM_ERROR_OPCODE_NOT_IMPLEMENTED - the session's first
 * "own regression opcode now real" correction that crosses mnemonics
 * (this is CMP's file; EOR is a different mnemonic entirely). See
 * releases/R0018_CPU_Logical_Eor_Byte_Word/R0018_CPU_Logical_Eor_Byte_Word.md,
 * Section 2. The same mask shape covers every CMP size, so this is
 * still only tested once here regardless of CMP.B/W/L. */
#define OPCODE_CMP_OPMODE_100_SHAPE ((uint16_t)0xB100u)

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

static uint16_t cmp_opcode(uint16_t match, unsigned dst, unsigned src)
{
    return (uint16_t)(match | (dst << 9) | src);
}

static uint16_t cmp_l_opcode(unsigned dst, unsigned src)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_L_DN_DN_MATCH, dst, src);
}

static uint16_t cmp_b_opcode(unsigned dst, unsigned src)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_B_DN_DN_MATCH, dst, src);
}

static uint16_t cmp_w_opcode(unsigned dst, unsigned src)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_W_DN_DN_MATCH, dst, src);
}

static uint16_t cmp_l_ai_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_L_AI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_b_ai_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_B_AI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_w_ai_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_W_AI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_l_pi_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_L_PI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_b_pi_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_B_PI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_w_pi_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_W_PI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_l_pd_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_L_PD_DN_MATCH, dst, src_an);
}

static uint16_t cmp_b_pd_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_B_PD_DN_MATCH, dst, src_an);
}

static uint16_t cmp_w_pd_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_W_PD_DN_MATCH, dst, src_an);
}

static uint16_t cmp_l_di_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_L_DI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_b_di_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_B_DI_DN_MATCH, dst, src_an);
}

static uint16_t cmp_w_di_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_W_DI_DN_MATCH, dst, src_an);
}

static uint16_t ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

static uint16_t cmp_l_ix_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_L_IX_DN_MATCH, dst, src_an);
}

static uint16_t cmp_b_ix_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_B_IX_DN_MATCH, dst, src_an);
}

static uint16_t cmp_w_ix_opcode(unsigned dst, unsigned src_an)
{
    return cmp_opcode(AM_CPU_OPCODE_CMP_W_IX_DN_MATCH, dst, src_an);
}

static uint16_t cmp_l_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_b_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_B_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_w_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_W_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_l_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_b_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_B_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_w_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_W_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_l_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_b_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_B_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_w_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_W_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_l_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_b_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_B_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_w_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_W_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_l_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_b_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_B_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t cmp_w_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_W_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static void test_cmp_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_cmp_does_not_modify_destination_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_modify_destination_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 10u,
          "D1 (destination) is completely unchanged - the defining new property: "
          "CMP.L computes a result purely to set flags and never stores it, "
          "unlike every prior instruction back to MOVEQ");
}

static void test_cmp_does_not_modify_source_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_modify_source_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is unchanged");
}

static void test_cmp_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, cmp_l_opcode(2, 5));
    cpu.pc = 0x00000040u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D2 (the 'destination' field) - "
          "stronger than SUB's 'targets correct registers only', since CMP never writes any");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2, computed for flags only */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the (discarded) comparison result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero comparison result");
    CHECK(cpu.d[1] == 3u, "D1 still unchanged despite N/Z being computed");
}

static void test_cmp_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u; /* different registers, equal values */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: equal values compare as zero difference");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
    CHECK(cpu.d[1] == 5u, "D1 still unchanged");
}

static void test_cmp_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 0x7FFFFFFFu;
    cpu.d[0] = 0xFFFFFFFFu; /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive - negative would overflow into a negative-looking result "
          "(same formula as SUB.L's, independently re-verified)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow would occur");
    CHECK(cpu.d[1] == 0x7FFFFFFFu, "D1 unchanged despite the overflow/borrow computation");
}

static void test_cmp_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 0x80000000u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive would overflow positive");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80000000 is not unsigned-less-than 1");
}

static void test_cmp_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, cmp_l_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - V and C remain independently computed");
}

static void test_cmp_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, cmp_l_opcode(1, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary comparison");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary comparison");
}

static void test_cmp_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, cmp_l_opcode(1, 0));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* would set C/borrow if this were SUB.L */
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u,
          "X stays set - CMP.L does NOT mirror C into X the way SUB.L does, "
          "even though C itself is set");
}

static void test_cmp_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, cmp_l_opcode(1, 0));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_cmp_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, cmp_l_opcode(1, 0));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L");
}

static void test_cmp_same_register_source_and_destination_sets_z_and_modifies_nothing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_same_register_source_and_destination_sets_z_and_modifies_nothing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, cmp_l_opcode(3, 3)); /* CMP.L D3,D3 */
    cpu.pc = 0x000000E0u;
    cpu.d[3] = 0x9ABCDEF0u; /* any value */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "CMP.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: any value compared to itself is equal");
    CHECK(cpu.d[3] == 0x9ABCDEF0u,
          "D3 is completely unchanged - unlike SUB.L D3,D3, which always WRITES zero, "
          "CMP.L D3,D3 modifies nothing at all, not even to zero");
    CHECK(cpu.pc == 0x000000E2u, "pc still advances by exactly 2");
}

static void test_cmp_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x000000F0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_does_not_misdecode_cmp_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_cmp_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmp_b_opcode(0, 0)); /* CMP.B D0,D0 = 0xB000 */
    cpu.pc = 0x00000100u;
    cpu.d[0] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMP.B-shaped opcode (0xB000, opmode 000) is decoded as CMP.B Dn,Dn's own "
          "real effect - not misdecoded as CMP.L Dn,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0012-R0014 "
          "(see this file's header comment)");
    CHECK(cpu.d[0] == 0x000000ABu,
          "D0 is completely unchanged - CMP.B D0,D0 compares D0 against itself and "
          "modifies nothing at all, not even a computed value");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: D0's low byte compared to itself is equal");
}

static void test_cmp_does_not_misdecode_cmp_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_cmp_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, cmp_w_opcode(0, 0)); /* CMP.W D0,D0 = 0xB040 */
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0x0000ABCDu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMP.W-shaped opcode (0xB040, opmode 001) is decoded as CMP.W Dn,Dn's own "
          "real effect - not misdecoded as CMP.L Dn,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0012-R0014");
    CHECK(cpu.d[0] == 0x0000ABCDu,
          "D0 is completely unchanged - CMP.W D0,D0 compares D0 against itself and "
          "modifies nothing at all");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: D0's low word compared to itself is equal");
}

static void test_cmp_does_not_misdecode_opmode_100_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_opmode_100_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, OPCODE_CMP_OPMODE_100_SHAPE);
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0x000000ABu; /* poison value - EOR D0,D0 at byte width is always exactly zero */

    /* R0018 correction: 0xB100 is not rejected - it is EOR.B Dn,Dn's own
     * real opcode (EOR D0,D0), not a CMP.L misdecode risk at all. See
     * this file's OPCODE_CMP_OPMODE_100_SHAPE comment above. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "0xB100 is EOR.B Dn,Dn's own real opcode (EOR D0,D0), not rejected - "
          "confirmed from CMP's own side too, not just test_cpu_eor.c's");
    CHECK(cpu.d[0] == 0x00000000u,
          "D0's low byte is exactly zero - self-XOR at byte width, the same fact "
          "test_eor_b_same_register_source_and_destination_always_zeroes proves");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for the guaranteed zero result");
}

static void test_cmp_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000130u, cmp_l_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000130u, cmp_l_opcode(4, 2));
    cpu_a.pc = 0x00000130u;
    cpu_b.pc = 0x00000130u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_cmp_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000140u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000140u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000140u;
    cpu_b.pc = 0x00000140u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000140u + 8u, "pc advances by exactly 2*N after N CMP.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L sequence twice is reproducible");
}

/* ===================== CMP.B (R0015) ===================== */

static void test_cmp_b_does_not_modify_destination_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_does_not_modify_destination_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, cmp_b_opcode(1, 0));
    cpu.pc = 0x00000150u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 10u, "D1 (destination) is completely unchanged - CMP.B never stores");
}

static void test_cmp_b_does_not_modify_source_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_does_not_modify_source_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, cmp_b_opcode(1, 0));
    cpu.pc = 0x00000160u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is unchanged");
}

static void test_cmp_b_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, cmp_b_opcode(2, 5));
    cpu.pc = 0x00000170u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D2 (the 'destination' field) - "
          "the source's/destination's stale upper bits are never at risk since nothing "
          "is ever written");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, cmp_b_opcode(7, 0));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 5u;
    cpu.d[7] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "dst=7,src=0: D7's low byte compares equal to D0's (fields not mixed)");
    CHECK(cpu.d[7] == 5u && cpu.d[0] == 5u, "neither register is modified");
}

static void test_cmp_b_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, cmp_b_opcode(0, 7));
    cpu.pc = 0x00000190u;
    cpu.d[7] = 5u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "dst=0,src=7: D0's low byte compares equal to D7's (mirrored endpoint)");
}

static void test_cmp_b_source_stale_upper_bits_do_not_affect_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_source_stale_upper_bits_do_not_affect_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000001A0u;
    cpu.d[1] = 0x0000000Au;
    cpu.d[0] = 0xFFFFFF0Au; /* upper 24 bits "look negative", low byte matches D1's */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "Z is set: only the source's low byte (0x0A) participates - its stale upper "
          "bits never affect the comparison");
    CHECK(cpu.d[0] == 0xFFFFFF0Au && cpu.d[1] == 0x0000000Au, "neither register is modified");
}

static void test_cmp_b_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000001B0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2 at byte width, computed for flags only */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the discarded byte comparison result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero comparison");
}

static void test_cmp_b_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000001C0u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: equal byte values compare as zero difference");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
}

static void test_cmp_b_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000001D0u;
    cpu.d[1] = 0x0000007Fu;
    cpu.d[0] = 0x000000FFu; /* -1 as a byte */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative would overflow into a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow would occur");
    CHECK(cpu.d[1] == 0x0000007Fu, "D1 unchanged despite the overflow/borrow computation");
}

static void test_cmp_b_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000001E0u;
    cpu.d[1] = 0x00000080u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive would overflow positive");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80 is not unsigned-less-than 1");
}

static void test_cmp_b_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000001F0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5 - V/C stay independent");
}

static void test_cmp_b_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, cmp_b_opcode(1, 0));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary byte comparison");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary byte comparison");
}

static void test_cmp_b_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_b_opcode(1, 0));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* would set C/borrow */
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B does not mirror C into X");
}

static void test_cmp_b_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, cmp_b_opcode(1, 0));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_cmp_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, cmp_b_opcode(1, 0));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B");
}

static void test_cmp_b_same_register_source_and_destination_sets_z_and_modifies_nothing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_same_register_source_and_destination_sets_z_and_modifies_nothing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, cmp_b_opcode(3, 3)); /* CMP.B D3,D3 */
    cpu.pc = 0x00000240u;
    cpu.d[3] = 0x9ABCDEF0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "CMP.B D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: any byte compared to itself is equal");
    CHECK(cpu.d[3] == 0x9ABCDEF0u, "D3 is completely unchanged");
    CHECK(cpu.pc == 0x00000242u, "pc still advances by exactly 2");
}

static void test_cmp_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000250u, cmp_b_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000250u, cmp_b_opcode(4, 2));
    cpu_a.pc = 0x00000250u;
    cpu_b.pc = 0x00000250u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B with identical starting state "
          "are byte-for-byte identical");
}

static void test_cmp_b_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000260u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000260u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000260u;
    cpu_b.pc = 0x00000260u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000260u + 8u, "pc advances by exactly 2*N after N CMP.B instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B sequence twice is reproducible");
}

/* ===================== CMP.W (R0015) ===================== */

static void test_cmp_w_does_not_modify_destination_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_does_not_modify_destination_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000270u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 10u, "D1 (destination) is completely unchanged - CMP.W never stores");
}

static void test_cmp_w_does_not_modify_source_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_does_not_modify_source_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000280u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is unchanged");
}

static void test_cmp_w_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, cmp_w_opcode(2, 5));
    cpu.pc = 0x00000290u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D2 (the 'destination' field)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, cmp_w_opcode(7, 0));
    cpu.pc = 0x000002A0u;
    cpu.d[0] = 5u;
    cpu.d[7] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "dst=7,src=0: D7's low word compares equal to D0's (fields not mixed)");
    CHECK(cpu.d[7] == 5u && cpu.d[0] == 5u, "neither register is modified");
}

static void test_cmp_w_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, cmp_w_opcode(0, 7));
    cpu.pc = 0x000002B0u;
    cpu.d[7] = 5u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "dst=0,src=7: D0's low word compares equal to D7's (mirrored endpoint)");
}

static void test_cmp_w_source_stale_upper_bits_do_not_affect_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_source_stale_upper_bits_do_not_affect_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, cmp_w_opcode(1, 0));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 0x0000000Au;
    cpu.d[0] = 0xFFFF000Au; /* upper 16 bits "look negative", low word matches D1's */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "Z is set: only the source's low word (0x000A) participates - its stale upper "
          "bits never affect the comparison");
    CHECK(cpu.d[0] == 0xFFFF000Au && cpu.d[1] == 0x0000000Au, "neither register is modified");
}

static void test_cmp_w_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, cmp_w_opcode(1, 0));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the discarded word comparison result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero comparison");
}

static void test_cmp_w_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, cmp_w_opcode(1, 0));
    cpu.pc = 0x000002E0u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: equal word values compare as zero difference");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
}

static void test_cmp_w_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, cmp_w_opcode(1, 0));
    cpu.pc = 0x000002F0u;
    cpu.d[1] = 0x00007FFFu;
    cpu.d[0] = 0x0000FFFFu; /* -1 as a word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative would overflow into a negative word");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow would occur");
    CHECK(cpu.d[1] == 0x00007FFFu, "D1 unchanged despite the overflow/borrow computation");
}

static void test_cmp_w_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000300u;
    cpu.d[1] = 0x00008000u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive would overflow positive");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x8000 is not unsigned-less-than 1");
}

static void test_cmp_w_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000310u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5 - V/C stay independent");
}

static void test_cmp_w_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000320u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary word comparison");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary word comparison");
}

static void test_cmp_w_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000330u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W does not mirror C into X");
}

static void test_cmp_w_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000340u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_cmp_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, cmp_w_opcode(1, 0));
    cpu.pc = 0x00000350u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W");
}

static void test_cmp_w_same_register_source_and_destination_sets_z_and_modifies_nothing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_same_register_source_and_destination_sets_z_and_modifies_nothing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000360u, cmp_w_opcode(3, 3)); /* CMP.W D3,D3 */
    cpu.pc = 0x00000360u;
    cpu.d[3] = 0x9ABCDEF0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "CMP.W D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: any word compared to itself is equal");
    CHECK(cpu.d[3] == 0x9ABCDEF0u, "D3 is completely unchanged");
    CHECK(cpu.pc == 0x00000362u, "pc still advances by exactly 2");
}

static void test_cmp_w_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, OPCODE_CMPA_W_SHAPE);
    cpu.pc = 0x00000370u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000380u, cmp_w_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000380u, cmp_w_opcode(4, 2));
    cpu_a.pc = 0x00000380u;
    cpu_b.pc = 0x00000380u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_cmp_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000390u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000390u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000390u;
    cpu_b.pc = 0x00000390u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000390u + 8u, "pc advances by exactly 2*N after N CMP.W instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W sequence twice is reproducible");
}

/* ===================== Cross-size (R0015) ===================== */

static void test_cmp_size_field_discriminates_b_w_l(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_size_field_discriminates_b_w_l\n");

    /* Since CMP never stores, cross-size discrimination is proven via
     * flags rather than a stored value: seed D1/D0 so only the .B
     * comparison is equal (low byte matches, rest differs), only the
     * .W comparison is equal (low word matches, rest differs), and
     * only the .L comparison is equal (full 32 bits match). */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003A0u, cmp_b_opcode(1, 0));
    cpu.pc = 0x000003A0u;
    cpu.d[1] = 0x11110078u;
    cpu.d[0] = 0x22220078u; /* low bytes match (0x78); rest differs */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          ".B dispatches to handle_cmp_b_dn_dn: only the low byte is compared, and it matches");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003B0u, cmp_w_opcode(1, 0));
    cpu.pc = 0x000003B0u;
    cpu.d[1] = 0x11115678u;
    cpu.d[0] = 0x22225678u; /* low words match (0x5678); rest differs */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          ".W dispatches to handle_cmp_w_dn_dn: only the low word is compared, and it matches");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003C0u, cmp_l_opcode(1, 0));
    cpu.pc = 0x000003C0u;
    cpu.d[1] = 0x12345678u;
    cpu.d[0] = 0x12345678u; /* full match */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          ".L dispatches to handle_cmp_l_dn_dn: the entire register is compared, and it "
          "matches - the three sibling 0xF1F8-shaped CMP masks never cross-dispatch");
}

/* ===================== CMP.L (An),Dn (R0124) ===================== */

static void test_cmp_l_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_l_ai_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 12u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 is completely unchanged - CMP's own defining property (R0012) carries over "
          "unchanged to Address Register Indirect: the difference (12-7=5) is computed "
          "purely to set flags and is never stored anywhere, unlike SUB.L (An),Dn's own "
          "R0087 which writes it to D1");
}

static void test_cmp_l_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it, same finding as SUB.L (An),Dn's own R0087");
}

static void test_cmp_l_ai_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the read succeeds */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5 (the 'destination' field) - "
          "stronger than SUB's own 'targets correct registers only', since CMP never "
          "writes any register at all");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_ai_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_ai_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_l_ai_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive compared-against-negative yields a negative-looking "
          "difference (signed overflow), reusing CMP.L Dn,Dn's own formula unchanged");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_cmp_l_ai_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000000u; /* most negative */
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative compared-against-positive yields a positive-looking "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80000000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_cmp_l_ai_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "V is clear: 3 compared to 5 is correct signed arithmetic, despite the borrow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - V and C are computed independently");
}

static void test_cmp_l_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_l_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u); /* would set C/borrow if this were SUB.L */
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u,
          "X stays set - CMP.L (An),Dn does NOT mirror C into X, same as CMP.L Dn,Dn "
          "(R0012), unlike SUB.L (An),Dn's own R0087 which does");
}

static void test_cmp_l_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (An),Dn");
}

static void test_cmp_l_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.L (A7),D1 in user mode uses usp as the address register's own value - "
          "5 vs 4 is a non-equal comparison, confirming the read actually happened there");
}

static void test_cmp_l_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMP.L (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 4-byte read */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0012's own CMP.L Dn,Dn (source mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-010 table row");
    CHECK(cpu.pc == 0x00000012u, "R0012's own instruction still advances pc by exactly 2");
}

static void test_cmp_l_ai_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_ai_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write32(&memory_a, 0x00000100u, 5u);
    am_memory_write32(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_ai_opcode(0, 1); /* dst=D0 (never written), base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 20u,
          "D0 is still 20 after four repeated comparisons - CMP never accumulates, "
          "unlike SUB.L (An),Dn's own repeated-subtraction accumulator test");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (An),Dn sequence twice is reproducible");
}

/* ===================== CMP.B (An),Dn (R0125) ===================== */

static void test_cmp_b_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_b_ai_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC0Cu;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC0Cu,
          "D1 is completely unchanged, including its own upper 24 bits - CMP's own "
          "defining property carries over unchanged to byte-width Address Register "
          "Indirect: the difference (0x0C-7=5) is computed purely to set flags");
}

static void test_cmp_b_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it");
}

static void test_cmp_b_ai_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the read succeeds */
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5 (the 'destination' field)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_ai_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_ai_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_b_ai_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000007Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive compared-against-negative yields a negative-looking byte "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_cmp_b_ai_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000080u; /* most negative byte */
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative compared-against-positive yields a positive-looking byte "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_cmp_b_ai_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_b_ai_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_b_ai_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_ai_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (An),Dn does NOT mirror C into X");
}

static void test_cmp_b_ai_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_b_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (An),Dn");
}

static void test_cmp_b_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (A7),D1 in user mode uses usp as the address register's own value");
}

static void test_cmp_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMP.B (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_b_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_ai_dn_does_not_misdecode_l_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_does_not_misdecode_l_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_ai_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ai_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_opcode(1, 0)); /* R0015's own real CMP.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0015's own CMP.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 table row");
}

static void test_cmp_b_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write8(&memory_a, 0x00000100u, 5u);
    am_memory_write8(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_ai_opcode(0, 1); /* dst=D0 (never written), base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (An),Dn sequence twice is reproducible");
}

/* ===================== CMP.W (An),Dn (R0125) ===================== */

static void test_cmp_w_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_w_ai_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB000Cu;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB000Cu,
          "D1 is completely unchanged, including its own upper 16 bits - the difference "
          "(0x0C-7=5) is computed purely to set flags");
}

static void test_cmp_w_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_cmp_w_ai_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5 (the 'destination' field)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_ai_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_ai_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_w_ai_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00007FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive compared-against-negative yields a negative-looking word "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_cmp_w_ai_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00008000u; /* most negative word */
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative compared-against-positive yields a positive-looking word "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x8000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_cmp_w_ai_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_w_ai_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_w_ai_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_ai_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (An),Dn does NOT mirror C into X");
}

static void test_cmp_w_ai_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_w_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (An),Dn");
}

static void test_cmp_w_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.W (A7),D1 in user mode uses usp as the address register's own value");
}

static void test_cmp_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMP.W (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_w_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte read */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_ai_dn_does_not_misdecode_l_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_does_not_misdecode_l_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_ai_dn_does_not_misdecode_b_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_does_not_misdecode_b_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* this Release's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (An),Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_cmp_w_ai_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ai_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_opcode(1, 0)); /* R0015's own real CMP.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0015's own CMP.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 table row");
}

static void test_cmp_w_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write16(&memory_a, 0x00000100u, 5u);
    am_memory_write16(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_ai_opcode(0, 1); /* dst=D0 (never written), base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (An),Dn sequence twice is reproducible");
}

/* ===================== CMP.L (An)+,Dn (R0126) ===================== */

static void test_cmp_l_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_l_pi_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 12u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 is completely unchanged - the difference (12-7=5) is computed purely to "
          "set flags, CMP's own defining property carries over unchanged to Postincrement");
}

static void test_cmp_l_pi_dn_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u,
          "A0 IS incremented by exactly 4 AFTER the read - postincrement's own real "
          "side effect is completely independent of CMP's own compute-but-never-store "
          "property, which applies only to the comparison result itself");
}

static void test_cmp_l_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* value at the PRE-increment address */
    am_memory_write32(&memory, 0x00000104u, 0x01u); /* a DIFFERENT value at the POST-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "0xFF compared against the PRE-increment address's own value (0x0F) is a "
          "non-equal comparison, proving the read happens before the increment");
}

static void test_cmp_l_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5 (the 'destination' field)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself IS incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_pi_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_pi_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_l_pi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive compared-against-negative yields a negative-looking "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_cmp_l_pi_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000000u; /* most negative */
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative compared-against-positive yields a positive-looking "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80000000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_cmp_l_pi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_l_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_l_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (An)+,Dn does NOT mirror C into X");
}

static void test_cmp_l_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_l_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (An)+,Dn");
}

static void test_cmp_l_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "CMP.L (A7)+,D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000104u, "usp itself IS incremented by 4");
}

static void test_cmp_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "CMP.L (A7)+,D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself IS incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 4-byte read */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented when the read fails");
    memfault_reset();
}

static void test_cmp_l_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is NOT incremented by R0124's own Address Register Indirect form");
}

static void test_cmp_l_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 table row");
}

static void test_cmp_l_pi_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pi_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write32(&memory_a, 0x00000100u, 5u);
    am_memory_write32(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 1u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_pi_opcode(0, 1); /* dst=D0 (never written), base=A1 (advances each time) */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 16u, "A1 has advanced by 4*N - postincrement really happened each time");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (An)+,Dn sequence twice is reproducible");
}

/* ===================== CMP.B (An)+,Dn (R0127) ===================== */

static void test_cmp_b_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_b_pi_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC0Cu;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC0Cu,
          "D1 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_pi_dn_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000101u, "A0 is incremented by exactly 1 at byte size");
}

static void test_cmp_b_pi_dn_a7_increments_by_two_for_stack_alignment(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_a7_increments_by_two_for_stack_alignment\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00000102u,
          "usp (A7) increments by 2, not 1, at byte size - the established stack-alignment "
          "exception, reused unchanged from every prior mnemonic's own Postincrement finding");
}

static void test_cmp_b_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory, 0x00000101u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "0xFF compared against the PRE-increment address's own value (0x0F) is a "
          "non-equal comparison, proving the read happens before the increment");
}

static void test_cmp_b_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself IS incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_pi_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_pi_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_b_pi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_pi_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000080u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative compared-against-positive overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80 is NOT unsigned-less-than 1");
}

static void test_cmp_b_pi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_b_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_b_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (An)+,Dn does NOT mirror C into X");
}

static void test_cmp_b_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_b_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (An)+,Dn");
}

static void test_cmp_b_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented when the read fails");
    memfault_reset();
}

static void test_cmp_b_pi_dn_does_not_misdecode_l_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_does_not_misdecode_l_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0)); /* R0126's own real CMP.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0126's own CMP.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, R0126's own real effect");
}

static void test_cmp_b_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* R0125's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.B (An),Dn (mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented by R0125's own Address Register Indirect form");
}

static void test_cmp_b_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write8(&memory_a, 0x00000100u, 5u);
    am_memory_write8(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write8(&memory_a, 0x00000100u + (uint32_t)i, 1u);
        am_memory_write8(&memory_b, 0x00000100u + (uint32_t)i, 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 4u, "A1 has advanced by 1*N - postincrement really happened each time");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (An)+,Dn sequence twice is reproducible");
}

/* ===================== CMP.W (An)+,Dn (R0127) ===================== */

static void test_cmp_w_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_w_pi_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB000Cu;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB000Cu,
          "D1 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_pi_dn_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000102u,
          "A0 is incremented by exactly 2 at word size - already even, no A7 exception needed");
}

static void test_cmp_w_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0Fu);
    am_memory_write16(&memory, 0x00000102u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "0xFF compared against the PRE-increment address's own value (0x0F) is a "
          "non-equal comparison, proving the read happens before the increment");
}

static void test_cmp_w_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself IS incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_pi_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_pi_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_w_pi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_pi_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00008000u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative compared-against-positive overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x8000 is NOT unsigned-less-than 1");
}

static void test_cmp_w_pi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_w_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_w_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (An)+,Dn does NOT mirror C into X");
}

static void test_cmp_w_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_w_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (An)+,Dn");
}

static void test_cmp_w_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte read */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented when the read fails");
    memfault_reset();
}

static void test_cmp_w_pi_dn_does_not_misdecode_l_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_does_not_misdecode_l_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0)); /* R0126's own real CMP.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0126's own CMP.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, R0126's own real effect");
}

static void test_cmp_w_pi_dn_does_not_misdecode_b_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_does_not_misdecode_b_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0)); /* this Release's own real CMP.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (An)+,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 still increments by 1, CMP.B's own real effect");
}

static void test_cmp_w_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0)); /* R0125's own real CMP.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.W (An),Dn (mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented by R0125's own Address Register Indirect form");
}

static void test_cmp_w_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write16(&memory_a, 0x00000100u, 5u);
    am_memory_write16(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), 1u);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 8u, "A1 has advanced by 2*N - postincrement really happened each time");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (An)+,Dn sequence twice is reproducible");
}

/* ===================== CMP.L -(An),Dn (R0128) ===================== */

static void test_cmp_l_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_l_pd_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 12u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 is completely unchanged - the difference (12-7=5) is computed purely to "
          "set flags, CMP's own defining property carries over unchanged to Predecrement");
}

static void test_cmp_l_pd_dn_decrements_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_decrements_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 IS decremented by exactly 4 BEFORE the read - Predecrement's own real "
          "side effect is completely independent of CMP's own compute-but-never-store "
          "property, which applies only to the comparison result itself");
}

static void test_cmp_l_pd_dn_reads_at_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_reads_at_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* value at the decremented (new) address */
    am_memory_write32(&memory, 0x00000104u, 0x01u); /* a DIFFERENT value at the pre-decrement address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "0xFF compared against the DECREMENTED address's own value (0x0F) is a "
          "non-equal comparison, proving the read happens at the new address, not the old one");
}

static void test_cmp_l_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself IS decremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_pd_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_pd_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_l_pd_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive compared-against-negative yields a negative-looking "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_cmp_l_pd_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000000u; /* most negative */
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative compared-against-positive yields a positive-looking "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80000000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_cmp_l_pd_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_l_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_l_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L -(An),Dn does NOT mirror C into X");
}

static void test_cmp_l_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_l_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L -(An),Dn");
}

static void test_cmp_l_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "CMP.L -(A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself IS decremented by 4");
}

static void test_cmp_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "CMP.L -(A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself IS decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000002u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when the decremented address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented when the read fails");
    memfault_reset();
}

static void test_cmp_l_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0)); /* R0126's own real CMP.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0126's own CMP.L (An)+,Dn (mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, R0126's own real effect");
}

static void test_cmp_l_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 table row");
}

static void test_cmp_l_pd_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pd_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000104u;
    cpu_b.a[0] = 0x00000104u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write32(&memory_a, 0x00000100u, 5u);
    am_memory_write32(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 1u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_pd_opcode(0, 1); /* dst=D0 (never written), base=A1 (decrements each time) */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000110u; /* four 4-byte decrements land exactly back at 0x100 */
    cpu_b.a[1] = 0x00000110u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 has decremented by 4*N - Predecrement really happened each time");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L -(An),Dn sequence twice is reproducible");
}

/* ===================== CMP.B -(An),Dn (R0129) ===================== */

static void test_cmp_b_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_b_pd_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xAABBCC0Cu;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC0Cu,
          "D1 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_pd_dn_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 1 at byte size");
}

static void test_cmp_b_pd_dn_a7_decrements_by_two_for_stack_alignment(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_a7_decrements_by_two_for_stack_alignment\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000102u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00000100u,
          "usp (A7) decrements by 2, not 1, at byte size - the established stack-alignment "
          "exception, reused unchanged from every prior mnemonic's own Predecrement finding");
}

static void test_cmp_b_pd_dn_reads_at_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_reads_at_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory, 0x00000101u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "0xFF compared against the DECREMENTED address's own value (0x0F) is a "
          "non-equal comparison, proving the read happens at the new address");
}

static void test_cmp_b_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself IS decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_pd_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_pd_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_b_pd_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_pd_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000080u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative compared-against-positive overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80 is NOT unsigned-less-than 1");
}

static void test_cmp_b_pd_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_b_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_b_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B -(An),Dn does NOT mirror C into X");
}

static void test_cmp_b_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_b_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B -(An),Dn");
}

static void test_cmp_b_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when the decremented address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented when the read fails");
    memfault_reset();
}

static void test_cmp_b_pd_dn_does_not_misdecode_l_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_does_not_misdecode_l_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0)); /* R0128's own real CMP.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0128's own CMP.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, R0128's own real effect");
}

static void test_cmp_b_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pi_opcode(1, 0)); /* R0127's own real CMP.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0127's own CMP.B (An)+,Dn (mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 still increments by 1, R0127's own real effect");
}

static void test_cmp_b_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000101u;
    cpu_b.a[0] = 0x00000101u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write8(&memory_a, 0x00000100u, 5u);
    am_memory_write8(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write8(&memory_a, 0x00000100u + (uint32_t)i, 1u);
        am_memory_write8(&memory_b, 0x00000100u + (uint32_t)i, 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000104u; /* four 1-byte decrements land exactly back at 0x100 */
    cpu_b.a[1] = 0x00000104u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 has decremented by 1*N - Predecrement really happened each time");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B -(An),Dn sequence twice is reproducible");
}

/* ===================== CMP.W -(An),Dn (R0129) ===================== */

static void test_cmp_w_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_w_pd_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xAABB000Cu;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB000Cu,
          "D1 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_pd_dn_decrements_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_decrements_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is decremented by exactly 2 at word size - already even, no A7 exception needed");
}

static void test_cmp_w_pd_dn_reads_at_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_reads_at_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0Fu);
    am_memory_write16(&memory, 0x00000102u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "0xFF compared against the DECREMENTED address's own value (0x0F) is a "
          "non-equal comparison, proving the read happens at the new address");
}

static void test_cmp_w_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself IS decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_pd_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_pd_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_w_pd_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_pd_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00008000u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative compared-against-positive overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x8000 is NOT unsigned-less-than 1");
}

static void test_cmp_w_pd_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_w_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_w_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W -(An),Dn does NOT mirror C into X");
}

static void test_cmp_w_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_w_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W -(An),Dn");
}

static void test_cmp_w_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00FFFFFEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when the decremented address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented when the read fails");
    memfault_reset();
}

static void test_cmp_w_pd_dn_does_not_misdecode_l_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_does_not_misdecode_l_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0)); /* R0128's own real CMP.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0128's own CMP.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, R0128's own real effect");
}

static void test_cmp_w_pd_dn_does_not_misdecode_b_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_does_not_misdecode_b_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pd_opcode(1, 0)); /* this Release's own real CMP.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B -(An),Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 1, CMP.B's own real effect");
}

static void test_cmp_w_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pi_opcode(1, 0)); /* R0127's own real CMP.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0127's own CMP.W (An)+,Dn (mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 still increments by 2, R0127's own real effect");
}

static void test_cmp_w_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000102u;
    cpu_b.a[0] = 0x00000102u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write16(&memory_a, 0x00000100u, 5u);
    am_memory_write16(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), 1u);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000108u; /* four 2-byte decrements land exactly back at 0x100 */
    cpu_b.a[1] = 0x00000108u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 has decremented by 2*N - Predecrement really happened each time");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W -(An),Dn sequence twice is reproducible");
}

/* ===================== CMP.L (d16,An),Dn (R0130) ===================== */

static void test_cmp_l_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word, "
          "the first CMP addressing-mode instruction to need a second word");
}

static void test_cmp_l_di_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x00000108u, 8u); /* A0 + 8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 20u,
          "D1 is completely unchanged - the comparison (20 vs Memory[A0+8]=8) is computed "
          "purely to set flags, CMP's own defining property carries over to Displacement");
}

static void test_cmp_l_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x000000C0u + 0x0140u, 4u); /* A0 + 320 = 0x200, in bounds */
    am_memory_write32(&memory, 0x000000C0u, 999u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "a positive displacement whose top bit is clear (0x0140 = +320) is added "
          "correctly (5 compared to 4 is non-equal), not confused with a "
          "negative/sign-extended value");
}

static void test_cmp_l_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 999u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to "
          "32 bits BEFORE being added to A0 (4 compared to Memory[A0-4]=4 is equal)");
}

static void test_cmp_l_di_dn_zero_displacement_behaves_like_ai(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_zero_displacement_behaves_like_ai\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "a zero displacement fetches from A0's own value alone, the same address R0124's "
          "own Address Register Indirect CMP.L (An),Dn would use - a genuinely different "
          "mechanism (a second word IS always fetched) that happens to compute an "
          "identical effective address at this particular displacement value");
}

static void test_cmp_l_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_cmp_l_di_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged - Displacement has no side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_di_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_di_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_l_di_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive compared-against-negative yields a negative-looking "
          "difference (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_cmp_l_di_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_l_di_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_cmp_l_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (d16,An),Dn does NOT mirror C into X");
}

static void test_cmp_l_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_l_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (d16,An),Dn");
}

static void test_cmp_l_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "CMP.L (0,A7),D1 in user mode uses usp as the base");
}

static void test_cmp_l_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "CMP.L (0,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_l_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - neither D1 nor pc was touched before the "
          "first read even completed");
    memfault_reset();
}

static void test_cmp_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "effective-address read fails - the first two-sequential-fallible-read handler in "
          "CMP's own history");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read; nothing commits until BOTH reads "
          "succeed");
    memfault_reset();
}

static void test_cmp_l_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0124's own real effect (no extension word there)");
}

static void test_cmp_l_di_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pi_opcode(1, 0)); /* R0126's own real CMP.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0126's own CMP.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0126's own real effect");
}

static void test_cmp_l_di_dn_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pd_opcode(1, 0)); /* R0128's own real CMP.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0128's own CMP.L -(An),Dn (ea-mode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0128's own real effect");
}

static void test_cmp_l_di_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
}

static void test_cmp_l_di_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_di_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000104u, 3u);
    am_memory_write32(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_di_opcode(0, 1); /* dst=D0 (never written), base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is never modified by Displacement addressing");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (d16,An),Dn sequence twice is reproducible");
}

/* ===================== CMP.B (d16,An),Dn (R0131) ===================== */

static void test_cmp_b_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_cmp_b_di_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC14u;
    am_memory_write8(&memory, 0x00000108u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC14u,
          "D1 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x000001FCu, 4u);
    am_memory_write8(&memory, 0x00000200u, 99u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "sign-extended negative displacement (0xFFFC = -4) correctly SUBTRACTS from A0's "
          "own value (4 compared to Memory[A0-4]=4 is equal)");
}

static void test_cmp_b_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_cmp_b_di_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged - Displacement has no side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_di_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_di_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_b_di_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_di_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_b_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (d16,An),Dn does NOT mirror C into X");
}

static void test_cmp_b_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_b_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (d16,An),Dn");
}

static void test_cmp_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_b_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself (at pc+2) fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_b_di_dn_does_not_misdecode_l_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_does_not_misdecode_l_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0)); /* R0130's own real CMP.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0130's own CMP.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* R0125's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_b_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 3u);
    am_memory_write8(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (d16,An),Dn sequence twice is reproducible");
}

/* ===================== CMP.W (d16,An),Dn (R0131) ===================== */

static void test_cmp_w_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_cmp_w_di_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0014u;
    am_memory_write16(&memory, 0x00000108u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0014u,
          "D1 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x000001FCu, 4u);
    am_memory_write16(&memory, 0x00000200u, 99u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "sign-extended negative displacement (0xFFFC = -4) correctly SUBTRACTS from A0's "
          "own value (4 compared to Memory[A0-4]=4 is equal)");
}

static void test_cmp_w_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_cmp_w_di_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged - Displacement has no side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_di_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_di_dn_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: 5 compared to 5 is equal");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero difference");
}

static void test_cmp_w_di_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_di_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 compared to 5 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_cmp_w_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (d16,An),Dn does NOT mirror C into X");
}

static void test_cmp_w_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_w_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (d16,An),Dn");
}

static void test_cmp_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_w_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself (at pc+2) fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte read */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_w_di_dn_does_not_misdecode_l_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_does_not_misdecode_l_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0)); /* R0130's own real CMP.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0130's own CMP.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_di_dn_does_not_misdecode_b_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_does_not_misdecode_b_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_di_opcode(1, 0)); /* this Release's own real CMP.B (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (d16,An),Dn (opmode 000) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-001 row");
}

static void test_cmp_w_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0)); /* R0125's own real CMP.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_w_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 3u);
    am_memory_write16(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (d16,An),Dn sequence twice is reproducible");
}

/* ===================== CMP.L (d8,An,Xn),Dn (R0132) ===================== */

static void test_cmp_l_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_cmp_l_ix_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[2] = 20u;
    am_memory_write32(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 20u, "D2 is completely unchanged - the comparison is computed purely to set flags");
}

static void test_cmp_l_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 0, 0)); /* D1 index, W size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage must be DISCARDED at W size */
    cpu.d[2] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u); /* 0x104 + (-4) + 0 = 0x100 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "*** W-SIZED INDEX: only D1's own low 16 bits (0xFFFC = -4) are sign-extended and "
          "used - 5 compared to Memory[0x100]=4 is non-equal");
}

static void test_cmp_l_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 4u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the "
          "index (4 compared to Memory[0x104]=4 is equal)");
}

static void test_cmp_l_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4)); /* D0 index, L, disp=-4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* 0x200 + 0 + (-4) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly from A0");
}

static void test_cmp_l_ix_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the index (D3, overridden) is unchanged, including D5");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged - Indexed has no side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_ix_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_ix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_cmp_l_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (d8,An,Xn),Dn does NOT mirror C into X");
}

static void test_cmp_l_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow comparison");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X stays clear - never touched either way");
}

static void test_cmp_l_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (d8,An,Xn),Dn");
}

static void test_cmp_l_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(0, 7)); /* dst=D0, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0)); /* index=D1, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    cpu.d[0] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "A7 used as the BASE correctly aliases to usp in user mode");
}

static void test_cmp_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "A7 used as the BASE in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode");
}

static void test_cmp_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_l_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_l_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0124's own real effect");
}

static void test_cmp_l_ix_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0)); /* R0130's own real CMP.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0130's own CMP.L (d16,An),Dn (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
}

static void test_cmp_l_ix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
}

static void test_cmp_l_ix_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_ix_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000104u, 3u);
    am_memory_write32(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_ix_opcode(0, 1); /* dst=D0 (never written), base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== CMP.B (d8,An,Xn),Dn (R0133) ===================== */

static void test_cmp_b_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_cmp_b_ix_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[2] = 0xAABBCC14u;
    am_memory_write8(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABBCC14u, "D2 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 4u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ADDRESS REGISTER AS INDEX at byte width: A3 correctly used as the index");
}

static void test_cmp_b_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x000001FCu, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly");
}

static void test_cmp_b_ix_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the index (D3, overridden) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_ix_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_ix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (d8,An,Xn),Dn does NOT mirror C into X");
}

static void test_cmp_b_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (d8,An,Xn),Dn");
}

static void test_cmp_b_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_cmp_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_b_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_b_ix_dn_does_not_misdecode_l_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_does_not_misdecode_l_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0)); /* R0132's own real CMP.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0132's own CMP.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* R0125's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_b_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 3u);
    am_memory_write8(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_ix_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== CMP.W (d8,An,Xn),Dn (R0133) ===================== */

static void test_cmp_w_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_cmp_w_ix_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[2] = 0xAABB0014u;
    am_memory_write16(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABB0014u, "D2 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 4u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ADDRESS REGISTER AS INDEX at word width: A3 correctly used as the index");
}

static void test_cmp_w_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x000001FCu, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly");
}

static void test_cmp_w_ix_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the index (D3, overridden) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_ix_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_ix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (d8,An,Xn),Dn does NOT mirror C into X");
}

static void test_cmp_w_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (d8,An,Xn),Dn");
}

static void test_cmp_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 4u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_w_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu;
    cpu.d[0] = 0u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_w_ix_dn_does_not_misdecode_l_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_does_not_misdecode_l_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0)); /* R0132's own real CMP.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0132's own CMP.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_ix_dn_does_not_misdecode_b_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_does_not_misdecode_b_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ix_opcode(1, 0)); /* this Release's own real CMP.B (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (d8,An,Xn),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0)); /* R0125's own real CMP.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_w_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 3u);
    am_memory_write16(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_ix_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== CMP.L (xxx).W,Dn (R0134) ===================== */

static void test_cmp_l_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (0x100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus absolute-address extension word");
}

static void test_cmp_l_aw_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 20u;
    am_memory_write32(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 20u, "D2 is completely unchanged - the comparison result is never stored");
}

static void test_cmp_l_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, THE DEFINING REAL-HARDWARE FACT OF ABSOLUTE SHORT: an "
          "extension word with its own top bit set (0x8000) sign-extends to a HIGH 32-bit "
          "address (0xFFFF8000), not a low one - proven via a directed failure, since "
          "0xFFFF8000 is proven by the fault injected at the sign-extended, 24-bit-masked address - an address without the sign extension would never trip it (R0355, ADR-0016)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_cmp_l_aw_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Absolute Short has no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_aw_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_aw_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_cmp_l_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (xxx).W,Dn does NOT mirror C into X");
}

static void test_cmp_l_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (xxx).W,Dn");
}

static void test_cmp_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_l_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu);
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_l_aw_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0)); /* R0132's own real CMP.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0132's own CMP.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_cmp_l_aw_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_di_opcode(1, 0)); /* R0130's own real CMP.L (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0130's own CMP.L (d16,An),Dn (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_cmp_l_aw_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0012's own real effect");
}

static void test_cmp_l_aw_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_aw_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 3u);
    am_memory_write32(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_aw_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== CMP.B (xxx).W,Dn (R0135) ===================== */

static void test_cmp_b_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (0x100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus absolute-address extension word");
}

static void test_cmp_b_aw_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABBCC14u;
    am_memory_write8(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABBCC14u, "D2 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u);
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION at byte width: an extension word with its own top bit set "
          "(0x8000) sign-extends to a HIGH 32-bit address (0xFFFF8000), provably outside "
          "the interim Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_aw_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Absolute Short has no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_aw_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_aw_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (xxx).W,Dn does NOT mirror C into X");
}

static void test_cmp_b_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (xxx).W,Dn");
}

static void test_cmp_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_b_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u);
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_b_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1)); /* R0134's own real CMP.L (0x100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0134's own CMP.L (xxx).W,Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* R0125's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_b_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 3u);
    am_memory_write8(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_aw_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== CMP.W (xxx).W,Dn (R0135) ===================== */

static void test_cmp_w_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (0x100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus absolute-address extension word");
}

static void test_cmp_w_aw_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABB0014u;
    am_memory_write16(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABB0014u, "D2 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u);
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION at word width: an extension word with its own top bit set "
          "(0x8000) sign-extends to a HIGH 32-bit address (0xFFFF8000), provably outside "
          "the interim Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_aw_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Absolute Short has no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_aw_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_aw_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (xxx).W,Dn does NOT mirror C into X");
}

static void test_cmp_w_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (xxx).W,Dn");
}

static void test_cmp_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_w_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu);
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_w_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1)); /* R0134's own real CMP.L (0x100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0134's own CMP.L (xxx).W,Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_aw_dn_does_not_misdecode_b_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_does_not_misdecode_b_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1)); /* this Release's own real CMP.B (0x100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (xxx).W,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0)); /* R0125's own real CMP.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_w_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 3u);
    am_memory_write16(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_aw_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== CMP.L (xxx).L,Dn (R0136) ===================== */

static void test_cmp_l_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (0x100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus four bytes of absolute address");
}

static void test_cmp_l_al_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(2));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 20u;
    am_memory_write32(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 20u, "D2 is completely unchanged - the comparison result is never stored");
}

static void test_cmp_l_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte is set - must NOT be misread as a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000080u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0134): a 32-bit absolute address "
          "with any bit pattern is used directly - there is nothing to sign-extend since the "
          "value is already full-width");
}

static void test_cmp_l_al_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_cmp_l_al_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Absolute Long has no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_al_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_al_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_cmp_l_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (xxx).L,Dn does NOT mirror C into X");
}

static void test_cmp_l_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (xxx).L,Dn");
}

static void test_cmp_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, cmp_l_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the address-word read itself (at pc+2, 4 bytes) fails "
          "when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the address word succeeds but the effective-address "
          "read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already read");
    memfault_reset();
}

static void test_cmp_l_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_aw_opcode(1)); /* R0134's own real CMP.L (0x100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0134's own CMP.L (xxx).W,Dn (register field 000) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0134's own real effect");
}

static void test_cmp_l_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0124's own real effect");
}

static void test_cmp_l_al_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0012's own real effect");
}

static void test_cmp_l_al_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_al_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 3u);
    am_memory_write32(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_l_al_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== CMP.B (xxx).L,Dn (R0137) ===================== */

static void test_cmp_b_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (0x100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus four bytes of absolute address");
}

static void test_cmp_b_al_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(2));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABBCC14u;
    am_memory_write8(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABBCC14u, "D2 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte is set - must NOT be misread as a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000080u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** NO SIGN-EXTENSION at byte width: a 32-bit absolute address with any bit "
          "pattern is used directly");
}

static void test_cmp_b_al_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Absolute Long has no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_al_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_al_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (xxx).L,Dn does NOT mirror C into X");
}

static void test_cmp_b_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (xxx).L,Dn");
}

static void test_cmp_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, cmp_b_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_b_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1)); /* R0136's own real CMP.L (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0136's own CMP.L (xxx).L,Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_aw_opcode(1)); /* R0135's own real CMP.B (0x100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0135's own CMP.B (xxx).W,Dn (register field 000) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0135's own real effect");
}

static void test_cmp_b_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 3u);
    am_memory_write8(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_b_al_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== CMP.W (xxx).L,Dn (R0137) ===================== */

static void test_cmp_w_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (0x100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus four bytes of absolute address");
}

static void test_cmp_w_al_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(2));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABB0014u;
    am_memory_write16(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABB0014u, "D2 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000080u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** NO SIGN-EXTENSION at word width: a 32-bit absolute address with any bit "
          "pattern is used directly");
}

static void test_cmp_w_al_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Absolute Long has no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_al_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_al_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (xxx).L,Dn does NOT mirror C into X");
}

static void test_cmp_w_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (xxx).L,Dn");
}

static void test_cmp_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, cmp_w_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_w_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1)); /* R0136's own real CMP.L (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0136's own CMP.L (xxx).L,Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_al_dn_does_not_misdecode_b_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_does_not_misdecode_b_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1)); /* this Release's own real CMP.B (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (xxx).L,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_aw_opcode(1)); /* R0135's own real CMP.W (0x100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0135's own CMP.W (xxx).W,Dn (register field 000) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0135's own real effect");
}

static void test_cmp_w_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 3u);
    am_memory_write16(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_w_al_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== CMP.L (d16,PC),Dn (R0138) ===================== */

static void test_cmp_l_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (0,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus one 16-bit displacement extension word");
}

static void test_cmp_l_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00001234u;
    /* with zero displacement, effective address is EXACTLY pc+2 - a single 32-bit write at
     * 0x12 simultaneously serves as both the displacement extension word (top 16 bits,
     * 0x0000) and the full 32-bit comparison operand read again at that same address */
    am_memory_write32(&memory, 0x00000012u, 0x00001234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** with a zero displacement, the effective address is EXACTLY pc+2 - the "
          "address of the extension word itself, reused unchanged from MOVE's own R0053/"
          "ADD's own R0081 finding, not the opcode word's own address (pc) and not the "
          "address after the extension word (pc+4)");
}

static void test_cmp_l_pcdi_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 20u;
    am_memory_write32(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 20u, "D2 is completely unchanged - the comparison result is never stored");
}

static void test_cmp_l_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFF0 = -16) is sign-extended to "
          "32 bits BEFORE being added to (pc+2)");
}

static void test_cmp_l_pcdi_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - PC-relative Displacement has no base address "
          "register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_pcdi_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_cmp_l_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (d16,PC),Dn does NOT mirror C into X");
}

static void test_cmp_l_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (d16,PC),Dn");
}

static void test_cmp_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_l_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_l_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0124's own real effect");
}

static void test_cmp_l_pcdi_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1)); /* R0136's own real CMP.L (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0136's own CMP.L (xxx).L,Dn (register field 001) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-010 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0136's own real effect");
}

static void test_cmp_l_pcdi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0012's own real effect");
}

static void test_cmp_l_pcdi_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pcdi_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000022u, 3u);
    am_memory_write32(&memory_b, 0x00000022u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_l_pcdi_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, 0x0010u);
        am_memory_write16(&memory_b, op_addr + 2u, 0x0010u);
        am_memory_write32(&memory_a, op_addr + 2u + 0x10u, 1u);
        am_memory_write32(&memory_b, op_addr + 2u + 0x10u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (d16,PC),Dn sequence twice is reproducible");
}

/* ===================== CMP.B (d16,PC),Dn (R0139) ===================== */

static void test_cmp_b_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write8(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (0,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus one 16-bit displacement extension word");
}

static void test_cmp_b_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00u;
    /* with zero displacement, effective address is EXACTLY pc+2; a single 16-bit write at
     * 0x12 serves as both the displacement (0x0000) and the byte comparison operand
     * (its own high byte, 0x00) read again at that same address */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** with a zero displacement, the effective address is EXACTLY pc+2 - reused "
          "unchanged from R0138's own finding");
}

static void test_cmp_b_pcdi_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABBCC14u;
    am_memory_write8(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABBCC14u, "D2 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** SIGN-EXTENSION at byte width: a negative displacement is sign-extended to "
          "32 bits BEFORE being added to (pc+2)");
}

static void test_cmp_b_pcdi_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - PC-relative Displacement has no base address "
          "register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_pcdi_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_pcdi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000022u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000022u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (d16,PC),Dn does NOT mirror C into X");
}

static void test_cmp_b_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (d16,PC),Dn");
}

static void test_cmp_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_b_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1)); /* R0138's own real CMP.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0138's own CMP.L (d16,PC),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_pcdi_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcdi_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_al_opcode(1)); /* R0137's own real CMP.B (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0137's own CMP.B (xxx).L,Dn (register field 001) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-010 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0137's own real effect");
}

static void test_cmp_b_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000022u, 3u);
    am_memory_write8(&memory_b, 0x00000022u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_b_pcdi_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, 0x0010u);
        am_memory_write16(&memory_b, op_addr + 2u, 0x0010u);
        am_memory_write8(&memory_a, op_addr + 2u + 0x10u, 1u);
        am_memory_write8(&memory_b, op_addr + 2u + 0x10u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (d16,PC),Dn sequence twice is reproducible");
}

/* ===================== CMP.W (d16,PC),Dn (R0139) ===================== */

static void test_cmp_w_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (0,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus one 16-bit displacement extension word");
}

static void test_cmp_w_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000000u;
    /* with zero displacement, effective address is EXACTLY pc+2; a single 32-bit write at
     * 0x12 serves as both the displacement (top 16 bits, 0x0000) and the word comparison
     * operand (its own low 16 bits) read again at that same address */
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** with a zero displacement, the effective address is EXACTLY pc+2 - reused "
          "unchanged from R0138's own finding");
}

static void test_cmp_w_pcdi_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABB0014u;
    am_memory_write16(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABB0014u, "D2 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** SIGN-EXTENSION at word width: a negative displacement is sign-extended to "
          "32 bits BEFORE being added to (pc+2)");
}

static void test_cmp_w_pcdi_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;
    am_memory_write16(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - PC-relative Displacement has no base address "
          "register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_pcdi_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_pcdi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000022u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000022u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (d16,PC),Dn does NOT mirror C into X");
}

static void test_cmp_w_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (d16,PC),Dn");
}

static void test_cmp_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_w_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03EEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_w_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1)); /* R0138's own real CMP.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0138's own CMP.L (d16,PC),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_pcdi_dn_does_not_misdecode_b_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_does_not_misdecode_b_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcdi_opcode(1)); /* this Release's own real CMP.B (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (d16,PC),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_pcdi_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcdi_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_al_opcode(1)); /* R0137's own real CMP.W (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0137's own CMP.W (xxx).L,Dn (register field 001) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-010 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0137's own real effect");
}

static void test_cmp_w_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000022u, 3u);
    am_memory_write16(&memory_b, 0x00000022u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_w_pcdi_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, 0x0010u);
        am_memory_write16(&memory_b, op_addr + 2u, 0x0010u);
        am_memory_write16(&memory_a, op_addr + 2u + 0x10u, 1u);
        am_memory_write16(&memory_b, op_addr + 2u + 0x10u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (d16,PC),Dn sequence twice is reproducible");
}

/* ===================== CMP.L (d8,PC,Xn),Dn (R0140) ===================== */

static void test_cmp_l_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000012u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L (0,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_cmp_l_pcix_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[2] = 20u;
    am_memory_write32(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 20u, "D2 is completely unchanged - the comparison result is never stored");
}

static void test_cmp_l_pcix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000010u;
    cpu.d[2] = 4u;
    /* base(pc+2=0x12) + A3(0x10) = 0x22 */
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ADDRESS REGISTER AS INDEX: A3 correctly used as the index against the PC-relative base");
}

static void test_cmp_l_pcix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000212u, ix_extension_word(0, 0, 1, -16));
    cpu.pc = 0x00000210u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly from the "
          "PC-relative base");
}

static void test_cmp_l_pcix_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x10));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    cpu.d[5] = 4u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination and the index (D3, overridden) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - PC-relative Indexed has no base address register "
          "at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_pcix_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_pcix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_cmp_l_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L (d8,PC,Xn),Dn does NOT mirror C into X");
}

static void test_cmp_l_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L (d8,PC,Xn),Dn");
}

static void test_cmp_l_pcix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0x10)); /* index=A7, L, disp=0x10 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000010u;
    cpu.d[0] = 4u;
    /* base(pc+2=0x12) + usp(0x10) + disp(0x10) = 0x32 */
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_cmp_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 4u;
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_l_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_l_pcix_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1)); /* R0138's own real CMP.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0138's own CMP.L (d16,PC),Dn (register field 010) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-011 row");
}

static void test_cmp_l_pcix_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ix_opcode(1, 0)); /* R0132's own real CMP.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0132's own CMP.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111 row");
}

static void test_cmp_l_pcix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0012's own real effect");
}

static void test_cmp_l_pcix_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_pcix_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000022u, 3u);
    am_memory_write32(&memory_b, 0x00000022u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_l_pcix_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, ix_extension_word(0, 2, 1, 0x10));
        am_memory_write16(&memory_b, op_addr + 2u, ix_extension_word(0, 2, 1, 0x10));
        am_memory_write32(&memory_a, op_addr + 2u + 0x10u, 1u);
        am_memory_write32(&memory_b, op_addr + 2u + 0x10u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L (d8,PC,Xn),Dn sequence twice is reproducible");
}

/* ===================== CMP.B (d8,PC,Xn),Dn (R0141) ===================== */

static void test_cmp_b_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000012u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B (0,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_cmp_b_pcix_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[2] = 0xAABBCC14u;
    am_memory_write8(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABBCC14u, "D2 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_pcix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000010u;
    cpu.d[2] = 4u;
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ADDRESS REGISTER AS INDEX at byte width: A3 correctly used as the index");
}

static void test_cmp_b_pcix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000212u, ix_extension_word(0, 0, 1, -16));
    cpu.pc = 0x00000210u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000202u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** SIGN-EXTENSION at byte width: an 8-bit negative displacement subtracts correctly");
}

static void test_cmp_b_pcix_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x10));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    cpu.d[5] = 4u;
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination and the index (D3, overridden) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - PC-relative Indexed has no base address register "
          "at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_pcix_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_pcix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000022u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000022u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B (d8,PC,Xn),Dn does NOT mirror C into X");
}

static void test_cmp_b_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B (d8,PC,Xn),Dn");
}

static void test_cmp_b_pcix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000010u;
    cpu.d[0] = 4u;
    am_memory_write8(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_cmp_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_b_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000412u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1)); /* R0140's own real CMP.L (16,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0140's own CMP.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_cmp_b_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* R0125's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_b_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000022u, 3u);
    am_memory_write8(&memory_b, 0x00000022u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_b_pcix_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, ix_extension_word(0, 2, 1, 0x10));
        am_memory_write16(&memory_b, op_addr + 2u, ix_extension_word(0, 2, 1, 0x10));
        am_memory_write8(&memory_a, op_addr + 2u + 0x10u, 1u);
        am_memory_write8(&memory_b, op_addr + 2u + 0x10u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B (d8,PC,Xn),Dn sequence twice is reproducible");
}

/* ===================== CMP.W (d8,PC,Xn),Dn (R0141) ===================== */

static void test_cmp_w_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000012u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W (0,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_cmp_w_pcix_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[2] = 0xAABB0014u;
    am_memory_write16(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABB0014u, "D2 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_pcix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000010u;
    cpu.d[2] = 4u;
    am_memory_write16(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ADDRESS REGISTER AS INDEX at word width: A3 correctly used as the index");
}

static void test_cmp_w_pcix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000212u, ix_extension_word(0, 0, 1, -16));
    cpu.pc = 0x00000210u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000202u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** SIGN-EXTENSION at word width: an 8-bit negative displacement subtracts correctly");
}

static void test_cmp_w_pcix_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x10));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    cpu.d[5] = 4u;
    am_memory_write16(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination and the index (D3, overridden) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - PC-relative Indexed has no base address register "
          "at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_pcix_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_pcix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000022u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000022u, 5u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W (d8,PC,Xn),Dn does NOT mirror C into X");
}

static void test_cmp_w_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W (d8,PC,Xn),Dn");
}

static void test_cmp_w_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 4u;
    am_memory_write16(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_cmp_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_w_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000410u); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - nothing commits until BOTH reads succeed");
    memfault_reset();
}

static void test_cmp_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1)); /* R0140's own real CMP.L (16,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0140's own CMP.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_pcix_opcode(1)); /* this Release's own real CMP.B (16,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B (d8,PC,Xn),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0)); /* R0125's own real CMP.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_w_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000022u, 3u);
    am_memory_write16(&memory_b, 0x00000022u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_w_pcix_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, ix_extension_word(0, 2, 1, 0x10));
        am_memory_write16(&memory_b, op_addr + 2u, ix_extension_word(0, 2, 1, 0x10));
        am_memory_write16(&memory_a, op_addr + 2u + 0x10u, 1u);
        am_memory_write16(&memory_b, op_addr + 2u + 0x10u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W (d8,PC,Xn),Dn sequence twice is reproducible");
}

/* ===================== CMP.L #imm,Dn (R0142) ===================== */

static void test_cmp_l_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L #4,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus two 16-bit immediate extension words");
}

static void test_cmp_l_imm_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(2));
    am_memory_write32(&memory, 0x00000012u, 8u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 20u, "D2 is completely unchanged - the comparison result is never stored");
}

static void test_cmp_l_imm_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Immediate has no base register, no index "
          "register, nothing to alias A7 against at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_l_imm_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_l_imm_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0xFFFFFFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_cmp_l_imm_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_l_imm_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.L #imm,Dn does NOT mirror C into X");
}

static void test_cmp_l_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_l_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L #imm,Dn");
}

static void test_cmp_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, cmp_l_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** ONLY ONE FALLIBLE OPERATION: the immediate read itself is the sole point of "
          "failure - there is no separate effective-address read at this mechanism");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_l_imm_dn_does_not_misdecode_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_does_not_misdecode_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcix_opcode(1)); /* R0140's own real CMP.L (16,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x10));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0140's own CMP.L (d8,PC,Xn),Dn (register field 011) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-100 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0140's own real effect");
}

static void test_cmp_l_imm_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_pcdi_opcode(1)); /* R0138's own real CMP.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0138's own CMP.L (d16,PC),Dn (register field 010) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-100 row");
}

static void test_cmp_l_imm_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_al_opcode(1)); /* R0136's own real CMP.L (0x100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0136's own CMP.L (xxx).L,Dn (register field 001) still decodes to its own real "
          "effect, unaffected by this Release's own new register-field-100 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0136's own real effect");
}

static void test_cmp_l_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_ai_opcode(1, 0)); /* R0124's own real CMP.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0124's own CMP.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0124's own real effect");
}

static void test_cmp_l_imm_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_opcode(1, 0)); /* R0012's own real CMP.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "R0012's own CMP.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0012's own real effect");
}

static void test_cmp_l_imm_dn_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_l_imm_dn_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L/W Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_cmp_l_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_l_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_l_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_l_imm_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 3u);
    am_memory_write32(&memory_b, 0x00000012u, 3u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_l_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_l_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 6);
        uint16_t op = cmp_l_imm_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write32(&memory_a, op_addr + 2u, 1u);
        am_memory_write32(&memory_b, op_addr + 2u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L #imm,Dn sequence twice is reproducible");
}

/* ===================== CMP.B #imm,Dn (R0143) ===================== */

static void test_cmp_b_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.B #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word");
}

static void test_cmp_b_imm_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 8u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABBCC14u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABBCC14u, "D2 is completely unchanged, including its own upper 24 bits");
}

static void test_cmp_b_imm_dn_uses_only_the_low_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_uses_only_the_low_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFF04u); /* high byte 0xFF is padding, must be ignored */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** ONLY THE LOW BYTE of the 16-bit immediate extension word is used at byte "
          "width - the high byte is padding, per the 68000's own never-odd-length-"
          "instruction rule");
}

static void test_cmp_b_imm_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Immediate has no base register, no index "
          "register, nothing to alias A7 against at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_b_imm_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_b_imm_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_cmp_b_imm_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_b_imm_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.B #imm,Dn does NOT mirror C into X");
}

static void test_cmp_b_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_b_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.B #imm,Dn");
}

static void test_cmp_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_b_imm_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_b_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1)); /* R0142's own real CMP.L #4,D1 */
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0142's own CMP.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0142's own real effect");
}

static void test_cmp_b_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_b_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_ai_opcode(1, 0)); /* R0125's own real CMP.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_b_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_b_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_b_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_b_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 3u);
    am_memory_write16(&memory_b, 0x00000012u, 3u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.B #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_b_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_b_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_b_imm_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, 1u);
        am_memory_write16(&memory_b, op_addr + 2u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.B #imm,Dn sequence twice is reproducible");
}

/* ===================== CMP.W #imm,Dn (R0143) ===================== */

static void test_cmp_w_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.W #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word");
}

static void test_cmp_w_imm_dn_computes_comparison_but_never_stores(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_computes_comparison_but_never_stores\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(2));
    am_memory_write16(&memory, 0x00000012u, 8u);
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xAABB0014u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAABB0014u, "D2 is completely unchanged, including its own upper 16 bits");
}

static void test_cmp_w_imm_dn_uses_the_full_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_uses_the_full_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x1234u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x1234u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** the FULL 16-bit immediate extension word is used at word width, unlike "
          "byte width's own low-byte-only usage");
}

static void test_cmp_w_imm_dn_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register except the destination is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - Immediate has no base register, no index "
          "register, nothing to alias A7 against at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_w_imm_dn_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: 0 - 1 is negative within the word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-equal comparison");
}

static void test_cmp_w_imm_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive compared-against-negative overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_cmp_w_imm_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_w_imm_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMP.W #imm,Dn does NOT mirror C into X");
}

static void test_cmp_w_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_w_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.W #imm,Dn");
}

static void test_cmp_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, cmp_w_imm_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmp_w_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_imm_opcode(1)); /* R0142's own real CMP.L #4,D1 */
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0142's own CMP.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0142's own real effect");
}

static void test_cmp_w_imm_dn_does_not_misdecode_b_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_does_not_misdecode_b_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_b_imm_opcode(1)); /* this Release's own real CMP.B #4,D1 */
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "CMP.B #imm,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_cmp_w_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_w_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_w_ai_opcode(1, 0)); /* R0125's own real CMP.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "R0125's own CMP.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0125's own real effect");
}

static void test_cmp_w_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_w_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, cmp_w_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, cmp_w_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 3u);
    am_memory_write16(&memory_b, 0x00000012u, 3u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.W #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_cmp_w_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_w_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;
    for (i = 0; i < 4; i++) {
        uint32_t op_addr = 0x00000200u + (uint32_t)(i * 4);
        uint16_t op = cmp_w_imm_opcode(0);
        am_memory_write16(&memory_a, op_addr, op);
        am_memory_write16(&memory_b, op_addr, op);
        am_memory_write16(&memory_a, op_addr + 2u, 1u);
        am_memory_write16(&memory_b, op_addr + 2u, 1u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 20u, "D0 is still 20 after four repeated comparisons - CMP never accumulates");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.W #imm,Dn sequence twice is reproducible");
}

/* ===================== CMPI.B/.W/.L #imm,Dn (R0265) =====================
 *
 * A genuinely SEPARATE opcode from CMP.B/W/L #imm,Dn tested above
 * (top nibble 0000, not 0xB) - see AM_CPU_OPCODE_CMPI_B_DN_MASK's own
 * doc comment in am_cpu.h for the full derivation of why both
 * encodings exist independently on real hardware.
 */

static uint16_t cmpi_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_CMPI_B_DN_MATCH | reg); }
static uint16_t cmpi_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_CMPI_W_DN_MATCH | reg); }
static uint16_t cmpi_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_DN_MATCH | reg); }

static void test_cmpi_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, cmpi_l_opcode(3u));
    am_memory_write32(&memory, 0x00000302u, 0x00000005u);
    cpu.pc = 0x00000300u;
    cpu.d[3] = 0x0000000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000306u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words");
    CHECK(cpu.d[3] == 0x0000000Au, "D3 is completely unchanged - CMPI computes for flags only");
    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C)) == 0u,
          "D3(10) - #5 = 5, positive nonzero, no borrow/overflow: N=Z=V=C=0");
}

static void test_cmpi_l_v_flag_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_v_flag_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, cmpi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000312u, 0xFFFFFFFFu); /* immediate = -1 */
    cpu.pc = 0x00000310u;
    cpu.d[1] = 0x7FFFFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x7FFFFFFFu, "D1 unchanged");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** 0x7FFFFFFF - (-1) = 0x80000000: signed overflow, V=1 - the "
          "same boundary handle_cmp_l_dn_dn's own spec already established, reused verbatim");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C=1: 0x7FFFFFFF < 0xFFFFFFFF unsigned");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N=1: result 0x80000000 has its top bit set");
}

static void test_cmpi_l_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmpi_l_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, cmpi_l_opcode(1u)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_cmpi_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, cmpi_l_opcode(2u));
    am_memory_write32(&memory, 0x00000322u, 0x00000001u);
    cpu.pc = 0x00000320u;
    poison_registers(&cpu);
    cpu.d[2] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000005u, "D2 (the compared-against register) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmpi_l_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_cmpi_l_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, cmpi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000332u, 0xFFFFFFFFu);
    cpu.pc = 0x00000330u;
    cpu.d[1] = 0x00000000u; /* 0 - (-1): borrow via C, X must NOT mirror it */
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set - CMPI does NOT mirror C into X");
}

static void test_cmpi_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmpi_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, cmpi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000342u, 0x00000001u);
    cpu.pc = 0x00000340u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMPI.L");
}

static void test_cmpi_l_does_not_misdecode_general_cmp_imm_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_does_not_misdecode_general_cmp_imm_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* R0142's own real CMP.L #imm,Dn shape (top nibble 0xB, opmode 010, ea=immediate) */
    am_memory_write16(&memory, 0x00000350u, cmp_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000352u, 4u);
    cpu.pc = 0x00000350u;
    cpu.d[1] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "the already-implemented CMP-general-opcode-with-immediate-EA "
          "shape (top nibble 0xB) still decodes to its OWN real effect, unaffected by this Release's own "
          "new top-nibble-0000 row - the two encodings never collide");
}

static void test_cmpi_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmpi_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000360u, cmpi_l_opcode(2u));
    am_memory_write16(&memory_b, 0x00000360u, cmpi_l_opcode(2u));
    am_memory_write32(&memory_a, 0x00000362u, 5u);
    am_memory_write32(&memory_b, 0x00000362u, 5u);
    cpu_a.pc = 0x00000360u;
    cpu_b.pc = 0x00000360u;
    cpu_a.d[2] = 10u;
    cpu_b.d[2] = 10u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMPI.L with identical starting state are byte-for-byte identical");
}

static void test_cmpi_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, cmpi_b_opcode(3u));
    am_memory_write16(&memory, 0x00000372u, 0x0005u);
    cpu.pc = 0x00000370u;
    cpu.d[3] = 0x1234000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.B #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000374u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234000Au, "D3 is completely unchanged, including its own upper 24 bits");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "D3's low byte (0xA) - #5 = 5, nonzero: Z=0");
}

static void test_cmpi_b_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_b_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, cmpi_l_opcode(3u));
    am_memory_write32(&memory, 0x00000382u, 0x0000000Au);
    cpu.pc = 0x00000380u;
    cpu.d[3] = 0x0000000Au;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.L (size field 10) still decodes to its own real effect, "
          "unaffected by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000390u, cmpi_w_opcode(3u));
    am_memory_write16(&memory, 0x00000392u, 0x000Au);
    cpu.pc = 0x00000390u;
    cpu.d[3] = 0x0000000Au;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.W (size field 01) still decodes to its own real effect, "
          "unaffected by this Release's own new size-00 row");
}

static void test_cmpi_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003A0u, cmpi_w_opcode(3u));
    am_memory_write16(&memory, 0x000003A2u, 0x0005u);
    cpu.pc = 0x000003A0u;
    cpu.d[3] = 0x1234000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.W #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x000003A4u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234000Au, "D3 is completely unchanged, including its own upper 16 bits");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "D3's low word (0xA) - #5 = 5, nonzero: Z=0");
}

static void test_cmpi_w_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_w_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003B0u, cmpi_l_opcode(3u));
    am_memory_write32(&memory, 0x000003B2u, 0x0000000Au);
    cpu.pc = 0x000003B0u;
    cpu.d[3] = 0x0000000Au;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.L (size field 10) still decodes to its own real effect, "
          "unaffected by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003C0u, cmpi_b_opcode(3u));
    am_memory_write16(&memory, 0x000003C2u, 0x000Au);
    cpu.pc = 0x000003C0u;
    cpu.d[3] = 0x0000000Au;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.B (size field 00) still decodes to its own real effect, "
          "unaffected by this Release's own new size-01 row");
}


/* ================================================================== */
/* R0360 - CMP.L An,Dn: the address-register source column, proved   */
/* missing by the first real compiled 68000 binaries (R0359). Same    */
/* flag semantics as the frozen Dn,Dn handler with the source read    */
/* switched to the address-register file.                             */
/* ================================================================== */

static uint16_t cmp_l_an_dn_opcode(unsigned dst, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_AN_DN_MATCH | (dst << 9) | src_an);
}

static void test_cmp_l_an_dn_computes_from_the_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_an_dn_computes_from_the_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_an_dn_opcode(1, 2));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 100u;
    cpu.a[2] = 40u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L A2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 100u, "D1 holds the comparison of of D1 and A2 - CMP stores NOTHING, so D1 is untouched");
    CHECK(cpu.a[2] == 40u, "A2 - the source - is unchanged");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_cmp_l_an_dn_sets_flags_like_its_dn_dn_sibling(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_an_dn_sets_flags_like_its_dn_dn_sibling\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_an_dn_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 5u;
    cpu.a[1] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear - no signed overflow here");
}

static void test_cmp_l_an_dn_uses_a7_when_the_source_is_seven(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_an_dn_uses_a7_when_the_source_is_seven\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_an_dn_opcode(3, 7));
    cpu.pc = 0x00000010u;
    cpu.d[3] = 1000u;
    cpu.sr = 0u;             /* user mode: A7 is the USP */
    cpu.usp = 250u;
    cpu.ssp = 999999u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L A7,D3 returns AM_OK");
    CHECK(cpu.d[3] == 1000u,
          "A7 resolves through the ACTIVE stack pointer (the USP in user mode), "
          "not the supervisor one");
}

static void test_cmp_l_an_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_an_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_an_dn_opcode(5, 3));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 7u;
    cpu.a[3] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u,
          "no other data register is disturbed");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[2] == 0xBEEF0002u && cpu.a[3] == 3u,
          "no address register is disturbed, the source included");
}

static void test_cmp_l_an_dn_publishes_its_exact_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_l_an_dn_publishes_its_exact_cell\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_l_an_dn_opcode(1, 2));
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
              && cpu.last_instruction_timing.n == 6u
              && cpu.last_instruction_timing.r == 1u
              && cpu.last_instruction_timing.w == 0u,
          "CMP.L An,Dn publishes Table 8-4 CMP op<ea>,Dn long (no bump) + An = 0(0/0): 6(1/0)");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic verification "
           "(R0012: CMP.L, R0015: CMP.B/W, R0124: CMP.L (An),Dn, "
           "R0125: CMP.B/W (An),Dn, R0126: CMP.L (An)+,Dn, "
           "R0127: CMP.B/W (An)+,Dn, R0128: CMP.L -(An),Dn, "
           "R0129: CMP.B/W -(An),Dn, R0130: CMP.L (d16,An),Dn, "
           "R0131: CMP.B/W (d16,An),Dn, R0132: CMP.L (d8,An,Xn),Dn, "
           "R0133: CMP.B/W (d8,An,Xn),Dn, R0134: CMP.L (xxx).W,Dn, "
           "R0135: CMP.B/W (xxx).W,Dn, R0136: CMP.L (xxx).L,Dn, "
           "R0137: CMP.B/W (xxx).L,Dn, R0138: CMP.L (d16,PC),Dn, "
           "R0139: CMP.B/W (d16,PC),Dn, R0140: CMP.L (d8,PC,Xn),Dn, "
           "R0141: CMP.B/W (d8,PC,Xn),Dn, R0142: CMP.L #imm,Dn, "
           "R0143: CMP.B/W #imm,Dn) ===\n\n");

    /* CMP.L (R0012) */
    test_cmp_returns_ok_and_advances_pc();
    test_cmp_does_not_modify_destination_register();
    test_cmp_does_not_modify_source_register();
    test_cmp_leaves_every_register_completely_unchanged();
    test_cmp_sets_n_for_negative_comparison();
    test_cmp_sets_z_for_equal_values();
    test_cmp_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_v_clear_c_set_ordinary_borrow();
    test_cmp_v_clear_c_clear_normal_case();
    test_cmp_leaves_x_unaffected_when_set();
    test_cmp_leaves_x_unaffected_when_clear();
    test_cmp_leaves_system_byte_unaffected();
    test_cmp_same_register_source_and_destination_sets_z_and_modifies_nothing();
    test_cmp_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_does_not_misdecode_cmp_b_shaped_opcode();
    test_cmp_does_not_misdecode_cmp_w_shaped_opcode();
    test_cmp_does_not_misdecode_opmode_100_shaped_opcode();
    test_cmp_is_deterministic_across_instances();
    test_cmp_repeated_n_times_is_reproducible();

    /* CMP.B (R0015) */
    test_cmp_b_does_not_modify_destination_register();
    test_cmp_b_does_not_modify_source_register();
    test_cmp_b_leaves_every_register_completely_unchanged();
    test_cmp_b_extracts_register_fields_without_mixing_low();
    test_cmp_b_extracts_register_fields_without_mixing_high();
    test_cmp_b_source_stale_upper_bits_do_not_affect_comparison();
    test_cmp_b_sets_n_for_negative_comparison();
    test_cmp_b_sets_z_for_equal_values();
    test_cmp_b_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_b_v_clear_c_set_ordinary_borrow();
    test_cmp_b_v_clear_c_clear_normal_case();
    test_cmp_b_leaves_x_unaffected_when_set();
    test_cmp_b_leaves_x_unaffected_when_clear();
    test_cmp_b_leaves_system_byte_unaffected();
    test_cmp_b_same_register_source_and_destination_sets_z_and_modifies_nothing();
    test_cmp_b_is_deterministic_across_instances();
    test_cmp_b_repeated_n_times_is_reproducible();

    /* CMP.W (R0015) */
    test_cmp_w_does_not_modify_destination_register();
    test_cmp_w_does_not_modify_source_register();
    test_cmp_w_leaves_every_register_completely_unchanged();
    test_cmp_w_extracts_register_fields_without_mixing_low();
    test_cmp_w_extracts_register_fields_without_mixing_high();
    test_cmp_w_source_stale_upper_bits_do_not_affect_comparison();
    test_cmp_w_sets_n_for_negative_comparison();
    test_cmp_w_sets_z_for_equal_values();
    test_cmp_w_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_w_v_clear_c_set_ordinary_borrow();
    test_cmp_w_v_clear_c_clear_normal_case();
    test_cmp_w_leaves_x_unaffected_when_set();
    test_cmp_w_leaves_x_unaffected_when_clear();
    test_cmp_w_leaves_system_byte_unaffected();
    test_cmp_w_same_register_source_and_destination_sets_z_and_modifies_nothing();
    test_cmp_w_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_w_is_deterministic_across_instances();
    test_cmp_w_repeated_n_times_is_reproducible();

    /* Cross-size (R0015) */
    test_cmp_size_field_discriminates_b_w_l();

    /* CMP.L (An),Dn (R0124) */
    test_cmp_l_ai_returns_ok_and_advances_pc();
    test_cmp_l_ai_computes_comparison_but_never_stores();
    test_cmp_l_ai_leaves_address_register_unchanged();
    test_cmp_l_ai_leaves_every_register_completely_unchanged();
    test_cmp_l_ai_sets_n_for_negative_comparison();
    test_cmp_l_ai_sets_z_for_equal_values();
    test_cmp_l_ai_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_ai_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_l_ai_v_clear_c_set_ordinary_borrow();
    test_cmp_l_ai_v_clear_c_clear_normal_case();
    test_cmp_l_ai_leaves_x_unaffected_when_set();
    test_cmp_l_ai_leaves_x_unaffected_when_clear();
    test_cmp_l_ai_leaves_system_byte_unaffected();
    test_cmp_l_ai_uses_usp_for_a7_in_user_mode();
    test_cmp_l_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_cmp_l_ai_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_ai_does_not_misdecode_dn_dn_shape();
    test_cmp_l_ai_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_ai_is_deterministic_across_instances();
    test_cmp_l_ai_repeated_n_times_is_reproducible();

    /* CMP.B (An),Dn (R0125) */
    test_cmp_b_ai_dn_returns_ok_and_advances_pc();
    test_cmp_b_ai_dn_computes_comparison_but_never_stores();
    test_cmp_b_ai_dn_leaves_address_register_unchanged();
    test_cmp_b_ai_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_ai_dn_sets_n_for_negative_comparison();
    test_cmp_b_ai_dn_sets_z_for_equal_values();
    test_cmp_b_ai_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_ai_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_b_ai_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_b_ai_dn_v_clear_c_clear_normal_case();
    test_cmp_b_ai_dn_leaves_x_unaffected_when_set();
    test_cmp_b_ai_dn_leaves_x_unaffected_when_clear();
    test_cmp_b_ai_dn_leaves_system_byte_unaffected();
    test_cmp_b_ai_dn_uses_usp_for_a7_in_user_mode();
    test_cmp_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_cmp_b_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_ai_dn_does_not_misdecode_l_ai_dn_shape();
    test_cmp_b_ai_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_b_ai_dn_is_deterministic_across_instances();
    test_cmp_b_ai_dn_repeated_n_times_is_reproducible();

    /* CMP.W (An),Dn (R0125) */
    test_cmp_w_ai_dn_returns_ok_and_advances_pc();
    test_cmp_w_ai_dn_computes_comparison_but_never_stores();
    test_cmp_w_ai_dn_leaves_address_register_unchanged();
    test_cmp_w_ai_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_ai_dn_sets_n_for_negative_comparison();
    test_cmp_w_ai_dn_sets_z_for_equal_values();
    test_cmp_w_ai_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_ai_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_w_ai_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_w_ai_dn_v_clear_c_clear_normal_case();
    test_cmp_w_ai_dn_leaves_x_unaffected_when_set();
    test_cmp_w_ai_dn_leaves_x_unaffected_when_clear();
    test_cmp_w_ai_dn_leaves_system_byte_unaffected();
    test_cmp_w_ai_dn_uses_usp_for_a7_in_user_mode();
    test_cmp_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_cmp_w_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_ai_dn_does_not_misdecode_l_ai_dn_shape();
    test_cmp_w_ai_dn_does_not_misdecode_b_ai_dn_shape();
    test_cmp_w_ai_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_w_ai_dn_is_deterministic_across_instances();
    test_cmp_w_ai_dn_repeated_n_times_is_reproducible();

    /* CMP.L (An)+,Dn (R0126) */
    test_cmp_l_pi_dn_returns_ok_and_advances_pc();
    test_cmp_l_pi_dn_computes_comparison_but_never_stores();
    test_cmp_l_pi_dn_increments_address_register_by_four();
    test_cmp_l_pi_dn_reads_before_incrementing();
    test_cmp_l_pi_dn_targets_correct_registers_only();
    test_cmp_l_pi_dn_sets_n_for_negative_comparison();
    test_cmp_l_pi_dn_sets_z_for_equal_values();
    test_cmp_l_pi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_pi_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_l_pi_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_l_pi_dn_v_clear_c_clear_normal_case();
    test_cmp_l_pi_dn_leaves_x_unaffected_when_set();
    test_cmp_l_pi_dn_leaves_x_unaffected_when_clear();
    test_cmp_l_pi_dn_leaves_system_byte_unaffected();
    test_cmp_l_pi_dn_uses_usp_for_a7_in_user_mode();
    test_cmp_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_cmp_l_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_pi_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_l_pi_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_pi_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_pi_dn_is_deterministic_across_instances();
    test_cmp_l_pi_dn_repeated_n_times_is_reproducible();

    /* CMP.B (An)+,Dn (R0127) */
    test_cmp_b_pi_dn_returns_ok_and_advances_pc();
    test_cmp_b_pi_dn_computes_comparison_but_never_stores();
    test_cmp_b_pi_dn_increments_address_register_by_one();
    test_cmp_b_pi_dn_a7_increments_by_two_for_stack_alignment();
    test_cmp_b_pi_dn_reads_before_incrementing();
    test_cmp_b_pi_dn_targets_correct_registers_only();
    test_cmp_b_pi_dn_sets_n_for_negative_comparison();
    test_cmp_b_pi_dn_sets_z_for_equal_values();
    test_cmp_b_pi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_pi_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_b_pi_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_b_pi_dn_v_clear_c_clear_normal_case();
    test_cmp_b_pi_dn_leaves_x_unaffected_when_set();
    test_cmp_b_pi_dn_leaves_x_unaffected_when_clear();
    test_cmp_b_pi_dn_leaves_system_byte_unaffected();
    test_cmp_b_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_pi_dn_does_not_misdecode_l_pi_dn_shape();
    test_cmp_b_pi_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_b_pi_dn_is_deterministic_across_instances();
    test_cmp_b_pi_dn_repeated_n_times_is_reproducible();

    /* CMP.W (An)+,Dn (R0127) */
    test_cmp_w_pi_dn_returns_ok_and_advances_pc();
    test_cmp_w_pi_dn_computes_comparison_but_never_stores();
    test_cmp_w_pi_dn_increments_address_register_by_two();
    test_cmp_w_pi_dn_reads_before_incrementing();
    test_cmp_w_pi_dn_targets_correct_registers_only();
    test_cmp_w_pi_dn_sets_n_for_negative_comparison();
    test_cmp_w_pi_dn_sets_z_for_equal_values();
    test_cmp_w_pi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_pi_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_w_pi_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_w_pi_dn_v_clear_c_clear_normal_case();
    test_cmp_w_pi_dn_leaves_x_unaffected_when_set();
    test_cmp_w_pi_dn_leaves_x_unaffected_when_clear();
    test_cmp_w_pi_dn_leaves_system_byte_unaffected();
    test_cmp_w_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_pi_dn_does_not_misdecode_l_pi_dn_shape();
    test_cmp_w_pi_dn_does_not_misdecode_b_pi_dn_shape();
    test_cmp_w_pi_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_w_pi_dn_is_deterministic_across_instances();
    test_cmp_w_pi_dn_repeated_n_times_is_reproducible();

    /* CMP.L -(An),Dn (R0128) */
    test_cmp_l_pd_dn_returns_ok_and_advances_pc();
    test_cmp_l_pd_dn_computes_comparison_but_never_stores();
    test_cmp_l_pd_dn_decrements_address_register_by_four();
    test_cmp_l_pd_dn_reads_at_decremented_address();
    test_cmp_l_pd_dn_targets_correct_registers_only();
    test_cmp_l_pd_dn_sets_n_for_negative_comparison();
    test_cmp_l_pd_dn_sets_z_for_equal_values();
    test_cmp_l_pd_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_pd_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_l_pd_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_l_pd_dn_v_clear_c_clear_normal_case();
    test_cmp_l_pd_dn_leaves_x_unaffected_when_set();
    test_cmp_l_pd_dn_leaves_x_unaffected_when_clear();
    test_cmp_l_pd_dn_leaves_system_byte_unaffected();
    test_cmp_l_pd_dn_uses_usp_for_a7_in_user_mode();
    test_cmp_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_cmp_l_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_pd_dn_does_not_misdecode_pi_dn_shape();
    test_cmp_l_pd_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_pd_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_pd_dn_is_deterministic_across_instances();
    test_cmp_l_pd_dn_repeated_n_times_is_reproducible();

    /* CMP.B -(An),Dn (R0129) */
    test_cmp_b_pd_dn_returns_ok_and_advances_pc();
    test_cmp_b_pd_dn_computes_comparison_but_never_stores();
    test_cmp_b_pd_dn_decrements_address_register_by_one();
    test_cmp_b_pd_dn_a7_decrements_by_two_for_stack_alignment();
    test_cmp_b_pd_dn_reads_at_decremented_address();
    test_cmp_b_pd_dn_targets_correct_registers_only();
    test_cmp_b_pd_dn_sets_n_for_negative_comparison();
    test_cmp_b_pd_dn_sets_z_for_equal_values();
    test_cmp_b_pd_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_pd_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_b_pd_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_b_pd_dn_v_clear_c_clear_normal_case();
    test_cmp_b_pd_dn_leaves_x_unaffected_when_set();
    test_cmp_b_pd_dn_leaves_x_unaffected_when_clear();
    test_cmp_b_pd_dn_leaves_system_byte_unaffected();
    test_cmp_b_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_pd_dn_does_not_misdecode_l_pd_dn_shape();
    test_cmp_b_pd_dn_does_not_misdecode_pi_dn_shape();
    test_cmp_b_pd_dn_is_deterministic_across_instances();
    test_cmp_b_pd_dn_repeated_n_times_is_reproducible();

    /* CMP.W -(An),Dn (R0129) */
    test_cmp_w_pd_dn_returns_ok_and_advances_pc();
    test_cmp_w_pd_dn_computes_comparison_but_never_stores();
    test_cmp_w_pd_dn_decrements_address_register_by_two();
    test_cmp_w_pd_dn_reads_at_decremented_address();
    test_cmp_w_pd_dn_targets_correct_registers_only();
    test_cmp_w_pd_dn_sets_n_for_negative_comparison();
    test_cmp_w_pd_dn_sets_z_for_equal_values();
    test_cmp_w_pd_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_pd_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_w_pd_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_w_pd_dn_v_clear_c_clear_normal_case();
    test_cmp_w_pd_dn_leaves_x_unaffected_when_set();
    test_cmp_w_pd_dn_leaves_x_unaffected_when_clear();
    test_cmp_w_pd_dn_leaves_system_byte_unaffected();
    test_cmp_w_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_pd_dn_does_not_misdecode_l_pd_dn_shape();
    test_cmp_w_pd_dn_does_not_misdecode_b_pd_dn_shape();
    test_cmp_w_pd_dn_does_not_misdecode_pi_dn_shape();
    test_cmp_w_pd_dn_is_deterministic_across_instances();
    test_cmp_w_pd_dn_repeated_n_times_is_reproducible();

    /* CMP.L (d16,An),Dn (R0130) */
    test_cmp_l_di_dn_returns_ok_and_advances_pc();
    test_cmp_l_di_dn_computes_comparison_but_never_stores();
    test_cmp_l_di_dn_adds_positive_displacement();
    test_cmp_l_di_dn_adds_negative_displacement();
    test_cmp_l_di_dn_zero_displacement_behaves_like_ai();
    test_cmp_l_di_dn_leaves_address_register_unchanged();
    test_cmp_l_di_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_di_dn_sets_n_for_negative_comparison();
    test_cmp_l_di_dn_sets_z_for_equal_values();
    test_cmp_l_di_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_di_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_l_di_dn_v_clear_c_clear_normal_case();
    test_cmp_l_di_dn_leaves_x_unaffected_when_set();
    test_cmp_l_di_dn_leaves_x_unaffected_when_clear();
    test_cmp_l_di_dn_leaves_system_byte_unaffected();
    test_cmp_l_di_dn_uses_usp_for_a7_in_user_mode();
    test_cmp_l_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_cmp_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_di_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_l_di_dn_does_not_misdecode_pi_dn_shape();
    test_cmp_l_di_dn_does_not_misdecode_pd_dn_shape();
    test_cmp_l_di_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_di_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_di_dn_is_deterministic_across_instances();
    test_cmp_l_di_dn_repeated_n_times_is_reproducible();

    /* CMP.B (d16,An),Dn (R0131) */
    test_cmp_b_di_dn_returns_ok_and_advances_pc();
    test_cmp_b_di_dn_computes_comparison_but_never_stores();
    test_cmp_b_di_dn_adds_negative_displacement();
    test_cmp_b_di_dn_leaves_address_register_unchanged();
    test_cmp_b_di_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_di_dn_sets_n_for_negative_comparison();
    test_cmp_b_di_dn_sets_z_for_equal_values();
    test_cmp_b_di_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_di_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_b_di_dn_leaves_x_unaffected_when_set();
    test_cmp_b_di_dn_leaves_x_unaffected_when_clear();
    test_cmp_b_di_dn_leaves_system_byte_unaffected();
    test_cmp_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_di_dn_does_not_misdecode_l_di_dn_shape();
    test_cmp_b_di_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_b_di_dn_is_deterministic_across_instances();
    test_cmp_b_di_dn_repeated_n_times_is_reproducible();

    /* CMP.W (d16,An),Dn (R0131) */
    test_cmp_w_di_dn_returns_ok_and_advances_pc();
    test_cmp_w_di_dn_computes_comparison_but_never_stores();
    test_cmp_w_di_dn_adds_negative_displacement();
    test_cmp_w_di_dn_leaves_address_register_unchanged();
    test_cmp_w_di_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_di_dn_sets_n_for_negative_comparison();
    test_cmp_w_di_dn_sets_z_for_equal_values();
    test_cmp_w_di_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_di_dn_v_clear_c_set_ordinary_borrow();
    test_cmp_w_di_dn_leaves_x_unaffected_when_set();
    test_cmp_w_di_dn_leaves_x_unaffected_when_clear();
    test_cmp_w_di_dn_leaves_system_byte_unaffected();
    test_cmp_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_di_dn_does_not_misdecode_l_di_dn_shape();
    test_cmp_w_di_dn_does_not_misdecode_b_di_dn_shape();
    test_cmp_w_di_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_w_di_dn_is_deterministic_across_instances();
    test_cmp_w_di_dn_repeated_n_times_is_reproducible();

    /* CMP.L (d8,An,Xn),Dn (R0132) */
    test_cmp_l_ix_dn_returns_ok_and_advances_pc();
    test_cmp_l_ix_dn_computes_comparison_but_never_stores();
    test_cmp_l_ix_dn_uses_data_register_as_index_word_sized();
    test_cmp_l_ix_dn_uses_address_register_as_index();
    test_cmp_l_ix_dn_adds_negative_displacement();
    test_cmp_l_ix_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_ix_dn_sets_n_for_negative_comparison();
    test_cmp_l_ix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_ix_dn_leaves_x_unaffected_when_set();
    test_cmp_l_ix_dn_leaves_x_unaffected_when_clear();
    test_cmp_l_ix_dn_leaves_system_byte_unaffected();
    test_cmp_l_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_cmp_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_cmp_l_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_cmp_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_cmp_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_ix_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_l_ix_dn_does_not_misdecode_di_dn_shape();
    test_cmp_l_ix_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_ix_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_ix_dn_is_deterministic_across_instances();
    test_cmp_l_ix_dn_repeated_n_times_is_reproducible();

    test_cmp_b_ix_dn_returns_ok_and_advances_pc();
    test_cmp_b_ix_dn_computes_comparison_but_never_stores();
    test_cmp_b_ix_dn_uses_address_register_as_index();
    test_cmp_b_ix_dn_adds_negative_displacement();
    test_cmp_b_ix_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_ix_dn_sets_n_for_negative_comparison();
    test_cmp_b_ix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_ix_dn_leaves_x_unaffected_when_set();
    test_cmp_b_ix_dn_leaves_system_byte_unaffected();
    test_cmp_b_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_cmp_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_ix_dn_does_not_misdecode_l_ix_dn_shape();
    test_cmp_b_ix_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_b_ix_dn_is_deterministic_across_instances();
    test_cmp_b_ix_dn_repeated_n_times_is_reproducible();

    test_cmp_w_ix_dn_returns_ok_and_advances_pc();
    test_cmp_w_ix_dn_computes_comparison_but_never_stores();
    test_cmp_w_ix_dn_uses_address_register_as_index();
    test_cmp_w_ix_dn_adds_negative_displacement();
    test_cmp_w_ix_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_ix_dn_sets_n_for_negative_comparison();
    test_cmp_w_ix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_ix_dn_leaves_x_unaffected_when_set();
    test_cmp_w_ix_dn_leaves_system_byte_unaffected();
    test_cmp_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_cmp_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_ix_dn_does_not_misdecode_l_ix_dn_shape();
    test_cmp_w_ix_dn_does_not_misdecode_b_ix_dn_shape();
    test_cmp_w_ix_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_w_ix_dn_is_deterministic_across_instances();
    test_cmp_w_ix_dn_repeated_n_times_is_reproducible();

    test_cmp_l_aw_dn_returns_ok_and_advances_pc();
    test_cmp_l_aw_dn_computes_comparison_but_never_stores();
    test_cmp_l_aw_dn_sign_extends_high_addresses();
    test_cmp_l_aw_dn_zero_address();
    test_cmp_l_aw_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_aw_dn_sets_n_for_negative_comparison();
    test_cmp_l_aw_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_aw_dn_leaves_x_unaffected_when_set();
    test_cmp_l_aw_dn_leaves_system_byte_unaffected();
    test_cmp_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_aw_dn_does_not_misdecode_ix_dn_shape();
    test_cmp_l_aw_dn_does_not_misdecode_di_dn_shape();
    test_cmp_l_aw_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_aw_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_aw_dn_is_deterministic_across_instances();
    test_cmp_l_aw_dn_repeated_n_times_is_reproducible();

    test_cmp_b_aw_dn_returns_ok_and_advances_pc();
    test_cmp_b_aw_dn_computes_comparison_but_never_stores();
    test_cmp_b_aw_dn_sign_extends_high_addresses();
    test_cmp_b_aw_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_aw_dn_sets_n_for_negative_comparison();
    test_cmp_b_aw_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_aw_dn_leaves_x_unaffected_when_set();
    test_cmp_b_aw_dn_leaves_system_byte_unaffected();
    test_cmp_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_cmp_b_aw_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_b_aw_dn_is_deterministic_across_instances();
    test_cmp_b_aw_dn_repeated_n_times_is_reproducible();

    test_cmp_w_aw_dn_returns_ok_and_advances_pc();
    test_cmp_w_aw_dn_computes_comparison_but_never_stores();
    test_cmp_w_aw_dn_sign_extends_high_addresses();
    test_cmp_w_aw_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_aw_dn_sets_n_for_negative_comparison();
    test_cmp_w_aw_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_aw_dn_leaves_x_unaffected_when_set();
    test_cmp_w_aw_dn_leaves_system_byte_unaffected();
    test_cmp_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_cmp_w_aw_dn_does_not_misdecode_b_aw_dn_shape();
    test_cmp_w_aw_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_w_aw_dn_is_deterministic_across_instances();
    test_cmp_w_aw_dn_repeated_n_times_is_reproducible();

    test_cmp_l_al_dn_returns_ok_and_advances_pc();
    test_cmp_l_al_dn_computes_comparison_but_never_stores();
    test_cmp_l_al_dn_high_addresses_are_not_sign_extended();
    test_cmp_l_al_dn_zero_address();
    test_cmp_l_al_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_al_dn_sets_n_for_negative_comparison();
    test_cmp_l_al_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_al_dn_leaves_x_unaffected_when_set();
    test_cmp_l_al_dn_leaves_system_byte_unaffected();
    test_cmp_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_al_dn_does_not_misdecode_aw_dn_shape();
    test_cmp_l_al_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_l_al_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_al_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_al_dn_is_deterministic_across_instances();
    test_cmp_l_al_dn_repeated_n_times_is_reproducible();

    test_cmp_b_al_dn_returns_ok_and_advances_pc();
    test_cmp_b_al_dn_computes_comparison_but_never_stores();
    test_cmp_b_al_dn_high_addresses_are_not_sign_extended();
    test_cmp_b_al_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_al_dn_sets_n_for_negative_comparison();
    test_cmp_b_al_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_al_dn_leaves_x_unaffected_when_set();
    test_cmp_b_al_dn_leaves_system_byte_unaffected();
    test_cmp_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_al_dn_does_not_misdecode_l_al_dn_shape();
    test_cmp_b_al_dn_does_not_misdecode_aw_dn_shape();
    test_cmp_b_al_dn_is_deterministic_across_instances();
    test_cmp_b_al_dn_repeated_n_times_is_reproducible();

    test_cmp_w_al_dn_returns_ok_and_advances_pc();
    test_cmp_w_al_dn_computes_comparison_but_never_stores();
    test_cmp_w_al_dn_high_addresses_are_not_sign_extended();
    test_cmp_w_al_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_al_dn_sets_n_for_negative_comparison();
    test_cmp_w_al_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_al_dn_leaves_x_unaffected_when_set();
    test_cmp_w_al_dn_leaves_system_byte_unaffected();
    test_cmp_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_al_dn_does_not_misdecode_l_al_dn_shape();
    test_cmp_w_al_dn_does_not_misdecode_b_al_dn_shape();
    test_cmp_w_al_dn_does_not_misdecode_aw_dn_shape();
    test_cmp_w_al_dn_is_deterministic_across_instances();
    test_cmp_w_al_dn_repeated_n_times_is_reproducible();

    test_cmp_l_pcdi_dn_returns_ok_and_advances_pc();
    test_cmp_l_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_cmp_l_pcdi_dn_computes_comparison_but_never_stores();
    test_cmp_l_pcdi_dn_adds_negative_displacement();
    test_cmp_l_pcdi_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_pcdi_dn_sets_n_for_negative_comparison();
    test_cmp_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_pcdi_dn_leaves_x_unaffected_when_set();
    test_cmp_l_pcdi_dn_leaves_system_byte_unaffected();
    test_cmp_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_l_pcdi_dn_does_not_misdecode_al_dn_shape();
    test_cmp_l_pcdi_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_pcdi_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_pcdi_dn_is_deterministic_across_instances();
    test_cmp_l_pcdi_dn_repeated_n_times_is_reproducible();

    test_cmp_b_pcdi_dn_returns_ok_and_advances_pc();
    test_cmp_b_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_cmp_b_pcdi_dn_computes_comparison_but_never_stores();
    test_cmp_b_pcdi_dn_adds_negative_displacement();
    test_cmp_b_pcdi_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_pcdi_dn_sets_n_for_negative_comparison();
    test_cmp_b_pcdi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_pcdi_dn_leaves_x_unaffected_when_set();
    test_cmp_b_pcdi_dn_leaves_system_byte_unaffected();
    test_cmp_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape();
    test_cmp_b_pcdi_dn_does_not_misdecode_al_dn_shape();
    test_cmp_b_pcdi_dn_is_deterministic_across_instances();
    test_cmp_b_pcdi_dn_repeated_n_times_is_reproducible();

    test_cmp_w_pcdi_dn_returns_ok_and_advances_pc();
    test_cmp_w_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_cmp_w_pcdi_dn_computes_comparison_but_never_stores();
    test_cmp_w_pcdi_dn_adds_negative_displacement();
    test_cmp_w_pcdi_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_pcdi_dn_sets_n_for_negative_comparison();
    test_cmp_w_pcdi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_pcdi_dn_leaves_x_unaffected_when_set();
    test_cmp_w_pcdi_dn_leaves_system_byte_unaffected();
    test_cmp_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape();
    test_cmp_w_pcdi_dn_does_not_misdecode_b_pcdi_dn_shape();
    test_cmp_w_pcdi_dn_does_not_misdecode_al_dn_shape();
    test_cmp_w_pcdi_dn_is_deterministic_across_instances();
    test_cmp_w_pcdi_dn_repeated_n_times_is_reproducible();

    test_cmp_l_pcix_dn_returns_ok_and_advances_pc();
    test_cmp_l_pcix_dn_computes_comparison_but_never_stores();
    test_cmp_l_pcix_dn_uses_address_register_as_index();
    test_cmp_l_pcix_dn_adds_negative_displacement();
    test_cmp_l_pcix_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_pcix_dn_sets_n_for_negative_comparison();
    test_cmp_l_pcix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_pcix_dn_leaves_x_unaffected_when_set();
    test_cmp_l_pcix_dn_leaves_system_byte_unaffected();
    test_cmp_l_pcix_dn_uses_usp_for_a7_index_in_user_mode();
    test_cmp_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_cmp_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_pcix_dn_does_not_misdecode_pcdi_dn_shape();
    test_cmp_l_pcix_dn_does_not_misdecode_ix_dn_shape();
    test_cmp_l_pcix_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_pcix_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_pcix_dn_is_deterministic_across_instances();
    test_cmp_l_pcix_dn_repeated_n_times_is_reproducible();

    test_cmp_b_pcix_dn_returns_ok_and_advances_pc();
    test_cmp_b_pcix_dn_computes_comparison_but_never_stores();
    test_cmp_b_pcix_dn_uses_address_register_as_index();
    test_cmp_b_pcix_dn_adds_negative_displacement();
    test_cmp_b_pcix_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_pcix_dn_sets_n_for_negative_comparison();
    test_cmp_b_pcix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_pcix_dn_leaves_x_unaffected_when_set();
    test_cmp_b_pcix_dn_leaves_system_byte_unaffected();
    test_cmp_b_pcix_dn_uses_usp_for_a7_index_in_user_mode();
    test_cmp_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_cmp_b_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_b_pcix_dn_is_deterministic_across_instances();
    test_cmp_b_pcix_dn_repeated_n_times_is_reproducible();

    test_cmp_w_pcix_dn_returns_ok_and_advances_pc();
    test_cmp_w_pcix_dn_computes_comparison_but_never_stores();
    test_cmp_w_pcix_dn_uses_address_register_as_index();
    test_cmp_w_pcix_dn_adds_negative_displacement();
    test_cmp_w_pcix_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_pcix_dn_sets_n_for_negative_comparison();
    test_cmp_w_pcix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_pcix_dn_leaves_x_unaffected_when_set();
    test_cmp_w_pcix_dn_leaves_system_byte_unaffected();
    test_cmp_w_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_cmp_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_cmp_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape();
    test_cmp_w_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_w_pcix_dn_is_deterministic_across_instances();
    test_cmp_w_pcix_dn_repeated_n_times_is_reproducible();

    test_cmp_l_imm_dn_returns_ok_and_advances_pc();
    test_cmp_l_imm_dn_computes_comparison_but_never_stores();
    test_cmp_l_imm_dn_leaves_every_register_completely_unchanged();
    test_cmp_l_imm_dn_sets_n_for_negative_comparison();
    test_cmp_l_imm_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_l_imm_dn_leaves_x_unaffected_when_set();
    test_cmp_l_imm_dn_leaves_system_byte_unaffected();
    test_cmp_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_l_imm_dn_does_not_misdecode_pcix_dn_shape();
    test_cmp_l_imm_dn_does_not_misdecode_pcdi_dn_shape();
    test_cmp_l_imm_dn_does_not_misdecode_al_dn_shape();
    test_cmp_l_imm_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_l_imm_dn_does_not_misdecode_dn_dn_shape();
    test_cmp_l_imm_dn_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_l_imm_dn_is_deterministic_across_instances();
    test_cmp_l_imm_dn_repeated_n_times_is_reproducible();

    test_cmp_b_imm_dn_returns_ok_and_advances_pc();
    test_cmp_b_imm_dn_computes_comparison_but_never_stores();
    test_cmp_b_imm_dn_uses_only_the_low_byte();
    test_cmp_b_imm_dn_leaves_every_register_completely_unchanged();
    test_cmp_b_imm_dn_sets_n_for_negative_comparison();
    test_cmp_b_imm_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_b_imm_dn_leaves_x_unaffected_when_set();
    test_cmp_b_imm_dn_leaves_system_byte_unaffected();
    test_cmp_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_b_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_cmp_b_imm_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_b_imm_dn_is_deterministic_across_instances();
    test_cmp_b_imm_dn_repeated_n_times_is_reproducible();

    test_cmp_w_imm_dn_returns_ok_and_advances_pc();
    test_cmp_w_imm_dn_computes_comparison_but_never_stores();
    test_cmp_w_imm_dn_uses_the_full_word();
    test_cmp_w_imm_dn_leaves_every_register_completely_unchanged();
    test_cmp_w_imm_dn_sets_n_for_negative_comparison();
    test_cmp_w_imm_dn_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_w_imm_dn_leaves_x_unaffected_when_set();
    test_cmp_w_imm_dn_leaves_system_byte_unaffected();
    test_cmp_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_cmp_w_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_cmp_w_imm_dn_does_not_misdecode_b_imm_dn_shape();
    test_cmp_w_imm_dn_does_not_misdecode_ai_dn_shape();
    test_cmp_w_imm_dn_is_deterministic_across_instances();
    test_cmp_w_imm_dn_repeated_n_times_is_reproducible();

    test_cmpi_l_basic();
    test_cmpi_l_v_flag_boundary();
    test_cmpi_l_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_cmpi_l_targets_correct_register_only();
    test_cmpi_l_leaves_x_unaffected_when_set();
    test_cmpi_l_leaves_system_byte_unaffected();
    test_cmpi_l_does_not_misdecode_general_cmp_imm_shape();
    test_cmpi_l_is_deterministic_across_instances();

    test_cmpi_b_basic();
    test_cmpi_b_does_not_misdecode_w_l_shapes();

    test_cmpi_w_basic();
    test_cmpi_w_does_not_misdecode_b_l_shapes();

    /* CMP.L An,Dn - the R0360 real-code slice */
    test_cmp_l_an_dn_computes_from_the_address_register();
    test_cmp_l_an_dn_sets_flags_like_its_dn_dn_sibling();
    test_cmp_l_an_dn_uses_a7_when_the_source_is_seven();
    test_cmp_l_an_dn_targets_correct_registers_only();
    test_cmp_l_an_dn_publishes_its_exact_cell();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
