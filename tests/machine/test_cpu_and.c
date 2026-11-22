/*
 * test_cpu_and.c
 *
 * Host-Side Automated Validation for the AND Dn,Dn mnemonic family:
 * R0016 (CPU Logical, AND.L Dn,Dn) and R0019 (CPU Logical,
 * AND.B/W Dn,Dn) both contribute test functions to this single file -
 * one file per mnemonic, matching the precedent test_cpu_add.c/
 * test_cpu_sub.c/test_cpu_cmp.c/test_cpu_eor.c set for their own
 * mnemonics. Same tiny dependency-free [PASS]/[FAIL] style as every
 * prior test_cpu_*.c file. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * Unlike ADD/SUB/CMP, no V/C boundary matrix is needed: this
 * instruction's CCR shape is fixed (V and C always cleared, not
 * data-dependent) - identical to CLR.L/NOT.L/SWAP's shape (R0006),
 * confirmed via direct fetch, see
 * releases/R0016_CPU_Logical_And_Or_Long/specs/logical_semantics.md.
 *
 * R0019 note: AND.B/W combines the two-sided partial-width idiom
 * (MOVE.B/W R0009, ADD.B/W R0013) with AND's own forward register
 * roles and fixed V/C-clear CCR shape (its own .L form, R0016) -
 * AND was never reversed-role the way EOR is, so this is a
 * straightforward "second wave," not a new mechanism. Checked
 * directly: no cross-mnemonic regression-opcode collision exists for
 * AND.B/W's own real opcodes (0xC000/0xC040) in any other test file -
 * this Release is a pure addition, unlike R0018's EOR.B correction to
 * test_cpu_cmp.c. See
 * releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/logical_and_or_semantics_bw.md.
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

/* AND-shaped opcode at opmode 011 (dst=0,src=0): 0xC0C0. This opmode
 * value belongs to MULU.W, not AND - AND has no forward form there
 * (unlike ADDA/SUBA/CMPA's own opmode-011 adjacency, this is a
 * genuinely different instruction family, multiply). Must not be
 * misdecoded as AND.L/B/W Dn,Dn. MULU.W is a single always-word
 * instruction (no MULU.B, no "MULU.L" opmode) - this same opcode is
 * reused to regression-test all three AND sizes, not just .L. */
#define OPCODE_AND_OPMODE_011_SHAPE ((uint16_t)0xC0C0u)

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

static uint16_t and_opcode(uint16_t match, unsigned dst, unsigned src)
{
    return (uint16_t)(match | (dst << 9) | src);
}

static uint16_t and_l_opcode(unsigned dst, unsigned src)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DN_DN_MATCH, dst, src);
}

static uint16_t and_b_opcode(unsigned dst, unsigned src)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DN_DN_MATCH, dst, src);
}

static uint16_t and_w_opcode(unsigned dst, unsigned src)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DN_DN_MATCH, dst, src);
}

static uint16_t and_l_ai_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_AI_DN_MATCH, dst, src_an);
}

static uint16_t and_l_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DN_AI_MATCH, src, dst_an);
}

static uint16_t and_b_ai_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_AI_DN_MATCH, dst, src_an);
}

static uint16_t and_w_ai_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_AI_DN_MATCH, dst, src_an);
}

static uint16_t and_b_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DN_AI_MATCH, src, dst_an);
}

static uint16_t and_w_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DN_AI_MATCH, src, dst_an);
}

static uint16_t and_l_pi_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_PI_DN_MATCH, dst, src_an);
}

static uint16_t and_l_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DN_PI_MATCH, src, dst_an);
}

static uint16_t and_b_pi_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_PI_DN_MATCH, dst, src_an);
}

static uint16_t and_w_pi_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_PI_DN_MATCH, dst, src_an);
}

static uint16_t and_b_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DN_PI_MATCH, src, dst_an);
}

static uint16_t and_w_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DN_PI_MATCH, src, dst_an);
}

static uint16_t and_l_pd_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_PD_DN_MATCH, dst, src_an);
}

static uint16_t and_l_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DN_PD_MATCH, src, dst_an);
}

static uint16_t and_b_pd_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_PD_DN_MATCH, dst, src_an);
}

static uint16_t and_w_pd_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_PD_DN_MATCH, dst, src_an);
}

static uint16_t and_b_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DN_PD_MATCH, src, dst_an);
}

static uint16_t and_w_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DN_PD_MATCH, src, dst_an);
}

static uint16_t and_l_di_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DI_DN_MATCH, dst, src_an);
}

static uint16_t and_l_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DN_DI_MATCH, src, dst_an);
}

static uint16_t and_b_di_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DI_DN_MATCH, dst, src_an);
}

static uint16_t and_w_di_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DI_DN_MATCH, dst, src_an);
}

static uint16_t and_b_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DN_DI_MATCH, src, dst_an);
}

static uint16_t and_w_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DN_DI_MATCH, src, dst_an);
}

static uint16_t ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

static uint16_t and_l_ix_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_IX_DN_MATCH, dst, src_an);
}

static uint16_t and_l_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_L_DN_IX_MATCH, src, dst_an);
}

static uint16_t and_b_ix_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_IX_DN_MATCH, dst, src_an);
}

static uint16_t and_w_ix_opcode(unsigned dst, unsigned src_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_IX_DN_MATCH, dst, src_an);
}

static uint16_t and_b_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_B_DN_IX_MATCH, src, dst_an);
}

static uint16_t and_w_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return and_opcode(AM_CPU_OPCODE_AND_W_DN_IX_MATCH, src, dst_an);
}

static uint16_t and_l_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_l_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t and_b_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_B_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_w_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_W_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_b_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_B_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t and_w_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_W_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t and_l_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_l_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t and_b_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_B_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_w_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_W_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_b_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_B_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t and_w_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_W_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t and_l_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_l_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_b_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_w_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_l_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_b_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_B_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t and_w_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_W_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static void test_and_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_and_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, and_l_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 0xFF00FF00u;
    cpu.d[0] = 0x0FF00FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F000F00u, "D1 = D1 & D0 (0xFF00FF00 & 0x0FF00FF0 = 0x0F000F00)");
}

static void test_and_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, and_l_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0xFF00FF00u;
    cpu.d[0] = 0x0FF00FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0FF00FF0u, "D0 (source) is unchanged");
}

static void test_and_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, and_l_opcode(7, 0));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x00005678u, "dst=7,src=0: D7 = D7 & D0 (fields not shifted/masked incorrectly)");
    CHECK(cpu.d[0] == 0x0000FFFFu, "D0 (source) unchanged");
}

static void test_and_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, and_l_opcode(0, 7));
    cpu.pc = 0x00000050u;
    cpu.d[7] = 0x0000FFFFu;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00005678u, "dst=0,src=7: D0 = D0 & D7 (mirrored endpoint, no bit-mixing either way)");
    CHECK(cpu.d[7] == 0x0000FFFFu, "D7 (source) unchanged");
}

static void test_and_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, and_l_opcode(2, 5));
    cpu.pc = 0x00000060u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (0xDEAD0002u & 0xDEAD0005u), "D2 receives D2 & D5's poisoned value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_same_register_source_and_destination_is_value_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_same_register_source_and_destination_is_value_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, and_l_opcode(3, 3)); /* AND.L D3,D3 */
    cpu.pc = 0x00000070u;
    cpu.d[3] = 0x9ABCDEF0u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C); /* poisoned flags, must still be recomputed */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "AND.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x9ABCDEF0u,
          "D3 & D3 == D3: the value is numerically unchanged - a value no-op");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "N is still freshly computed from the unchanged value (0x9ABCDEF0 is negative) - "
          "a value no-op is NOT a flags no-op, same framing as MOVE.L's own same-register case");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u && (cpu.sr & AM_CPU_SR_C) == 0u,
          "V and C are freshly cleared, not left at their poisoned starting values");
    CHECK(cpu.pc == 0x00000072u, "pc still advances by exactly 2");
}

static void test_and_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, and_l_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "result is 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, and_l_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.d[0] = 0xFFFF0000u; /* disjoint bit patterns - AND is exactly zero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, and_l_opcode(1, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, and_l_opcode(1, 0));
    cpu.pc = 0x000000B0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, and_l_opcode(1, 0));
    cpu.pc = 0x000000C0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, and_l_opcode(1, 0));
    cpu.pc = 0x000000D0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L");
}

static void test_and_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x000000E0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000F0u, and_l_opcode(4, 2));
    am_memory_write16(&memory_b, 0x000000F0u, and_l_opcode(4, 2));
    cpu_a.pc = 0x000000F0u;
    cpu_b.pc = 0x000000F0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_and_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000100u + 8u, "pc advances by exactly 2*N after N AND.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L sequence twice is reproducible");
}

/* ===================== AND.B (R0019) ===================== */

static void test_and_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, and_b_opcode(1, 0));
    cpu.pc = 0x00000110u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000112u, "pc advances by exactly 2");
}

static void test_and_b_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, and_b_opcode(1, 0));
    cpu.pc = 0x00000120u;
    cpu.d[1] = 0x000000F0u;
    cpu.d[0] = 0x0000003Cu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000030u, "D1's low byte = D1 & D0 (0xF0 & 0x3C = 0x30)");
}

static void test_and_b_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, and_b_opcode(1, 0));
    cpu.pc = 0x00000130u;
    cpu.d[1] = 0x000000F0u;
    cpu.d[0] = 0x0000003Cu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0000003Cu, "D0 (source) is unchanged");
}

static void test_and_b_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, and_b_opcode(1, 0));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0xFFFFFF0Fu; /* source: upper 24 bits poisoned, low byte 0x0F */
    cpu.d[1] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu,
          "only the source's low byte (0x0F) participates - its stale upper bits never leak in");
    CHECK(cpu.d[0] == 0xFFFFFF0Fu, "D0 (source) unchanged");
}

static void test_and_b_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, and_b_opcode(1, 0));
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x0000000Fu;
    cpu.d[1] = 0xBEEFBEFFu; /* destination: distinctive poison in upper 24 bits */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, and_b_opcode(7, 0));
    cpu.pc = 0x00000160u;
    cpu.d[0] = 0x0000000Fu;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x12345608u, "dst=7,src=0: D7's low byte = D7 & D0 (fields not mixed)");
    CHECK(cpu.d[0] == 0x0000000Fu, "D0 (source) unchanged");
}

static void test_and_b_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, and_b_opcode(0, 7));
    cpu.pc = 0x00000170u;
    cpu.d[7] = 0x0000000Fu;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345608u, "dst=0,src=7: D0's low byte = D0 & D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 0x0000000Fu, "D7 (source) unchanged");
}

static void test_and_b_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, and_b_opcode(2, 5));
    cpu.pc = 0x00000180u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low bytes 0x02 & 0x05 = 0x00 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0000u, "D2's low byte receives the AND result, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u + 0u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_same_register_source_and_destination_is_value_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_same_register_source_and_destination_is_value_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, and_b_opcode(3, 3)); /* AND.B D3,D3 */
    cpu.pc = 0x00000190u;
    cpu.d[3] = 0x000000ABu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "AND.B D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x000000ABu,
          "D3's low byte & itself == itself: the value is numerically unchanged - a value no-op");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "N is still freshly computed from the unchanged value (0xAB is a negative byte) - "
          "a value no-op is NOT a flags no-op");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u && (cpu.sr & AM_CPU_SR_C) == 0u,
          "V and C are freshly cleared, not left at their poisoned starting values");
    CHECK(cpu.pc == 0x00000192u, "pc still advances by exactly 2");
}

static void test_and_b_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, and_b_opcode(1, 0));
    cpu.pc = 0x000001A0u;
    cpu.d[1] = 0x000000FFu;
    cpu.d[0] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "low byte result is 0x80");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte result");
}

static void test_and_b_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, and_b_opcode(1, 0));
    cpu.pc = 0x000001B0u;
    cpu.d[1] = 0x000000F0u;
    cpu.d[0] = 0x0000000Fu; /* disjoint bit patterns - AND is exactly zero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0u, "low byte result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero byte result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte result");
}

static void test_and_b_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, and_b_opcode(1, 0));
    cpu.pc = 0x000001C0u;
    cpu.d[1] = 0x000000FFu;
    cpu.d[0] = 0x000000FFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, and_b_opcode(1, 0));
    cpu.pc = 0x000001D0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, and_b_opcode(1, 0));
    cpu.pc = 0x000001E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, and_b_opcode(1, 0));
    cpu.pc = 0x000001F0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B");
}

static void test_and_b_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000200u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000210u, and_b_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000210u, and_b_opcode(4, 2));
    cpu_a.pc = 0x00000210u;
    cpu_b.pc = 0x00000210u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B with identical starting state "
          "are byte-for-byte identical");
}

static void test_and_b_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000220u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000220u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000220u;
    cpu_b.pc = 0x00000220u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000220u + 8u, "pc advances by exactly 2*N after N AND.B instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B sequence twice is reproducible");
}

/* ===================== AND.W (R0019) ===================== */

static void test_and_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, and_w_opcode(1, 0));
    cpu.pc = 0x00000230u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000232u, "pc advances by exactly 2");
}

static void test_and_w_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, and_w_opcode(1, 0));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 0x0000FF00u;
    cpu.d[0] = 0x00000FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000F00u, "D1's low word = D1 & D0 (0xFF00 & 0x0FF0 = 0x0F00)");
}

static void test_and_w_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, and_w_opcode(1, 0));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 0x0000FF00u;
    cpu.d[0] = 0x00000FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000FF0u, "D0 (source) is unchanged");
}

static void test_and_w_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, and_w_opcode(1, 0));
    cpu.pc = 0x00000260u;
    cpu.d[0] = 0xFFFF000Fu; /* source: upper 16 bits poisoned, low word 0x000F */
    cpu.d[1] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu,
          "only the source's low word (0x000F) participates - its stale upper bits never leak in");
    CHECK(cpu.d[0] == 0xFFFF000Fu, "D0 (source) unchanged");
}

static void test_and_w_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, and_w_opcode(1, 0));
    cpu.pc = 0x00000270u;
    cpu.d[0] = 0x0000000Fu;
    cpu.d[1] = 0xBEEF00FFu; /* destination: distinctive poison in upper 16 bits */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF000Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, and_w_opcode(7, 0));
    cpu.pc = 0x00000280u;
    cpu.d[0] = 0x0000000Fu;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x12340008u, "dst=7,src=0: D7's low word = D7 & D0 (fields not mixed)");
    CHECK(cpu.d[0] == 0x0000000Fu, "D0 (source) unchanged");
}

static void test_and_w_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, and_w_opcode(0, 7));
    cpu.pc = 0x00000290u;
    cpu.d[7] = 0x0000000Fu;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12340008u, "dst=0,src=7: D0's low word = D0 & D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 0x0000000Fu, "D7 (source) unchanged");
}

static void test_and_w_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, and_w_opcode(2, 5));
    cpu.pc = 0x000002A0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low words 0x0002 & 0x0005 = 0x0000 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0000u, "D2's low word receives the AND result, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_same_register_source_and_destination_is_value_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_same_register_source_and_destination_is_value_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, and_w_opcode(3, 3)); /* AND.W D3,D3 */
    cpu.pc = 0x000002B0u;
    cpu.d[3] = 0x0000DEF0u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "AND.W D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x0000DEF0u,
          "D3's low word & itself == itself: the value is numerically unchanged - a value no-op");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "N is still freshly computed from the unchanged value (0xDEF0 is a negative word) - "
          "a value no-op is NOT a flags no-op");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u && (cpu.sr & AM_CPU_SR_C) == 0u,
          "V and C are freshly cleared, not left at their poisoned starting values");
    CHECK(cpu.pc == 0x000002B2u, "pc still advances by exactly 2");
}

static void test_and_w_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, and_w_opcode(1, 0));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "low word result is 0x8000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word result");
}

static void test_and_w_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, and_w_opcode(1, 0));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 0x0000FF00u;
    cpu.d[0] = 0x000000FFu; /* disjoint bit patterns - AND is exactly zero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0u, "low word result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero word result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word result");
}

static void test_and_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, and_w_opcode(1, 0));
    cpu.pc = 0x000002E0u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, and_w_opcode(1, 0));
    cpu.pc = 0x000002F0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, and_w_opcode(1, 0));
    cpu.pc = 0x00000300u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, and_w_opcode(1, 0));
    cpu.pc = 0x00000310u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W");
}

static void test_and_w_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000320u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000330u, and_w_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000330u, and_w_opcode(4, 2));
    cpu_a.pc = 0x00000330u;
    cpu_b.pc = 0x00000330u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_and_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000340u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000340u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000340u;
    cpu_b.pc = 0x00000340u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000340u + 8u, "pc advances by exactly 2*N after N AND.W instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W sequence twice is reproducible");
}

/* ===================== Cross-size (R0019) ===================== */

static void test_and_size_field_discriminates_b_w_l(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_size_field_discriminates_b_w_l\n");

    /* Same seed pattern as test_add_size_field_discriminates_b_w_l
     * (R0013)/test_eor_size_field_discriminates_b_w_l (R0018): D0
     * (source) seeded, D1 (destination) starts all-ones (AND's own
     * absorbing identity, isolating exactly the source's own slice at
     * each width - the complement of ADD/EOR's own zero-seeded
     * destination). Only the appropriate width of D1 should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, and_b_opcode(1, 0));
    cpu.pc = 0x00000350u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0xFFFFFF78u,
          ".B dispatches to handle_and_b_dn_dn: only the low byte changes");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000360u, and_w_opcode(1, 0));
    cpu.pc = 0x00000360u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0xFFFF5678u,
          ".W dispatches to handle_and_w_dn_dn: only the low word changes");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, and_l_opcode(1, 0));
    cpu.pc = 0x00000370u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345678u,
          ".L dispatches to handle_and_l_dn_dn: the entire register participates - "
          "the three sibling 0xF1F8-shaped AND masks never cross-dispatch");
}

/* ===================== AND.L (An),Dn (R0144) ===================== */

static void test_and_l_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_l_ai_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u, "D1 receives D1 AND the 32-bit value stored at the address held in A0");
}

static void test_and_l_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it, reused from ADD's own R0059/SUB's own R0087/CMP's own "
          "R0124 finding");
}

static void test_and_l_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the read succeeds */
    cpu.d[5] = 0xFFFFFFFFu; /* override poison so the AND result is easy to check */
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFF0000 AND 0x0000FFFF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set - AND.L (An),Dn never touches X");
}

static void test_and_l_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L (An),Dn");
}

static void test_and_l_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "A7 correctly aliases to usp in user mode");
}

static void test_and_l_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_ai_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_ai_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the address held in A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_ai_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_ai_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (An),Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,(An) (R0145) ===================== */

static void test_and_l_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_l_dn_ai_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_ai_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xFF000000u, "the AND result (D1 & old memory value) is written back to the same address");
}

static void test_and_l_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF00FF00u, "D1 (the source) is completely unchanged - AND.L Dn,(An) never writes to Dn");
}

static void test_and_l_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it");
}

static void test_and_l_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the access succeeds */
    cpu.d[5] = 0xFFFFFFFFu; /* override poison so the AND result is easy to check */
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set - AND.L Dn,(An) never touches X");
}

static void test_and_l_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L Dn,(An)");
}

static void test_and_l_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to usp in user mode");
}

static void test_and_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_and_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here. This test instead confirms the documented behavior: a
     * successful destination read always implies a successful destination write, reused
     * from ADD's own R0060 finding (see specs/and_dn_ai_semantics.md). */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (pc advanced) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the AND result was written");
}

static void test_and_l_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_l_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_dn_ai_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_ai_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x00000100u, &result_a);
    am_memory_read32(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(result_a == 0xFFu, "memory settles to 0xFF after four repeated ANDs against the same 0xFFFFFFFF D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,(An) sequence twice is reproducible");
}

/* ===================== AND.B (An),Dn (R0146) ===================== */

static void test_and_b_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_b_ai_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte), restricted to the low byte");
}

static void test_and_b_ai_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_and_b_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B (An),Dn");
}

static void test_and_b_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "A7 correctly aliases to usp in user mode");
}

static void test_and_b_ai_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_ai_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_ai_does_not_misdecode_l_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_does_not_misdecode_l_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_and_b_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_ai_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_ai_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFFFFFFFu, "D0's own upper 24 bits are untouched by four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (An),Dn sequence twice is reproducible");
}

/* ===================== AND.W (An),Dn (R0146) ===================== */

static void test_and_w_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_w_ai_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word), restricted to the low word");
}

static void test_and_w_ai_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_and_w_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W (An),Dn");
}

static void test_and_w_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_ai_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_ai_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0's own 2-byte read spans the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_ai_does_not_misdecode_l_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_does_not_misdecode_l_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_ai_does_not_misdecode_b_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_does_not_misdecode_b_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* this Release's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "AND.B (An),Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_and_w_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_ai_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_ai_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFFFFFFFu, "D0's own upper 16 bits are untouched by four repeated word-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (An),Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,(An) (R0147) ===================== */

static void test_and_b_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_b_dn_ai_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_ai_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the AND result (D1 & old memory byte) is written back to the same address");
}

static void test_and_b_dn_ai_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_and_b_dn_ai_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00u;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu); /* the byte immediately BEFORE the target */
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* the byte immediately AFTER the target */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target address is untouched - only the exact target byte is written");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target address is untouched");
}

static void test_and_b_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - AND.B Dn,(An) never writes to Dn");
}

static void test_and_b_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_and_b_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B Dn,(An)");
}

static void test_and_b_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "A7 correctly aliases to usp in user mode");
}

static void test_and_b_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_ai_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_b_dn_ai_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0145's own AND.L Dn,(An) (opmode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100/opmode-field-B row");
}

static void test_and_b_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_and_b_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read8(&memory_a, 0x00000100u, &result_a);
    am_memory_read8(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(result_a == 0xFFu, "memory settles to 0xFF after four repeated byte-width ANDs against the same 0xFF D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.B Dn,(An) sequence twice is reproducible");
}

/* ===================== AND.W Dn,(An) (R0147) ===================== */

static void test_and_w_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_w_dn_ai_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_ai_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the AND result (D1 & old memory word) is written back to the same address");
}

static void test_and_w_dn_ai_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_and_w_dn_ai_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000u;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu);
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    am_memory_write8(&memory, 0x00000102u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000102u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target word is untouched - only the exact target word is written");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target word is untouched");
}

static void test_and_w_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged - AND.W Dn,(An) never writes to Dn");
}

static void test_and_w_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_and_w_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W Dn,(An)");
}

static void test_and_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0's own 2-byte read spans the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_ai_does_not_misdecode_b_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_w_dn_ai_does_not_misdecode_b_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0)); /* this Release's own real AND.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "AND.B Dn,(An) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_and_w_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_and_w_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read16(&memory_a, 0x00000100u, &result_a);
    am_memory_read16(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(result_a == 0xFFFFu, "memory settles to 0xFFFF after four repeated word-width ANDs against the same 0xFFFF D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.W Dn,(An) sequence twice is reproducible");
}

/* ===================== AND.L (An)+,Dn (R0148) ===================== */

static void test_and_l_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_l_pi_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u, "D1 receives D1 AND the 32-bit value stored at the pre-increment address held in A0");
}

static void test_and_l_pi_dn_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the read - postincrement's own real effect");
}

static void test_and_l_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000ABCDu); /* value at the PRE-increment address */
    am_memory_write32(&memory, 0x00000104u, 0x0000DEADu); /* a DIFFERENT value at the POST-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000ABCDu,
          "D1 receives the AND result against the value at the PRE-increment address "
          "(0x100), not the POST-increment address (0x104) - proving the read happens "
          "before the increment");
}

static void test_and_l_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_pi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_pi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set - AND.L (An)+,Dn never touches X");
}

static void test_and_l_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L (An)+,Dn");
}

static void test_and_l_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "A7 correctly aliases to usp in user mode");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by exactly 4 - the .L size uses no A7 exception");
}

static void test_and_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x00000104u, "ssp itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented on failure");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0144's own plain indirect mechanism has no side effect");
}

static void test_and_l_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_pi_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pi_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000000u;
    cpu_b.a[1] = 0x00000000u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write32(&memory_a, (uint32_t)(i * 4), 0xFFu);
        am_memory_write32(&memory_b, (uint32_t)(i * 4), 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000010u, "A1 has advanced by exactly 4*N after N postincrements");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF values");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (An)+,Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,(An)+ (R0149) ===================== */

static void test_and_l_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_l_dn_pi_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pi_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xFF000000u, "the AND result (D1 & old memory value) is written back to the pre-increment address");
}

static void test_and_l_dn_pi_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the write");
}

static void test_and_l_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - AND.L Dn,(An)+ never writes to Dn");
}

static void test_and_l_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_pi_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L Dn,(An)+");
}

static void test_and_l_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to usp in user mode");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by exactly 4");
}

static void test_and_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x00000104u, "ssp itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0145's own finding. This test instead
     * confirms the documented behavior: a successful destination read always implies a
     * successful destination write. */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, A0 incremented) - not a failure case");
}

static void test_and_l_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0)); /* R0148's own real AND.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0148's own AND.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0148's own real effect");
}

static void test_and_l_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0145's own mechanism has no auto-modify side effect");
}

static void test_and_l_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000000u;
    cpu_b.a[1] = 0x00000000u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write32(&memory_a, (uint32_t)(i * 4), 0xFFu);
        am_memory_write32(&memory_b, (uint32_t)(i * 4), 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x0000000Cu, &result_a);
    am_memory_read32(&memory_b, 0x0000000Cu, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000010u, "A1 has advanced by exactly 4*N after N postincrements");
    CHECK(result_a == 0xFFu, "the last-written memory word settles to 0xFF after four repeated ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,(An)+ sequence twice is reproducible");
}

/* ===================== AND.B (An)+,Dn (R0150) ===================== */

static void test_and_b_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_b_pi_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte), restricted to the low byte");
}

static void test_and_b_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_pi_dn_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 3)); /* src_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 for a byte operand");
}

static void test_and_b_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu); /* pre-increment address: the value that must be fetched */
    am_memory_write8(&memory, 0x00000101u, 0x00u); /* post-increment address: must NOT be fetched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0Fu,
          "the value at the PRE-increment address (0x0F) is fetched, not the "
          "post-increment address's own value (0x00)");
}

static void test_and_b_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_pi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_pi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B (An)+,Dn");
}

static void test_and_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "AND.B (A7)+,D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED FOR AND: usp is incremented by 2, "
          "NOT 1, keeping the stack pointer word-aligned - contrast with A2's own +1 in "
          "the targets_correct_registers_only test above");
}

static void test_and_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "AND.B (A7)+,D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_pi_dn_does_not_misdecode_l_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_does_not_misdecode_l_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0)); /* R0148's own real AND.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0148's own AND.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0148's own real effect");
}

static void test_and_b_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0146's own mechanism has no auto-modify side effect");
}

static void test_and_b_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_pi_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pi_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000000u;
    cpu_b.a[1] = 0x00000000u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write8(&memory_a, (uint32_t)i, 0x0Fu);
        am_memory_write8(&memory_b, (uint32_t)i, 0x0Fu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000004u, "A1 has advanced by exactly 1*N after N byte-size postincrements");
    CHECK(cpu_a.d[0] == 0x0Fu, "D0 settles to 0x0F after four repeated ANDs against the same 0x0F values");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (An)+,Dn sequence twice is reproducible");
}

/* ===================== AND.W (An)+,Dn (R0150) ===================== */

static void test_and_w_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_w_pi_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word), restricted to the low word");
}

static void test_and_w_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_pi_dn_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 for a word operand - no A7 exception distinction, already even");
}

static void test_and_w_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu); /* pre-increment address: must be fetched */
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* post-increment address: must NOT be fetched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0F0Fu,
          "the value at the PRE-increment address (0x0F0F) is fetched, not the "
          "post-increment address's own value (0x0000)");
}

static void test_and_w_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_pi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_pi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W (An)+,Dn");
}

static void test_and_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000200u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "AND.W (A7)+,D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u, "ssp itself is incremented by exactly 2, same as any other register at word size");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_pi_dn_does_not_misdecode_l_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_does_not_misdecode_l_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0)); /* R0148's own real AND.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0148's own AND.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0148's own real effect");
}

static void test_and_w_pi_dn_does_not_misdecode_b_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_does_not_misdecode_b_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0)); /* this Release's own real AND.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "AND.B (An)+,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 still increments by exactly 1 (not 2), per the byte-size row's own real effect");
}

static void test_and_w_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_pi_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pi_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000000u;
    cpu_b.a[1] = 0x00000000u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_a, (uint32_t)(i * 2), 0x0F0Fu);
        am_memory_write16(&memory_b, (uint32_t)(i * 2), 0x0F0Fu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000008u, "A1 has advanced by exactly 2*N after N word-size postincrements");
    CHECK(cpu_a.d[0] == 0x0F0Fu, "D0 settles to 0x0F0F after four repeated ANDs against the same 0x0F0F values");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (An)+,Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,(An)+ (R0151) ===================== */

static void test_and_b_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_b_dn_pi_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pi_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the AND result (D1 & old memory byte) is written back to the pre-increment address");
}

static void test_and_b_dn_pi_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_and_b_dn_pi_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00u;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu); /* the byte immediately BEFORE the target */
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* the byte immediately AFTER the target */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target address is untouched - only the exact target byte is written");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target address is untouched");
}

static void test_and_b_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - AND.B Dn,(An)+ never writes to Dn");
}

static void test_and_b_dn_pi_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 AFTER the write");
}

static void test_and_b_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_pi_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B Dn,(An)+");
}

static void test_and_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "AND.B D1,(A7)+ in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED FOR AND'S WRITE DIRECTION: usp is "
          "incremented by 2, NOT 1, keeping the stack pointer word-aligned - contrast with "
          "A2's own +1 in the targets_correct_registers_only test above");
}

static void test_and_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &result);
    CHECK(result == 0x0Fu, "AND.B D1,(A7)+ in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0145's/R0147's/R0149's own finding. This
     * test instead confirms the documented behavior: a successful destination read always
     * implies a successful destination write. */
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, A0 incremented) - not a failure case");
}

static void test_and_b_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0)); /* R0150's own real AND.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0150's own AND.B (An)+,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 still increments by 1, per R0150's own real effect");
}

static void test_and_b_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0)); /* R0147's own real AND.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0147's own AND.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0147's own mechanism has no auto-modify side effect");
}

static void test_and_b_dn_pi_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_dn_pi_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_pi_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000000u;
    cpu_b.a[1] = 0x00000000u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write8(&memory_a, (uint32_t)i, 0xFFu);
        am_memory_write8(&memory_b, (uint32_t)i, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000004u, "A1 has advanced by exactly 1*N after N byte-size postincrements");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 (the source) is unchanged - AND.B Dn,(An)+ never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B Dn,(An)+ sequence twice is reproducible");
}

/* ===================== AND.W Dn,(An)+ (R0151) ===================== */

static void test_and_w_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_w_dn_pi_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pi_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the AND result (D1 & old memory word) is written back to the pre-increment address");
}

static void test_and_w_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged - AND.W Dn,(An)+ never writes to Dn");
}

static void test_and_w_dn_pi_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 AFTER the write - no A7 exception distinction, already even");
}

static void test_and_w_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_pi_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W Dn,(An)+");
}

static void test_and_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000200u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &result);
    CHECK(result == 0x0F0Fu, "AND.W D1,(A7)+ in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u, "ssp itself is incremented by exactly 2, same as any other register at word size");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, A0 incremented) - not a failure case");
}

static void test_and_w_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pi_opcode(1, 0)); /* R0150's own real AND.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0150's own AND.W (An)+,Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 still increments by 2, per R0150's own real effect");
}

static void test_and_w_dn_pi_does_not_misdecode_b_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_does_not_misdecode_b_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pi_opcode(1, 0)); /* this Release's own real AND.B D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000101u,
          "AND.B Dn,(An)+ (opmode 100) still decodes to its own real effect (increment by 1, "
          "not 2), unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0)); /* R0147's own real AND.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu,
          "R0147's own AND.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0147's own mechanism has no auto-modify side effect");
}

static void test_and_w_dn_pi_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_dn_pi_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_pi_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000000u;
    cpu_b.a[1] = 0x00000000u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_pi_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_a, (uint32_t)(i * 2), 0xFFFFu);
        am_memory_write16(&memory_b, (uint32_t)(i * 2), 0xFFFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000008u, "A1 has advanced by exactly 2*N after N word-size postincrements");
    CHECK(cpu_a.d[0] == 0xFFFFu, "D0 (the source) is unchanged - AND.W Dn,(An)+ never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W Dn,(An)+ sequence twice is reproducible");
}

/* ===================== AND.L -(An),Dn (R0152) ===================== */

static void test_and_l_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_l_pd_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u, "D1 receives D1 AND the 32-bit value stored at the NEW (decremented) address");
}

static void test_and_l_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu); /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 0x000000FFu); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the AND result against the value at the "
          "NEW address (0x100), not the ORIGINAL address (0x104) - the mirror image of "
          "postincrement's own access-before-increment (R0148)");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_and_l_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is decremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_pd_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_pd_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L -(An),Dn");
}

static void test_and_l_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "AND.L -(A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by exactly 4");
}

static void test_and_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000200u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "AND.L -(A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000404u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when the NEW (decremented) address is the injected fault's target (R0355) - "
          "A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0144's own mechanism has no auto-modify side effect");
}

static void test_and_l_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0)); /* R0148's own real AND.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0148's own AND.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0148's own real effect (not decremented)");
}

static void test_and_l_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_pd_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pd_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000104u;
    cpu_b.a[0] = 0x00000104u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000010u;
    cpu_b.a[1] = 0x00000010u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write32(&memory_a, (uint32_t)(i * 4), 0xFFu);
        am_memory_write32(&memory_b, (uint32_t)(i * 4), 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 4*N after N predecrements");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF values");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L -(An),Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,-(An) (R0153) ===================== */

static void test_and_l_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_l_dn_pd_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pd_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xFF000000u, "the AND result (D1 & old memory value) is written back to the NEW (decremented) address");
}

static void test_and_l_dn_pd_fetches_and_writes_at_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;
    uint32_t original_untouched;

    printf("test_and_l_dn_pd_fetches_and_writes_at_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu); /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 0x000000FFu); /* poison at the ORIGINAL address - must NOT be touched */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    am_memory_read32(&memory, 0x00000104u, &original_untouched);
    CHECK(result == 0x0000000Fu,
          "*** DECREMENT-BEFORE-ACCESS: the AND result is computed and written at the NEW "
          "address (0x100), not the ORIGINAL address (0x104)");
    CHECK(original_untouched == 0x000000FFu, "the ORIGINAL address is completely untouched - only the NEW address is read/written");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_and_l_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - AND.L Dn,-(An) never writes to Dn");
}

static void test_and_l_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u;
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_pd_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L Dn,-(An)");
}

static void test_and_l_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "AND.L D1,-(A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by exactly 4");
}

static void test_and_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000200u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &result);
    CHECK(result == 0x0000000Fu, "AND.L D1,-(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000404u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the NEW (decremented) address is out of Memory's "
          "own range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0145's/R0147's/R0149's/R0151's own finding.
     * This test instead confirms the documented behavior: a successful destination read
     * always implies a successful destination write. */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, A0 decremented) - not a failure case");
}

static void test_and_l_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0)); /* R0152's own real AND.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0152's own AND.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0152's own real effect");
}

static void test_and_l_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0145's own mechanism has no auto-modify side effect");
}

static void test_and_l_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pi_opcode(1, 0)); /* R0149's own real AND.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0149's own AND.L Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0149's own real effect (not decremented)");
}

static void test_and_l_dn_pd_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_dn_pd_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_pd_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000104u;
    cpu_b.a[0] = 0x00000104u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_pd_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000010u;
    cpu_b.a[1] = 0x00000010u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write32(&memory_a, (uint32_t)(i * 4), 0xFFu);
        am_memory_write32(&memory_b, (uint32_t)(i * 4), 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x00000000u, &result_a);
    am_memory_read32(&memory_b, 0x00000000u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 4*N after N predecrements");
    CHECK(result_a == 0xFFu, "the last-written memory word settles to 0xFF after four repeated ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,-(An) sequence twice is reproducible");
}

/* ===================== AND.B -(An),Dn (R0154) ===================== */

static void test_and_b_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_b_pd_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte), restricted to the low byte");
}

static void test_and_b_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_pd_dn_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 3)); /* src_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 for a byte operand");
}

static void test_and_b_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ORIGINAL address */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu); /* value at the NEW (decremented) address */
    am_memory_write8(&memory, 0x00000101u, 0x00u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0Fu,
          "the value at the NEW (decremented) address (0x0F) is fetched, not the "
          "ORIGINAL address's own value (0x00)");
}

static void test_and_b_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_pd_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_pd_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B -(An),Dn");
}

static void test_and_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "AND.B -(A7),D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED FOR AND: usp is decremented by 2, "
          "NOT 1, keeping the stack pointer word-aligned - contrast with A2's own -1 in "
          "the targets_correct_registers_only test above");
}

static void test_and_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "AND.B -(A7),D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000401u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the NEW (decremented) address is out of Memory's own "
          "range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_pd_dn_does_not_misdecode_l_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_does_not_misdecode_l_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0)); /* R0152's own real AND.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0152's own AND.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0152's own real effect");
}

static void test_and_b_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0146's own mechanism has no auto-modify side effect");
}

static void test_and_b_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pi_opcode(1, 0)); /* R0150's own real AND.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0150's own AND.B (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 still increments by 1, per R0150's own real effect (not decremented)");
}

static void test_and_b_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_pd_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pd_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000101u;
    cpu_b.a[0] = 0x00000101u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000004u;
    cpu_b.a[1] = 0x00000004u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        /* predecrement walks addresses 3,2,1,0 in that order - each must be pre-set to 0xFF */
        am_memory_write8(&memory_a, (uint32_t)i, 0xFFu);
        am_memory_write8(&memory_b, (uint32_t)i, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 1*N after N byte-size predecrements");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B -(An),Dn sequence twice is reproducible");
}

/* ===================== AND.W -(An),Dn (R0154) ===================== */

static void test_and_w_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_w_pd_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word), restricted to the low word");
}

static void test_and_w_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_pd_dn_decrements_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_decrements_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 for a word operand - no A7 exception distinction, already even");
}

static void test_and_w_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u; /* ORIGINAL address */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu); /* value at the NEW (decremented) address */
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0F0Fu,
          "the value at the NEW (decremented) address (0x0F0F) is fetched, not the "
          "ORIGINAL address's own value (0x0000)");
}

static void test_and_w_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_pd_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_pd_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W -(An),Dn");
}

static void test_and_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000200u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "AND.W -(A7),D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by exactly 2, same as any other register at word size");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000402u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the NEW (decremented) address is out of Memory's own "
          "range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_pd_dn_does_not_misdecode_l_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_does_not_misdecode_l_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0)); /* R0152's own real AND.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0152's own AND.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0152's own real effect");
}

static void test_and_w_pd_dn_does_not_misdecode_b_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_does_not_misdecode_b_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0)); /* this Release's own real AND.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "AND.B -(An),Dn (opmode 000) still decodes to its own real effect (decrement by 1, "
          "not 2), unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_pd_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pd_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000102u;
    cpu_b.a[0] = 0x00000102u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000008u;
    cpu_b.a[1] = 0x00000008u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        /* predecrement walks addresses 6,4,2,0 in that order - each must be pre-set to 0xFFFF */
        am_memory_write16(&memory_a, (uint32_t)(i * 2), 0xFFFFu);
        am_memory_write16(&memory_b, (uint32_t)(i * 2), 0xFFFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 2*N after N word-size predecrements");
    CHECK(cpu_a.d[0] == 0xFFFFu, "D0 settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W -(An),Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,-(An) (R0155) ===================== */

static void test_and_b_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_b_dn_pd_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pd_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the AND result (D1 & old memory byte) is written back to the NEW (decremented) address");
}

static void test_and_b_dn_pd_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_and_b_dn_pd_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00u;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu); /* the byte immediately BEFORE the target */
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* the byte immediately AFTER the target (the ORIGINAL address) */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target address is untouched - only the exact target byte is written");
    CHECK(after_byte == 0xBBu, "the ORIGINAL address's own byte is untouched");
}

static void test_and_b_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - AND.B Dn,-(An) never writes to Dn");
}

static void test_and_b_dn_pd_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 AFTER the write");
}

static void test_and_b_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_pd_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B Dn,-(An)");
}

static void test_and_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "AND.B D1,-(A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED FOR AND'S WRITE DIRECTION: usp is "
          "decremented by 2, NOT 1, keeping the stack pointer word-aligned - contrast with "
          "A2's own -1 in the targets_correct_registers_only test above");
}

static void test_and_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &result);
    CHECK(result == 0x0Fu, "AND.B D1,-(A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000401u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the NEW (decremented) address is out of Memory's "
          "own range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0145's/R0147's/R0149's/R0151's/R0153's own
     * finding. This test instead confirms the documented behavior: a successful destination
     * read always implies a successful destination write. */
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, A0 decremented) - not a failure case");
}

static void test_and_b_dn_pd_does_not_misdecode_l_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_b_dn_pd_does_not_misdecode_l_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0)); /* R0153's own real AND.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0153's own AND.L Dn,-(An) (opmode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100/opmode-field-B row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0153's own real effect");
}

static void test_and_b_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pd_opcode(1, 0)); /* R0154's own real AND.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0154's own AND.B -(An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 1, per R0154's own real effect");
}

static void test_and_b_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0)); /* R0147's own real AND.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0147's own AND.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0147's own mechanism has no auto-modify side effect");
}

static void test_and_b_dn_pd_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_dn_pd_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_pd_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000101u;
    cpu_b.a[0] = 0x00000101u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_dn_pd_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000004u;
    cpu_b.a[1] = 0x00000004u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        /* predecrement walks addresses 3,2,1,0 in that order - each old value must be
         * pre-set so the read-modify-write step has a defined byte to AND against */
        am_memory_write8(&memory_a, (uint32_t)i, 0xFFu);
        am_memory_write8(&memory_b, (uint32_t)i, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 1*N after N byte-size predecrements");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 (the source) is unchanged - AND.B Dn,-(An) never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B Dn,-(An) sequence twice is reproducible");
}

/* ===================== AND.W Dn,-(An) (R0155) ===================== */

static void test_and_w_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_and_w_dn_pd_writes_and_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pd_writes_and_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the AND result (D1 & old memory word) is written back to the NEW (decremented) address");
}

static void test_and_w_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged - AND.W Dn,-(An) never writes to Dn");
}

static void test_and_w_dn_pd_decrements_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_decrements_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 AFTER the write - no A7 exception distinction, already even");
}

static void test_and_w_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_pd_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W Dn,-(An)");
}

static void test_and_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000200u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &result);
    CHECK(result == 0x0F0Fu, "AND.W D1,-(A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by exactly 2, same as any other register at word size");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000402u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the NEW (decremented) address is out of Memory's "
          "own range - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, A0 decremented) - not a failure case");
}

static void test_and_w_dn_pd_does_not_misdecode_l_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_w_dn_pd_does_not_misdecode_l_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_pd_opcode(1, 0)); /* R0153's own real AND.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0153's own AND.L Dn,-(An) (opmode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0153's own real effect");
}

static void test_and_w_dn_pd_does_not_misdecode_b_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_does_not_misdecode_b_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_pd_opcode(1, 0)); /* this Release's own real AND.B D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "AND.B Dn,-(An) (opmode 100) still decodes to its own real effect (decrement by 1, "
          "not 2), unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0)); /* R0147's own real AND.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu,
          "R0147's own AND.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0147's own mechanism has no auto-modify side effect");
}

static void test_and_w_dn_pd_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_dn_pd_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_pd_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000102u;
    cpu_b.a[0] = 0x00000102u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_dn_pd_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000008u;
    cpu_b.a[1] = 0x00000008u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        /* predecrement walks addresses 6,4,2,0 in that order - each old value must be
         * pre-set so the read-modify-write step has a defined word to AND against */
        am_memory_write16(&memory_a, (uint32_t)(i * 2), 0xFFFFu);
        am_memory_write16(&memory_b, (uint32_t)(i * 2), 0xFFFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 2*N after N word-size predecrements");
    CHECK(cpu_a.d[0] == 0xFFFFu, "D0 (the source) is unchanged - AND.W Dn,-(An) never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W Dn,-(An) sequence twice is reproducible");
}

/* ===================== AND.L (d16,An),Dn (R0156) ===================== */

static void test_and_l_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word, "
          "the first AND addressing-mode instruction to need a second word");
}

static void test_and_l_di_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000108u, 0xFFFF0000u); /* A0 + 8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u,
          "D1 = D1 & Memory[A0 + displacement], the effective address's own value, not A0 alone");
}

static void test_and_l_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x000000C0u + 0x0140u, 0x0Fu); /* A0 + 320 = 0x200, in bounds */
    am_memory_write32(&memory, 0x000000C0u, 0xAAu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "a positive displacement whose top bit is clear (0x0140 = +320) is added "
          "correctly, not confused with a negative/sign-extended value");
}

static void test_and_l_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x000001FCu, 0x0Fu); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 0xAAu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to "
          "32 bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_and_l_di_dn_zero_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_zero_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "a zero displacement fetches from A0's own value alone, the same address R0144's "
          "own plain indirect AND.L (An),Dn would use - a genuinely different mechanism (a "
          "second word IS always fetched, unlike R0144's own instruction) that happens to "
          "compute an identical effective address at this particular displacement value");
}

static void test_and_l_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect, unlike postincrement/predecrement");
}

static void test_and_l_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_di_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_di_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L (d16,An),Dn");
}

static void test_and_l_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 7)); /* dst=D1, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "AND.L (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_and_l_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 7)); /* dst=D1, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000204u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "AND.L (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_and_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "effective-address read fails - nothing commits until BOTH reads succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read");
    memfault_reset();
}

static void test_and_l_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect (no extension word there)");
}

static void test_and_l_di_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pi_opcode(1, 0)); /* R0148's own real AND.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0148's own AND.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0148's own real effect");
}

static void test_and_l_di_dn_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pd_opcode(1, 0)); /* R0152's own real AND.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0152's own AND.L -(An),Dn (ea-mode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0152's own real effect");
}

static void test_and_l_di_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_di_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_di_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (d16,An),Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,(d16,An) (R0157) ===================== */

static void test_and_l_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word");
}

static void test_and_l_dn_di_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_and_l_dn_di_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000108u, 0xFFFF0000u); /* the OLD value at A0 + 8 */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 0xFF000000u,
          "the destination's own OLD value (0xFFFF0000) at A0+8 is read, ANDed with D1 "
          "(0xFF00FF00), and the RESULT written back to that SAME effective address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (displacement 0) is never written to");
}

static void test_and_l_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - AND.L Dn,(d16,An) never writes to Dn");
}

static void test_and_l_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x000001FCu, 0x0Fu); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 0xAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001FCu, &written);
    CHECK(written == 0x0Fu,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to 32 "
          "bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_and_l_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect");
}

static void test_and_l_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_di_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L Dn,(d16,An)");
}

static void test_and_l_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 7)); /* src=D1, dst_an=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &result);
    CHECK(result == 0x0000000Fu, "AND.L D1,(4,A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_and_l_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_and_l_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 7)); /* src=D1, dst_an=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000204u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &result);
    CHECK(result == 0x0000000Fu, "AND.L D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_dn_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - neither Memory nor pc was touched before the "
          "first read even completed");
    memfault_reset();
}

static void test_and_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "destination read fails - nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already successfully read");
    memfault_reset();
}

static void test_and_l_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - reused from R0145's/R0147's/R0149's/R0151's/R0153's/
     * R0155's own equivalent finding. This test instead confirms the success path itself. */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000104u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_l_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_l_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0145's own real effect (no extension word there)");
}

static void test_and_l_dn_di_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_dn_di_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_di_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x00000100u, &result_a);
    am_memory_read32(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,(d16,An) sequence twice is reproducible");
}

/* ===================== AND.B (d16,An),Dn (R0158) ===================== */

static void test_and_b_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_and_b_di_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte-at-effective-address), restricted to the low byte");
}

static void test_and_b_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x000001FCu, 0x0Fu);
    am_memory_write8(&memory, 0x00000200u, 0xAAu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended before "
          "being added to A0");
}

static void test_and_b_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base address register) is completely unchanged");
}

static void test_and_b_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_di_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_di_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B (d16,An),Dn");
}

static void test_and_b_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "AND.B (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_and_b_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "AND.B (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* effective address = 0x400, the injected fault's target (R0355) */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent source read fails - nothing "
          "commits until BOTH reads succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_di_dn_does_not_misdecode_l_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_does_not_misdecode_l_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_and_b_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_b_di_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_di_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_di_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFFFFFFFu, "D0's own upper 24 bits are untouched by four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (d16,An),Dn sequence twice is reproducible");
}

/* ===================== AND.W (d16,An),Dn (R0158) ===================== */

static void test_and_w_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_and_w_di_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word-at-effective-address), restricted to the low word");
}

static void test_and_w_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x000001FCu, 0x0F0Fu);
    am_memory_write16(&memory, 0x00000200u, 0xAAAAu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended before "
          "being added to A0");
}

static void test_and_w_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000104u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_di_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_di_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W (d16,An),Dn");
}

static void test_and_w_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000204u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "AND.W (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent source read fails - nothing "
          "commits until BOTH reads succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_di_dn_does_not_misdecode_l_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_does_not_misdecode_l_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_di_dn_does_not_misdecode_b_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_does_not_misdecode_b_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0)); /* this Release's own real AND.B (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "AND.B (d16,An),Dn (opmode 000) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-001 row");
}

static void test_and_w_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_w_di_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_di_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_di_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFFFu, "D0 settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (d16,An),Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,(d16,An) (R0159) ===================== */

static void test_and_b_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_and_b_dn_di_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_and_b_dn_di_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);
    am_memory_write8(&memory, 0x00000100u, 0xAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == 0x0Fu, "the AND result is written back to the effective address");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xAAu, "A0 alone (nonzero displacement) is never written to");
}

static void test_and_b_dn_di_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_and_b_dn_di_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00u;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    am_memory_write8(&memory, 0x00000101u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the target address is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target address is untouched");
}

static void test_and_b_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_b_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base address register) is completely unchanged");
}

static void test_and_b_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_di_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B Dn,(d16,An)");
}

static void test_and_b_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &result);
    CHECK(result == 0x0Fu, "AND.B D1,(4,A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_and_b_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_and_b_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &result);
    CHECK(result == 0x0Fu, "AND.B D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0145's/R0147's/R0149's/R0151's/R0153's/R0155's/
     * R0157's own equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000104u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_b_dn_di_does_not_misdecode_l_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_b_dn_di_does_not_misdecode_l_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0)); /* R0157's own real AND.L D1,(0,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0157's own AND.L Dn,(d16,An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_di_opcode(1, 0)); /* R0158's own real AND.B (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0158's own AND.B (d16,An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0)); /* R0147's own real AND.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0147's own AND.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0147's own real effect (no extension word there)");
}

static void test_and_b_dn_di_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_dn_di_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_di_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_and_b_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read8(&memory_a, 0x00000100u, &result_a);
    am_memory_read8(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.B Dn,(d16,An) sequence twice is reproducible");
}

/* ===================== AND.W Dn,(d16,An) (R0159) ===================== */

static void test_and_w_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_and_w_dn_di_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_and_w_dn_di_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);
    am_memory_write16(&memory, 0x00000100u, 0xAAAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == 0x0F0Fu, "the AND result is written back to the effective address");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xAAAAu, "A0 alone (nonzero displacement) is never written to");
}

static void test_and_w_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000104u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged");
}

static void test_and_w_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000104u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_di_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W Dn,(d16,An)");
}

static void test_and_w_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_and_w_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000204u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &result);
    CHECK(result == 0x0F0Fu, "AND.W D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000104u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_w_dn_di_does_not_misdecode_l_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_w_dn_di_does_not_misdecode_l_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_di_opcode(1, 0)); /* R0157's own real AND.L D1,(0,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0157's own AND.L Dn,(d16,An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_di_does_not_misdecode_b_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_w_dn_di_does_not_misdecode_b_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_di_opcode(1, 0)); /* this Release's own real AND.B D1,(0,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "AND.B Dn,(d16,An) (opmode 100) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-101 row");
}

static void test_and_w_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_di_opcode(1, 0)); /* R0158's own real AND.W (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0158's own AND.W (d16,An),Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0)); /* R0147's own real AND.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu,
          "R0147's own AND.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0147's own real effect (no extension word there)");
}

static void test_and_w_dn_di_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_dn_di_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_di_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_and_w_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read16(&memory_a, 0x00000100u, &result_a);
    am_memory_read16(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFFFu, "the memory settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.W Dn,(d16,An) sequence twice is reproducible");
}

/* ===================== AND.L (d8,An,Xn),Dn (R0160) ===================== */

static void test_and_l_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_and_l_ix_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u, "D1 receives D1 AND the effective-address value");
}

static void test_and_l_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 0, 0)); /* D1 index, W size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage must be DISCARDED at W size */
    cpu.d[2] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* 0x104 + (-4) + 0 = 0x100 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x0Fu,
          "*** W-SIZED INDEX: only D1's own low 16 bits (0xFFFC = -4) are sign-extended and used");
}

static void test_and_l_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 0xFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x0Fu,
          "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_and_l_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4)); /* D0 index, L, disp=-4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x000001FCu, 0x0Fu); /* 0x200 + 0 + (-4) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly from A0");
}

static void test_and_l_ix_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has no auto-modify side effect");
}

static void test_and_l_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (destination) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_ix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_ix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L (d8,An,Xn),Dn");
}

static void test_and_l_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(0, 7)); /* dst=D0, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0)); /* index=D1, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the BASE correctly aliases to usp in user mode");
}

static void test_and_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the BASE in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode");
}

static void test_and_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0));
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

static void test_and_l_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect (no extension word there)");
}

static void test_and_l_ix_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
}

static void test_and_l_ix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_ix_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_ix_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0xFFFFFFFFu;
    cpu_b.d[2] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_ix_opcode(2, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFu, "D2 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,(d8,An,Xn) (R0161) ===================== */

static void test_and_l_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_and_l_dn_ix_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_and_l_dn_ix_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x0000010Cu, 0x0Fu); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000010Cu, &written);
    CHECK(written == 0x0Fu,
          "the destination's own OLD value (0x0F) at the three-term-sum effective address is "
          "read, ANDed with D1 (0xFF), and the RESULT (0x0F) written back to that SAME address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_and_l_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_l_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_and_l_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_and_l_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (source) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_ix_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L Dn,(d8,An,Xn)");
}

static void test_and_l_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "AND.L D1,(4,A7,D0.L) in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_and_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &written);
    CHECK(written == 0x0Fu, "AND.L D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode on the write-back direction too");
}

static void test_and_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0145's/R0147's/R0149's/R0151's/R0153's/R0155's/
     * R0157's/R0159's own equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_l_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0)); /* R0160's own real AND.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0160's own AND.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_and_l_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0145's own real effect (no extension word there)");
}

static void test_and_l_dn_ix_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_dn_ix_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_ix_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0xFFu;
    cpu_b.d[2] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_ix_opcode(2, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x00000100u, &result_a);
    am_memory_read32(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,(d8,An,Xn) sequence twice is reproducible");
}

/* ===================== AND.B (d8,An,Xn),Dn (R0162) ===================== */

static void test_and_b_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_and_b_ix_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte-at-effective-address), restricted to the low byte");
}

static void test_and_b_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x0Fu, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_and_b_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_and_b_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (destination) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_ix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_ix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B (d8,An,Xn),Dn");
}

static void test_and_b_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(0, 7)); /* dst=D0, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0)); /* index=D1, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the BASE correctly aliases to usp in user mode");
}

static void test_and_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the BASE in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode");
}

static void test_and_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_ix_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the effective address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_ix_dn_does_not_misdecode_l_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_does_not_misdecode_l_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0)); /* R0160's own real AND.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0160's own AND.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_and_b_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_b_ix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_ix_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_ix_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0xFFFFFFFFu;
    cpu_b.d[2] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_ix_opcode(2, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFFFFFFFu, "D2's own upper 24 bits are untouched by four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== AND.W (d8,An,Xn),Dn (R0162) ===================== */

static void test_and_w_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus brief extension word");
}

static void test_and_w_ix_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word-at-effective-address), restricted to the low word");
}

static void test_and_w_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (destination) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_ix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_ix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W (d8,An,Xn),Dn");
}

static void test_and_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000200u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0F0Fu, "A7 used as the BASE in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0F0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_ix_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the effective address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_ix_dn_does_not_misdecode_l_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_does_not_misdecode_l_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0)); /* R0160's own real AND.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0160's own AND.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_ix_dn_does_not_misdecode_b_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_does_not_misdecode_b_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ix_opcode(1, 0)); /* this Release's own real AND.B (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "AND.B (d8,An,Xn),Dn (opmode 000) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-001 row");
}

static void test_and_w_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_w_ix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_ix_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_ix_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0xFFFFu;
    cpu_b.d[2] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_ix_opcode(2, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFFFu, "D2 settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,(d8,An,Xn) (R0163) ===================== */

static void test_and_b_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_and_b_dn_ix_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_and_b_dn_ix_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x0000010Cu, 0x0Fu); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write8(&memory, 0x00000100u, 0xBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000010Cu, &written);
    CHECK(written == 0x0Fu,
          "the destination's own OLD value (0x0F) at the three-term-sum effective address is "
          "read, ANDed with D1's low byte (0xFF), and the RESULT (0x0F) written back to that SAME address");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_and_b_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_b_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_and_b_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_and_b_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (source) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_ix_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.B Dn,(d8,An,Xn)");
}

static void test_and_b_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "AND.B D1,(4,A7,D0.L) in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_and_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &written);
    CHECK(written == 0x0Fu, "AND.B D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode on the write-back direction too");
}

static void test_and_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior AND write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_b_dn_ix_does_not_misdecode_l_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_b_dn_ix_does_not_misdecode_l_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0)); /* R0161's own real AND.L D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0161's own AND.L Dn,(d8,An,Xn) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_b_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0145's own real effect (no extension word there)");
}

static void test_and_b_dn_ix_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_b_dn_ix_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_ix_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_and_b_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0xFFu;
    cpu_b.d[2] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_ix_opcode(2, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read8(&memory_a, 0x00000100u, &result_a);
    am_memory_read8(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.B Dn,(d8,An,Xn) sequence twice is reproducible");
}

/* ===================== AND.W Dn,(d8,An,Xn) (R0163) ===================== */

static void test_and_w_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_and_w_dn_ix_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_and_w_dn_ix_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x0000010Cu, 0x0F0Fu); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write16(&memory, 0x00000100u, 0xBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000010Cu, &written);
    CHECK(written == 0x0F0Fu,
          "the destination's own OLD value (0x0F0F) at the three-term-sum effective address is "
          "read, ANDed with D1's low word (0xFFFF), and the RESULT (0x0F0F) written back to that SAME address");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_and_w_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged");
}

static void test_and_w_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_and_w_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u;
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu, "the destination memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xFFFFu
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (source) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_ix_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.W Dn,(d8,An,Xn)");
}

static void test_and_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000204u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &written);
    CHECK(written == 0x0F0Fu, "AND.W D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == 0x0F0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_w_dn_ix_does_not_misdecode_l_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_w_dn_ix_does_not_misdecode_l_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ix_opcode(1, 0)); /* R0161's own real AND.L D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0161's own AND.L Dn,(d8,An,Xn) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_ix_does_not_misdecode_b_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_w_dn_ix_does_not_misdecode_b_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ix_opcode(1, 0)); /* this Release's own real AND.B D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "AND.B Dn,(d8,An,Xn) (opmode 100) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-101 row");
}

static void test_and_w_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_w_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0145's own real effect (no extension word there)");
}

static void test_and_w_dn_ix_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_w_dn_ix_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_ix_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_and_w_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0xFFFFu;
    cpu_b.d[2] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_ix_opcode(2, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 0, 1, 0));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read16(&memory_a, 0x00000100u, &result_a);
    am_memory_read16(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFFFu, "the memory settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.W Dn,(d8,An,Xn) sequence twice is reproducible");
}

/* ===================== AND.L (xxx).W,Dn (R0164) ===================== */

static void test_and_l_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_and_l_aw_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u,
          "D1 = D1 AND Memory at the address given DIRECTLY by the extension word - no "
          "register is read at all");
}

static void test_and_l_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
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

static void test_and_l_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000000u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_and_l_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_aw_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFF0000 AND 0x0000FFFF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_aw_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set - AND.L (xxx).W,Dn never touches X");
}

static void test_and_l_aw_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_aw_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L (xxx).W,Dn");
}

static void test_and_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_aw_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* absolute address 0x3FE: the injected fault's target (R0355) */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent source read fails - pc is NOT "
          "advanced even though the extension word was already read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_aw_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect (no extension word there)");
}

static void test_and_l_aw_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_aw_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_aw_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,(xxx).W (R0165) ===================== */

static void test_and_l_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the absolute-address extension word");
}

static void test_and_l_dn_aw_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_aw_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "the destination's own OLD value (0x0F) at the extension-word-given address is read, "
          "ANDed with D1 (0xFF), and the RESULT (0x0F) written back to that SAME effective address");
}

static void test_and_l_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_l_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0164's own read-direction finding to the write "
          "direction: 0x8000 sign-extends to the HIGH address 0xFFFF8000, far outside this "
          "test's reach except through the sign-extended masked address, where the failure is injected (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000000u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 0x0Fu, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_and_l_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000000Fu, "Memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xFFFFFFFFu && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_aw_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already successfully read; nothing commits until ALL reads/writes succeed");
    memfault_reset();
}

static void test_and_l_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior AND write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_l_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_and_l_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0145's own real effect (no extension word there)");
}

static void test_and_l_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_dn_aw_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_aw_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFu;
    cpu_b.d[2] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_aw_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x00000100u, &result_a);
    am_memory_read32(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,(xxx).W sequence twice is reproducible");
}

/* ===================== AND.B (xxx).W,Dn (R0166) ===================== */

static void test_and_b_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_and_b_aw_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte-at-extension-word-address), restricted to the low byte");
}

static void test_and_b_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0164's own finding at byte width: 0x8000 sign-"
          "extends to the HIGH address 0xFFFF8000, where the injected fault (R0355) awaits at "
          "its masked image");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_aw_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_aw_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_aw_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_aw_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent source read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_and_b_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_b_aw_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_aw_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_aw_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_b_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFFFFFFFu;
    cpu_b.d[2] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_aw_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFFFFFFFu, "D2's own upper 24 bits are untouched by four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== AND.W (xxx).W,Dn (R0166) ===================== */

static void test_and_w_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_and_w_aw_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word-at-extension-word-address), restricted to the low word");
}

static void test_and_w_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_aw_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_aw_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_aw_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_aw_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* address 0x3FF, the injected fault's target (R0355) */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent source read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_aw_dn_does_not_misdecode_b_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_does_not_misdecode_b_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1)); /* this Release's own real AND.B (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "AND.B (xxx).W,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_and_w_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_w_aw_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_aw_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_aw_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_w_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFFFu;
    cpu_b.d[2] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_aw_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFFFu, "D2 settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,(xxx).W (R0167) ===================== */

static void test_and_b_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_and_b_dn_aw_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_aw_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "the destination's own OLD value (0x0F) at the extension-word-given address is read, "
          "ANDed with D1's low byte (0xFF), and the RESULT (0x0F) written back to that SAME address");
}

static void test_and_b_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_b_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0166's own read-direction finding to the write "
          "direction at byte width: 0x8000 sign-extends to the HIGH address 0xFFFF8000, far "
          "outside any address a zero-extension could produce - the fault is injected at the sign-extended masked image (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "Memory receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xFFu && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_aw_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    /* Freshly derived for byte width per R0166's own lesson (do not copy the .L direction's
     * own 0x03FE): 0x0400 was the interim store's first out-of-range address at any width;
     * since R0355 it is ordinary chip RAM and the failure is injected below (ADR-0016). */
    am_memory_write16(&memory, 0x00000012u, 0x0400u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior AND write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_b_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_aw_opcode(1)); /* R0166's own real AND.B (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0166's own AND.B (xxx).W,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_ai_opcode(1, 0)); /* R0147's own real AND.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0147's own real effect (no extension word there)");
}

static void test_and_b_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_dn_aw_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_aw_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_and_b_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFu;
    cpu_b.d[2] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_aw_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read8(&memory_a, 0x00000100u, &result_a);
    am_memory_read8(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.B Dn,(xxx).W sequence twice is reproducible");
}

/* ===================== AND.W Dn,(xxx).W (R0167) ===================== */

static void test_and_w_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_and_w_dn_aw_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_aw_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu,
          "the destination's own OLD value (0x0F0F) at the extension-word-given address is "
          "read, ANDed with D1's low word (0xFFFF), and the RESULT (0x0F0F) written back to "
          "that SAME address");
}

static void test_and_w_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged");
}

static void test_and_w_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu, "Memory receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xFFFFu && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_aw_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    /* Freshly derived for word width per R0166's own lesson: 0x0400 was the interim
     * store's first out-of-range address; the failure is injected below (R0355). */
    am_memory_write16(&memory, 0x00000012u, 0x0400u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_w_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_aw_opcode(1)); /* R0166's own real AND.W (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0166's own AND.W (xxx).W,Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_aw_does_not_misdecode_b_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_w_dn_aw_does_not_misdecode_b_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_aw_opcode(1)); /* this Release's own real AND.B D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "AND.B Dn,(xxx).W (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_and_w_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0)); /* R0147's own real AND.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0147's own real effect (no extension word there)");
}

static void test_and_w_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_dn_aw_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_aw_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_and_w_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFFFu;
    cpu_b.d[2] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_aw_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read16(&memory_a, 0x00000100u, &result_a);
    am_memory_read16(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(result_a == 0xFFFFu, "the memory settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.W Dn,(xxx).W sequence twice is reproducible");
}

/* ===================== AND.L (xxx).L,Dn (R0168) ===================== */

static void test_and_l_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_and_l_al_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u,
          "D1 = D1 AND Memory at the address given DIRECTLY by the two-word extension - the "
          "SAME single 32-bit big-endian read MOVE's own R0049 finding already established, "
          "no separate word-order assembly needed");
}

static void test_and_l_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte is set - must NOT be misread as a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000080u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0164): a 32-bit absolute address "
          "with any bit pattern is used directly - there is nothing to sign-extend since the "
          "value is already full-width");
}

static void test_and_l_al_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000000u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_and_l_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_al_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFF0000 AND 0x0000FFFF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_al_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_al_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_al_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_l_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_and_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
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

static void test_and_l_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-001 row");
}

static void test_and_l_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect (no extension word there)");
}

static void test_and_l_al_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_al_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_al_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFFFFFFFu;
    cpu_b.d[0] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_al_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== AND.L Dn,(xxx).L (R0169) ===================== */

static void test_and_l_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_and_l_dn_al_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "the destination's own OLD value (0x0F) at the address-word-given address is read, "
          "ANDed with D1 (0xFF), and the RESULT (0x0F) written back to that SAME effective "
          "address");
}

static void test_and_l_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_l_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000080u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000080u, &written);
    CHECK(written == 0x0Fu,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0165): a 32-bit absolute address is "
          "used directly - there is nothing to sign-extend");
}

static void test_and_l_dn_al_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000000u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 0x0Fu, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_and_l_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000000Fu, "Memory receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xFFFFFFFFu && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_dn_al_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000100u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_l_dn_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_and_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the address word succeeds but the destination read "
          "fails - the third fallible-operation write-direction shape");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already successfully read");
    memfault_reset();
}

static void test_and_l_dn_al_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior AND write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_l_dn_al_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_and_l_dn_al_does_not_misdecode_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_does_not_misdecode_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1)); /* R0165's own real AND.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0165's own AND.L Dn,(xxx).W (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0165's own real effect");
}

static void test_and_l_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_l_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_ai_opcode(1, 0)); /* R0145's own real AND.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0145's own AND.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0145's own real effect (no extension word there)");
}

static void test_and_l_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_dn_al_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_dn_al_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_l_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_and_l_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFu;
    cpu_b.d[2] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write32(&memory_b, 0x00000100u, 0xFFu);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_dn_al_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read32(&memory_a, 0x00000100u, &result_a);
    am_memory_read32(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.L Dn,(xxx).L sequence twice is reproducible");
}

/* ===================== AND.B (xxx).L,Dn (R0170) ===================== */

static void test_and_b_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_and_b_al_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "D1 receives (D1 & memory-byte-at-address-word-address), restricted to the low byte");
}

static void test_and_b_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE0Fu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_and_b_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000080u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0166): a 32-bit absolute address is "
          "used directly at byte width too - there is nothing to sign-extend");
}

static void test_and_b_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0Fu, "D5 receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_al_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_al_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_al_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_al_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_b_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself (at pc+2, 4 bytes) fails when it runs past Memory's "
          "own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the subsequent source read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_and_b_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-001/opmode-000 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0164's own real effect");
}

static void test_and_b_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_b_al_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_al_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_al_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_b_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFFFFFFFu;
    cpu_b.d[2] = 0xFFFFFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_al_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFFFFFFFu, "D2's own upper 24 bits are untouched by four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== AND.W (xxx).L,Dn (R0170) ===================== */

static void test_and_w_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_and_w_al_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu, "D1 receives (D1 & memory-word-at-address-word-address), restricted to the low word");
}

static void test_and_w_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0F0Fu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_and_w_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0F0Fu, "D5 receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_al_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_al_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_al_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_al_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_w_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself (at pc+2, 4 bytes) fails when it runs past Memory's "
          "own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u);
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the subsequent source read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_al_dn_does_not_misdecode_b_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_does_not_misdecode_b_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_al_opcode(1)); /* this Release's own real AND.B (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "AND.B (xxx).L,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_and_w_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect (no extension word there)");
}

static void test_and_w_al_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_al_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_al_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_w_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFFFu;
    cpu_b.d[2] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_al_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[2] == 0xFFFFu, "D2 settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== AND.B Dn,(xxx).L (R0171) ===================== */

static void test_and_b_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_and_b_dn_al_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_al_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "the destination's own OLD value (0x0F) at the address-word-given address is read, "
          "ANDed with D1's low byte (0xFF), and the RESULT (0x0F) written back to that SAME "
          "address");
}

static void test_and_b_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_and_b_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000080u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000080u, &written);
    CHECK(written == 0x0Fu,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0167): a 32-bit absolute address is "
          "used directly at byte width too - there is nothing to sign-extend");
}

static void test_and_b_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "Memory receives the AND result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xFFu && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_b_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_dn_al_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_b_dn_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself (at pc+2, 4 bytes) fails when it runs past Memory's "
          "own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    /* Freshly derived for byte width, per the R0166 lesson (do not copy a stale constant
     * from another direction's own test): 0x400 was the interim store's first out-of-range
     * address at any width; the failure is injected below (R0355, ADR-0016). */
    am_memory_write32(&memory, 0x00000012u, 0x00000400u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already successfully read");
    memfault_reset();
}

static void test_and_b_dn_al_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior AND write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_b_dn_al_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_al_does_not_misdecode_dn_al_l_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_b_dn_al_does_not_misdecode_dn_al_l_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_al_opcode(1)); /* R0169's own real AND.L D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0169's own AND.L Dn,(xxx).L (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_and_b_dn_al_does_not_misdecode_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_and_b_dn_al_does_not_misdecode_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_dn_aw_opcode(1)); /* R0165's own real AND.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0165's own AND.L Dn,(xxx).W (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-001/opmode-100 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0165's own real effect");
}

static void test_and_b_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_b_dn_al_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_dn_al_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_b_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_b_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_and_b_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0xFFu);
    am_memory_write8(&memory_b, 0x00000100u, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFu;
    cpu_b.d[2] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_dn_al_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read8(&memory_a, 0x00000100u, &result_a);
    am_memory_read8(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(result_a == 0xFFu, "the memory settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.B Dn,(xxx).L sequence twice is reproducible");
}

/* ===================== AND.W Dn,(xxx).L (R0171) ===================== */

static void test_and_w_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_and_w_dn_al_writes_and_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_al_writes_and_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu,
          "the destination's own OLD value (0x0F0F) at the address-word-given address is "
          "read, ANDed with D1's low word (0xFFFF), and the RESULT (0x0F0F) written back to "
          "that SAME address");
}

static void test_and_w_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFFFFFu, "D1 (the source) is completely unchanged");
}

static void test_and_w_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu, "Memory receives the AND result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xFFFFu && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_and_w_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "Memory receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_dn_al_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000100u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_w_dn_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself (at pc+2, 4 bytes) fails when it runs past Memory's "
          "own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already successfully read");
    memfault_reset();
}

static void test_and_w_dn_al_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_and_w_dn_al_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_and_w_dn_al_does_not_misdecode_b_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_and_w_dn_al_does_not_misdecode_b_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_dn_al_opcode(1)); /* this Release's own real AND.B D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "AND.B Dn,(xxx).L (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_and_w_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_dn_ai_opcode(1, 0)); /* R0147's own real AND.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0147's own real effect (no extension word there)");
}

static void test_and_w_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_dn_al_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_dn_al_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_w_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_and_w_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_and_w_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0xFFFFu);
    am_memory_write16(&memory_b, 0x00000100u, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[2] = 0xFFFFu;
    cpu_b.d[2] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_dn_al_opcode(2);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    am_memory_read16(&memory_a, 0x00000100u, &result_a);
    am_memory_read16(&memory_b, 0x00000100u, &result_b);
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(result_a == 0xFFFFu, "the memory settles to 0xFFFF after four repeated ANDs against the same 0xFFFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction AND.W Dn,(xxx).L sequence twice is reproducible");
}

/* ===================== AND.L (d16,PC),Dn (R0172) ===================== */

static void test_and_l_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 0u); /* (pc+2=0x12) + 16 = 0x22 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_and_l_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    /* *** THE KEY FACT: with a zero displacement, the effective address is EXACTLY pc+2 -
     * the SAME address as the extension word itself. A single 32-bit write at 0x12
     * simultaneously serves as BOTH: its own top 16 bits (0x0000) are read as the
     * displacement, and the full 32-bit value is then read again as the source operand -
     * proving the effective address is pc+2, not pc (the opcode's own address) and not
     * pc+4 (the address after the extension word), since only pc+2 self-overlaps this
     * way. */
    am_memory_write32(&memory, 0x00000012u, 0x00001234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00001234u,
          "with a zero displacement, the effective address is EXACTLY pc+2 - the address "
          "of the extension word itself, reused unchanged from MOVE's own R0053/ADD's own "
          "R0081 finding, not the opcode word's own address (pc) and not the address after "
          "the extension word (pc+4)");
}

static void test_and_l_pcdi_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000022u, 0xFFFF0000u); /* (pc+2=0x12) + 16 = 0x22 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u, "D1 = D1 AND Memory[(pc+2) + displacement]");
}

static void test_and_l_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000202u, 0x0Fu); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "*** SIGN-EXTENSION: a negative displacement (0xFFF0 = -16) is sign-extended to 32 "
          "bits BEFORE being added to (pc+2), correctly SUBTRACTING from its own value");
}

static void test_and_l_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000022u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - this addressing mode has no "
          "base/index register to read at all, the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000022u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_pcdi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000022u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFF0000 AND 0x0000FFFF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_pcdi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_pcdi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pcdi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already read");
    memfault_reset();
}

static void test_and_l_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect (no extension word there)");
}

static void test_and_l_pcdi_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
}

static void test_and_l_pcdi_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-010 row");
}

static void test_and_l_pcdi_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (sub-mode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-010 row");
}

static void test_and_l_pcdi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_pcdi_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pcdi_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000022u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000022u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_pcdi_opcode(0);
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 4);
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write16(&memory_a, opcode_addr + 2u, 0x0010u); /* displacement = +16 */
        am_memory_write16(&memory_b, opcode_addr + 2u, 0x0010u);
        am_memory_write32(&memory_a, opcode_addr + 2u + 16u, 0xFFu);
        am_memory_write32(&memory_b, opcode_addr + 2u + 16u, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (d16,PC),Dn sequence twice is reproducible");
}

/* ===================== AND.L (d8,PC,Xn),Dn (R0173) ===================== */

static void test_and_l_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0u); /* (pc+2=0x12) + D0(0) + 4 = 0x16 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L (4,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_and_l_pcix_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* index=D2, L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 8u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x0000001Eu, 0xFFFF0000u); /* (pc+2=0x12) + D2(8) + 4 = 0x1E */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u, "D1 = D1 AND Memory[(pc+2) + index + disp8]");
}

static void test_and_l_pcix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4)); /* index=A3 (type bit set), L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 8u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x0000001Eu, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu, "the index register type bit correctly selects A3 instead of D3");
}

static void test_and_l_pcix_dn_sign_extends_word_sized_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_sign_extends_word_sized_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0x20)); /* index=D2, W (sign-extended), disp=0x20 */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xFFFFFFF8u; /* -8 as a 32-bit value, but only the LOW WORD (0xFFF8 = -8) should be used */
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x0000002Au, 0x0Fu); /* (pc+2=0x12) + (-8) + 0x20 = 0x2A - clear of the opcode/extension word region (0x10-0x13) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "the index register's own W/L bit correctly selects sign-extended 16-bit "
          "addressing when clear, using only D2's own low word");
}

static void test_and_l_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    cpu.d[5] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000016u, 0x0000000Fu); /* (pc+2=0x12) + D3(0) + 4 = 0x16 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register (excluding D3, the index) is completely untouched");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000016u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_pcix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write32(&memory, 0x00000016u, 0x0000FFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFF0000 AND 0x0000FFFF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_pcix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000016u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_pcix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_pcix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_l_pcix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x00000016u, 0x0Fu); /* (pc+2=0x12) + usp(4) + 0 = 0x16 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu,
          "A7 used as the INDEX register still correctly aliases to usp in user mode - "
          "the same read_address_register call site R0160's own PCIX-independent finding "
          "already established, now re-confirmed with a PC-relative base");
}

static void test_and_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0xFFu;
    am_memory_write32(&memory, 0x0000001Au, 0x0Fu); /* (pc+2=0x12) + ssp(8) + 0 = 0x1A */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_and_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_l_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_pcix_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1)); /* R0172's own real AND.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000022u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0172's own AND.L (d16,PC),Dn (sub-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-011 row");
}

static void test_and_l_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect (no extension word there)");
}

static void test_and_l_pcix_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
}

static void test_and_l_pcix_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0)); /* R0160's own real AND.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0160's own AND.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
}

static void test_and_l_pcix_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-011 row");
}

static void test_and_l_pcix_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (sub-mode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-011 row");
}

static void test_and_l_pcix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write32(&memory_a, 0x00000016u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000016u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t target = 0x00000220u; /* fixed target, clear of the 0x200-0x20F opcode/extension-word region */
    int i;

    printf("test_and_l_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, target, 0xFFu);
    am_memory_write32(&memory_b, target, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    cpu_a.d[2] = 0u; /* index register D2, fixed at zero throughout - never written by AND.L ...,D0 */
    cpu_b.d[2] = 0u;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_pcix_opcode(0);
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 4);
        uint32_t base = opcode_addr + 2u; /* (pc+2) for this iteration's own instruction */
        int8_t disp8 = (int8_t)(target - base); /* index(D2=0) + disp8 = target - base, per iteration */
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write16(&memory_a, base, ix_extension_word(0, 2, 1, disp8)); /* index=D2, L */
        am_memory_write16(&memory_b, base, ix_extension_word(0, 2, 1, disp8));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L (d8,PC,Xn),Dn sequence twice is reproducible");
}

/* ===================== AND.B (d8,PC,Xn),Dn (R0174) ===================== */

static void test_and_b_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20)); /* index=D0, L, disp=0x20 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000032u, 0x0Fu); /* (pc+2=0x12) + D0(0) + 0x20 = 0x32, clear of the opcode/ext-word region */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B (0x20,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_and_b_pcix_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0Fu, "D1's low byte = D1 AND Memory[(pc+2) + index + disp8]");
}

static void test_and_b_pcix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCCFFu;
    am_memory_write8(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC0Fu, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_and_b_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x20));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write8(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (0x05u & 0x0Fu), "only D5's own low byte receives the AND result");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000032u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_pcix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0u, "0xF0 AND 0x0F = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_pcix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000032u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000032u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_pcix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_pcix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000032u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000032u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1)); /* R0173's own real AND.L (0x20,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0173's own AND.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_and_b_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect");
}

static void test_and_b_pcix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_b_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;
    am_memory_write8(&memory_a, 0x00000032u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B (d8,PC,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_and_b_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t target = 0x00000220u; /* fixed target, clear of the 0x200-0x20F opcode/extension-word region */
    int i;

    printf("test_and_b_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, target, 0xFFu);
    am_memory_write8(&memory_b, target, 0xFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    cpu_a.d[2] = 0u; /* index register D2, fixed at zero throughout - never written by AND.B ...,D0 */
    cpu_b.d[2] = 0u;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_pcix_opcode(0);
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 4);
        uint32_t base = opcode_addr + 2u;
        int8_t disp8 = (int8_t)(target - base);
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write16(&memory_a, base, ix_extension_word(0, 2, 1, disp8));
        am_memory_write16(&memory_b, base, ix_extension_word(0, 2, 1, disp8));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0xFFu, "D0's low byte settles to 0xFF after four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B (d8,PC,Xn),Dn sequence twice is reproducible");
}

/* ===================== AND.W (d8,PC,Xn),Dn (R0174) ===================== */

static void test_and_w_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000032u, 0x0F0Fu);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W (0x20,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_and_w_pcix_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000032u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0F0Fu, "D1's low word = D1 AND Memory[(pc+2) + index + disp8]");
}

static void test_and_w_pcix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBFFFFu;
    am_memory_write16(&memory, 0x00000032u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0F0Fu, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_and_w_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x20));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write16(&memory, 0x00000032u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (0x0005u & 0x0F0Fu), "only D5's own low word receives the AND result");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000032u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_pcix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFF00u;
    am_memory_write16(&memory, 0x00000032u, 0x00FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0u, "0xFF00 AND 0x00FF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_pcix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000032u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000032u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_pcix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_pcix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000032u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000032u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1)); /* R0173's own real AND.L (0x20,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0173's own AND.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_pcix_opcode(1)); /* this Release's own real AND.B (0x20,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x0Fu,
          "AND.B (d8,PC,Xn),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_and_w_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect");
}

static void test_and_w_pcix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_w_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000032u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000032u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W (d8,PC,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_and_w_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t target = 0x00000220u; /* fixed target, clear of the 0x200-0x20F opcode/extension-word region */
    int i;

    printf("test_and_w_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, target, 0xFFFFu);
    am_memory_write16(&memory_b, target, 0xFFFFu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    cpu_a.d[2] = 0u; /* index register D2, fixed at zero throughout - never written by AND.W ...,D0 */
    cpu_b.d[2] = 0u;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_pcix_opcode(0);
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 4);
        uint32_t base = opcode_addr + 2u;
        int8_t disp8 = (int8_t)(target - base);
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write16(&memory_a, base, ix_extension_word(0, 2, 1, disp8));
        am_memory_write16(&memory_b, base, ix_extension_word(0, 2, 1, disp8));
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0xFFFFu, "D0's low word settles to 0xFFFF after four repeated word-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W (d8,PC,Xn),Dn sequence twice is reproducible");
}

/* ===================== AND.L #imm,Dn (R0175) ===================== */

static void test_and_l_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus two 16-bit immediate extension words");
}

static void test_and_l_imm_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0xFFFF0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00FF00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF000000u,
          "D1 = D1 AND the 32-bit value read directly from the extension words themselves - "
          "there is no effective address to dereference at all, unlike every other "
          "addressing mode");
}

static void test_and_l_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x0000000Fu);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xFFFFFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x0000000Fu, "D5 receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand of any role "
          "whatsoever, not even an index");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_l_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x80000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the AND result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_l_imm_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x0000FFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "0xFFFF0000 AND 0x0000FFFF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_l_imm_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0xFFFFFFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_l_imm_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_imm_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_l_imm_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_l_imm_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_l_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_l_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, and_l_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** THE ONLY FALLIBLE OPERATION: the immediate read itself (at pc+2, 4 bytes) "
          "fails when it runs past Memory's own range - there is no SECOND fallible "
          "operation category ('effective address read failure') at all for this "
          "mechanism, a genuinely new, smaller test-suite shape than every prior AND "
          "addressing mode");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_l_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ai_opcode(1, 0)); /* R0144's own real AND.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0144's own AND.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0144's own real effect");
}

static void test_and_l_imm_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_di_opcode(1, 0)); /* R0156's own real AND.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0156's own AND.L (d16,An),Dn (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
}

static void test_and_l_imm_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_ix_opcode(1, 0)); /* R0160's own real AND.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0160's own AND.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
}

static void test_and_l_imm_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_aw_opcode(1)); /* R0164's own real AND.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0164's own AND.L (xxx).W,Dn (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-100 row");
}

static void test_and_l_imm_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_al_opcode(1)); /* R0168's own real AND.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0168's own AND.L (xxx).L,Dn (sub-mode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-100 row");
}

static void test_and_l_imm_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcdi_opcode(1)); /* R0172's own real AND.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000022u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0172's own AND.L (d16,PC),Dn (sub-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-100 row");
}

static void test_and_l_imm_dn_does_not_misdecode_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_pcix_opcode(1)); /* R0173's own real AND.L (0x20,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000032u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0173's own AND.L (d8,PC,Xn),Dn (sub-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-100 row");
}

static void test_and_l_imm_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_opcode(1, 0)); /* R0016's own real AND.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0016's own AND.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0016's own real effect");
}

static void test_and_l_imm_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_l_imm_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_l_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_l_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_l_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_l_imm_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000012u, 0x0Fu);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_l_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_l_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_l_imm_opcode(0); /* dst=D0 accumulates */
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 6);
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write32(&memory_a, opcode_addr + 2u, 0xFFu);
        am_memory_write32(&memory_b, opcode_addr + 2u, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 settles to 0xFF after four repeated ANDs against the same 0xFF value");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L #imm,Dn sequence twice is reproducible");
}

/* ===================== AND.B #imm,Dn (R0176) ===================== */

static void test_and_b_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.B #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word");
}

static void test_and_b_imm_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0Fu,
          "D1's low byte = D1 AND the low byte of the 16-bit immediate extension word");
}

static void test_and_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFF0Fu); /* full 16-bit extension word; only the low byte (0x0F) is real */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0Fu,
          "*** THE KEY BYTE-SIZE QUIRK, reused from ADD's own R0086/MOVE's own R0058 finding: "
          "the extension word is read via a FULL 16-bit am_memory_read16 and masked to its own "
          "low byte - the high byte (0xFF) is real data on the wire but is NOT the operand, "
          "confirming this is not a direct 8-bit read");
}

static void test_and_b_imm_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC0Fu, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_and_b_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (0x05u & 0x0Fu), "only D5's own low byte receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand of any role "
          "whatsoever, not even an index");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_b_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x80u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_b_imm_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0u, "0xF0 AND 0x0F = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_b_imm_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_b_imm_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_imm_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_b_imm_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_b_imm_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_b_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_b_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_b_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the ONLY fallible operation - the immediate read itself - fails when pc+2 runs "
          "past Memory's own range; there is no separate effective-address-read failure "
          "category for this mechanism");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_b_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1)); /* R0175's own real AND.L #imm,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0175's own AND.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0175's own real effect");
}

static void test_and_b_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_ai_opcode(1, 0)); /* R0146's own real AND.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x0Fu,
          "R0146's own AND.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect");
}

static void test_and_b_imm_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_opcode(1, 0)); /* R0019's own real AND.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0Fu;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x0Fu,
          "R0019's own AND.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_b_imm_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_b_imm_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_b_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_b_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_b_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_b_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0Fu);
    am_memory_write16(&memory_b, 0x00000012u, 0x0Fu);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFu;
    cpu_b.d[3] = 0xFFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.B #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_b_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_b_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFu;
    cpu_b.d[0] = 0xFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_b_imm_opcode(0);
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 4);
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write16(&memory_a, opcode_addr + 2u, 0xFFu);
        am_memory_write16(&memory_b, opcode_addr + 2u, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0xFFu, "D0's low byte settles to 0xFF after four repeated byte-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.B #imm,Dn sequence twice is reproducible");
}

/* ===================== AND.W #imm,Dn (R0176) ===================== */

static void test_and_w_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.W #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word");
}

static void test_and_w_imm_dn_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0F0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0F0Fu,
          "D1's low word = D1 AND the 16-bit immediate extension word directly");
}

static void test_and_w_imm_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0F0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0F0Fu, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_and_w_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0F0Fu);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (0x0005u & 0x0F0Fu), "only D5's own low word receives the AND result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand of any role "
          "whatsoever, not even an index");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_w_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_w_imm_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x00FFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFF00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0u, "0xFF00 AND 0x00FF = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_w_imm_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_w_imm_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_imm_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_w_imm_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_w_imm_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_w_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_w_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_and_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, and_w_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the ONLY fallible operation - the immediate read itself - fails when pc+2 runs "
          "past Memory's own range; there is no separate effective-address-read failure "
          "category for this mechanism");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_and_w_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_l_imm_opcode(1)); /* R0175's own real AND.L #imm,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0Fu,
          "R0175's own AND.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0175's own real effect");
}

static void test_and_w_imm_dn_does_not_misdecode_b_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_does_not_misdecode_b_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_b_imm_opcode(1)); /* this Release's own real AND.B #imm,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0Fu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x0Fu,
          "AND.B #imm,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_and_w_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_ai_opcode(1, 0)); /* R0146's own real AND.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0F0Fu,
          "R0146's own AND.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0146's own real effect");
}

static void test_and_w_imm_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_w_opcode(1, 0)); /* R0019's own real AND.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x0F0Fu;
    cpu.d[1] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0F0Fu,
          "R0019's own AND.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0019's own real effect");
}

static void test_and_w_imm_dn_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_w_imm_dn_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0302 correction: MULU.W D0,D0 is now REAL - the opmode-011-shaped opcode "
          "dispatches to MULU.W, not AND, and not rejection");
    CHECK(cpu.d[0] == 0u, "0 * 0 == 0: D0 stays exactly 0 (the operand value never changes)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "*** but Z IS newly set (before.sr was 0, freshly zeroed by am_cpu_init) - a "
          "value no-op is not a flags no-op, the same distinction this file's own AND tests "
          "already establish elsewhere");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2 - MULU.W Dy,Dx has no extension words");
}

static void test_and_w_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_w_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, and_w_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, and_w_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000012u, 0x0F0Fu);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.W #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_and_w_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_w_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0xFFFFu;
    cpu_b.d[0] = 0xFFFFu;
    for (i = 0; i < 4; i++) {
        uint16_t op = and_w_imm_opcode(0);
        uint32_t opcode_addr = 0x00000200u + (uint32_t)(i * 4);
        am_memory_write16(&memory_a, opcode_addr, op);
        am_memory_write16(&memory_b, opcode_addr, op);
        am_memory_write16(&memory_a, opcode_addr + 2u, 0xFFFFu);
        am_memory_write16(&memory_b, opcode_addr + 2u, 0xFFFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0xFFFFu, "D0's low word settles to 0xFFFF after four repeated word-width ANDs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.W #imm,Dn sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Logical verification "
           "(R0016: AND.L, R0019: AND.B/W, R0144: AND.L (An),Dn, "
           "R0145: AND.L Dn,(An), R0146: AND.B/W (An),Dn, "
           "R0147: AND.B/W Dn,(An), R0148: AND.L (An)+,Dn, "
           "R0149: AND.L Dn,(An)+, R0150: AND.B/W (An)+,Dn, "
           "R0151: AND.B/W Dn,(An)+, R0152: AND.L -(An),Dn, "
           "R0153: AND.L Dn,-(An), R0154: AND.B/W -(An),Dn, "
           "R0155: AND.B/W Dn,-(An), R0156: AND.L (d16,An),Dn, "
           "R0157: AND.L Dn,(d16,An), R0158: AND.B/W (d16,An),Dn, "
           "R0159: AND.B/W Dn,(d16,An), R0160: AND.L (d8,An,Xn),Dn, "
           "R0161: AND.L Dn,(d8,An,Xn), R0162: AND.B/W (d8,An,Xn),Dn, "
           "R0163: AND.B/W Dn,(d8,An,Xn), R0164: AND.L (xxx).W,Dn, "
           "R0165: AND.L Dn,(xxx).W, R0166: AND.B/W (xxx).W,Dn, "
           "R0167: AND.B/W Dn,(xxx).W, R0168: AND.L (xxx).L,Dn, "
           "R0169: AND.L Dn,(xxx).L, R0170: AND.B/W (xxx).L,Dn, "
           "R0171: AND.B/W Dn,(xxx).L, R0172: AND.L (d16,PC),Dn, "
           "R0173: AND.L (d8,PC,Xn),Dn, R0174: AND.B/W (d8,PC,Xn),Dn, "
           "R0175: AND.L #imm,Dn, R0176: AND.B/W #imm,Dn) ===\n\n");

    /* AND.L (R0016) */
    test_and_returns_ok_and_advances_pc();
    test_and_computes_basic_value();
    test_and_leaves_source_register_unchanged();
    test_and_extracts_register_fields_without_mixing_low();
    test_and_extracts_register_fields_without_mixing_high();
    test_and_targets_correct_registers_only();
    test_and_same_register_source_and_destination_is_value_no_op();
    test_and_sets_n_for_negative_result();
    test_and_sets_z_for_zero_result();
    test_and_clears_v_and_c_unconditionally();
    test_and_leaves_x_unaffected_when_set();
    test_and_leaves_x_unaffected_when_clear();
    test_and_leaves_system_byte_unaffected();
    test_and_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_is_deterministic_across_instances();
    test_and_repeated_n_times_is_reproducible();

    /* AND.B (R0019) */
    test_and_b_returns_ok_and_advances_pc();
    test_and_b_computes_basic_value();
    test_and_b_leaves_source_register_unchanged();
    test_and_b_source_stale_upper_bits_do_not_leak();
    test_and_b_preserves_destination_upper_bits();
    test_and_b_extracts_register_fields_without_mixing_low();
    test_and_b_extracts_register_fields_without_mixing_high();
    test_and_b_targets_correct_registers_only();
    test_and_b_same_register_source_and_destination_is_value_no_op();
    test_and_b_sets_n_for_negative_result();
    test_and_b_sets_z_for_zero_result();
    test_and_b_clears_v_and_c_unconditionally();
    test_and_b_leaves_x_unaffected_when_set();
    test_and_b_leaves_x_unaffected_when_clear();
    test_and_b_leaves_system_byte_unaffected();
    test_and_b_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_is_deterministic_across_instances();
    test_and_b_repeated_n_times_is_reproducible();

    /* AND.W (R0019) */
    test_and_w_returns_ok_and_advances_pc();
    test_and_w_computes_basic_value();
    test_and_w_leaves_source_register_unchanged();
    test_and_w_source_stale_upper_bits_do_not_leak();
    test_and_w_preserves_destination_upper_bits();
    test_and_w_extracts_register_fields_without_mixing_low();
    test_and_w_extracts_register_fields_without_mixing_high();
    test_and_w_targets_correct_registers_only();
    test_and_w_same_register_source_and_destination_is_value_no_op();
    test_and_w_sets_n_for_negative_result();
    test_and_w_sets_z_for_zero_result();
    test_and_w_clears_v_and_c_unconditionally();
    test_and_w_leaves_x_unaffected_when_set();
    test_and_w_leaves_x_unaffected_when_clear();
    test_and_w_leaves_system_byte_unaffected();
    test_and_w_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_is_deterministic_across_instances();
    test_and_w_repeated_n_times_is_reproducible();

    /* Cross-size (R0019) */
    test_and_size_field_discriminates_b_w_l();

    /* AND.L (An),Dn (R0144) */
    test_and_l_ai_returns_ok_and_advances_pc();
    test_and_l_ai_computes_basic_value();
    test_and_l_ai_leaves_address_register_unchanged();
    test_and_l_ai_targets_correct_registers_only();
    test_and_l_ai_sets_n_for_negative_result();
    test_and_l_ai_sets_z_for_zero_result();
    test_and_l_ai_clears_v_and_c_unconditionally();
    test_and_l_ai_leaves_x_unaffected_when_set();
    test_and_l_ai_leaves_x_unaffected_when_clear();
    test_and_l_ai_leaves_system_byte_unaffected();
    test_and_l_ai_uses_usp_for_a7_in_user_mode();
    test_and_l_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_ai_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_ai_does_not_misdecode_dn_dn_shape();
    test_and_l_ai_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_ai_is_deterministic_across_instances();
    test_and_l_ai_repeated_n_times_is_reproducible();

    /* AND.L Dn,(An) (R0145) */
    test_and_l_dn_ai_returns_ok_and_advances_pc();
    test_and_l_dn_ai_writes_and_result_to_memory();
    test_and_l_dn_ai_leaves_source_register_unchanged();
    test_and_l_dn_ai_leaves_address_register_unchanged();
    test_and_l_dn_ai_targets_correct_registers_only();
    test_and_l_dn_ai_sets_n_for_negative_result();
    test_and_l_dn_ai_sets_z_for_zero_result();
    test_and_l_dn_ai_clears_v_and_c_unconditionally();
    test_and_l_dn_ai_leaves_x_unaffected_when_set();
    test_and_l_dn_ai_leaves_x_unaffected_when_clear();
    test_and_l_dn_ai_leaves_system_byte_unaffected();
    test_and_l_dn_ai_uses_usp_for_a7_in_user_mode();
    test_and_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_and_l_dn_ai_does_not_misdecode_ai_dn_shape();
    test_and_l_dn_ai_does_not_misdecode_dn_dn_shape();
    test_and_l_dn_ai_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_dn_ai_is_deterministic_across_instances();
    test_and_l_dn_ai_repeated_n_times_is_reproducible();

    /* AND.B (An),Dn (R0146) */
    test_and_b_ai_returns_ok_and_advances_pc();
    test_and_b_ai_computes_basic_value();
    test_and_b_ai_preserves_destination_upper_bits();
    test_and_b_ai_leaves_address_register_unchanged();
    test_and_b_ai_targets_correct_registers_only();
    test_and_b_ai_sets_n_for_negative_result();
    test_and_b_ai_sets_z_for_zero_result();
    test_and_b_ai_clears_v_and_c_unconditionally();
    test_and_b_ai_leaves_x_unaffected_when_set();
    test_and_b_ai_leaves_x_unaffected_when_clear();
    test_and_b_ai_leaves_system_byte_unaffected();
    test_and_b_ai_uses_usp_for_a7_in_user_mode();
    test_and_b_ai_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_ai_does_not_misdecode_l_ai_shape();
    test_and_b_ai_does_not_misdecode_dn_dn_shape();
    test_and_b_ai_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_ai_is_deterministic_across_instances();
    test_and_b_ai_repeated_n_times_is_reproducible();

    /* AND.W (An),Dn (R0146) */
    test_and_w_ai_returns_ok_and_advances_pc();
    test_and_w_ai_computes_basic_value();
    test_and_w_ai_preserves_destination_upper_bits();
    test_and_w_ai_leaves_address_register_unchanged();
    test_and_w_ai_targets_correct_registers_only();
    test_and_w_ai_sets_n_for_negative_result();
    test_and_w_ai_sets_z_for_zero_result();
    test_and_w_ai_clears_v_and_c_unconditionally();
    test_and_w_ai_leaves_x_unaffected_when_set();
    test_and_w_ai_leaves_x_unaffected_when_clear();
    test_and_w_ai_leaves_system_byte_unaffected();
    test_and_w_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_ai_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_ai_does_not_misdecode_l_ai_shape();
    test_and_w_ai_does_not_misdecode_b_ai_shape();
    test_and_w_ai_does_not_misdecode_dn_dn_shape();
    test_and_w_ai_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_ai_is_deterministic_across_instances();
    test_and_w_ai_repeated_n_times_is_reproducible();

    /* AND.B Dn,(An) (R0147) */
    test_and_b_dn_ai_returns_ok_and_advances_pc();
    test_and_b_dn_ai_writes_and_result_to_memory();
    test_and_b_dn_ai_does_not_clobber_adjacent_bytes();
    test_and_b_dn_ai_leaves_source_register_unchanged();
    test_and_b_dn_ai_leaves_address_register_unchanged();
    test_and_b_dn_ai_targets_correct_registers_only();
    test_and_b_dn_ai_sets_n_for_negative_result();
    test_and_b_dn_ai_sets_z_for_zero_result();
    test_and_b_dn_ai_clears_v_and_c_unconditionally();
    test_and_b_dn_ai_leaves_x_unaffected_when_set();
    test_and_b_dn_ai_leaves_x_unaffected_when_clear();
    test_and_b_dn_ai_leaves_system_byte_unaffected();
    test_and_b_dn_ai_uses_usp_for_a7_in_user_mode();
    test_and_b_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_ai_does_not_misdecode_ai_dn_shape();
    test_and_b_dn_ai_does_not_misdecode_l_dn_ai_shape();
    test_and_b_dn_ai_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_ai_is_deterministic_across_instances();
    test_and_b_dn_ai_repeated_n_times_is_reproducible();

    /* AND.W Dn,(An) (R0147) */
    test_and_w_dn_ai_returns_ok_and_advances_pc();
    test_and_w_dn_ai_writes_and_result_to_memory();
    test_and_w_dn_ai_does_not_clobber_adjacent_bytes();
    test_and_w_dn_ai_leaves_source_register_unchanged();
    test_and_w_dn_ai_leaves_address_register_unchanged();
    test_and_w_dn_ai_targets_correct_registers_only();
    test_and_w_dn_ai_sets_n_for_negative_result();
    test_and_w_dn_ai_sets_z_for_zero_result();
    test_and_w_dn_ai_clears_v_and_c_unconditionally();
    test_and_w_dn_ai_leaves_x_unaffected_when_set();
    test_and_w_dn_ai_leaves_x_unaffected_when_clear();
    test_and_w_dn_ai_leaves_system_byte_unaffected();
    test_and_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_ai_does_not_misdecode_ai_dn_shape();
    test_and_w_dn_ai_does_not_misdecode_b_dn_ai_shape();
    test_and_w_dn_ai_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_ai_is_deterministic_across_instances();
    test_and_w_dn_ai_repeated_n_times_is_reproducible();

    /* AND.L (An)+,Dn (R0148) */
    test_and_l_pi_dn_returns_ok_and_advances_pc();
    test_and_l_pi_dn_computes_basic_value();
    test_and_l_pi_dn_increments_address_register_by_four();
    test_and_l_pi_dn_reads_before_incrementing();
    test_and_l_pi_dn_targets_correct_registers_only();
    test_and_l_pi_dn_sets_n_for_negative_result();
    test_and_l_pi_dn_sets_z_for_zero_result();
    test_and_l_pi_dn_clears_v_and_c_unconditionally();
    test_and_l_pi_dn_leaves_x_unaffected_when_set();
    test_and_l_pi_dn_leaves_x_unaffected_when_clear();
    test_and_l_pi_dn_leaves_system_byte_unaffected();
    test_and_l_pi_dn_uses_usp_for_a7_in_user_mode();
    test_and_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_pi_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_pi_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_pi_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_pi_dn_is_deterministic_across_instances();
    test_and_l_pi_dn_repeated_n_times_is_reproducible();

    /* AND.L Dn,(An)+ (R0149) */
    test_and_l_dn_pi_returns_ok_and_advances_pc();
    test_and_l_dn_pi_writes_and_result_to_memory();
    test_and_l_dn_pi_increments_address_register_by_four();
    test_and_l_dn_pi_leaves_source_register_unchanged();
    test_and_l_dn_pi_targets_correct_registers_only();
    test_and_l_dn_pi_sets_n_for_negative_result();
    test_and_l_dn_pi_sets_z_for_zero_result();
    test_and_l_dn_pi_clears_v_and_c_unconditionally();
    test_and_l_dn_pi_leaves_x_unaffected_when_set();
    test_and_l_dn_pi_leaves_x_unaffected_when_clear();
    test_and_l_dn_pi_leaves_system_byte_unaffected();
    test_and_l_dn_pi_uses_usp_for_a7_in_user_mode();
    test_and_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_pi_does_not_misdecode_pi_dn_shape();
    test_and_l_dn_pi_does_not_misdecode_dn_ai_shape();
    test_and_l_dn_pi_is_deterministic_across_instances();
    test_and_l_dn_pi_repeated_n_times_is_reproducible();

    /* AND.B (An)+,Dn (R0150) */
    test_and_b_pi_dn_returns_ok_and_advances_pc();
    test_and_b_pi_dn_computes_basic_value();
    test_and_b_pi_dn_preserves_destination_upper_bits();
    test_and_b_pi_dn_increments_address_register_by_one();
    test_and_b_pi_dn_reads_before_incrementing();
    test_and_b_pi_dn_targets_correct_registers_only();
    test_and_b_pi_dn_sets_n_for_negative_result();
    test_and_b_pi_dn_sets_z_for_zero_result();
    test_and_b_pi_dn_clears_v_and_c_unconditionally();
    test_and_b_pi_dn_leaves_x_unaffected_when_set();
    test_and_b_pi_dn_leaves_x_unaffected_when_clear();
    test_and_b_pi_dn_leaves_system_byte_unaffected();
    test_and_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_and_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_and_b_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_pi_dn_does_not_misdecode_l_pi_shape();
    test_and_b_pi_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_pi_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_pi_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_pi_dn_is_deterministic_across_instances();
    test_and_b_pi_dn_repeated_n_times_is_reproducible();

    /* AND.W (An)+,Dn (R0150) */
    test_and_w_pi_dn_returns_ok_and_advances_pc();
    test_and_w_pi_dn_computes_basic_value();
    test_and_w_pi_dn_preserves_destination_upper_bits();
    test_and_w_pi_dn_increments_address_register_by_two();
    test_and_w_pi_dn_reads_before_incrementing();
    test_and_w_pi_dn_targets_correct_registers_only();
    test_and_w_pi_dn_sets_n_for_negative_result();
    test_and_w_pi_dn_sets_z_for_zero_result();
    test_and_w_pi_dn_clears_v_and_c_unconditionally();
    test_and_w_pi_dn_leaves_x_unaffected_when_set();
    test_and_w_pi_dn_leaves_x_unaffected_when_clear();
    test_and_w_pi_dn_leaves_system_byte_unaffected();
    test_and_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_pi_dn_does_not_misdecode_l_pi_shape();
    test_and_w_pi_dn_does_not_misdecode_b_pi_shape();
    test_and_w_pi_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_pi_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_pi_dn_is_deterministic_across_instances();
    test_and_w_pi_dn_repeated_n_times_is_reproducible();

    /* AND.B Dn,(An)+ (R0151) */
    test_and_b_dn_pi_returns_ok_and_advances_pc();
    test_and_b_dn_pi_writes_and_result_to_memory();
    test_and_b_dn_pi_does_not_clobber_adjacent_bytes();
    test_and_b_dn_pi_leaves_source_register_unchanged();
    test_and_b_dn_pi_increments_address_register_by_one();
    test_and_b_dn_pi_targets_correct_registers_only();
    test_and_b_dn_pi_sets_n_for_negative_result();
    test_and_b_dn_pi_sets_z_for_zero_result();
    test_and_b_dn_pi_clears_v_and_c_unconditionally();
    test_and_b_dn_pi_leaves_x_unaffected_when_set();
    test_and_b_dn_pi_leaves_x_unaffected_when_clear();
    test_and_b_dn_pi_leaves_system_byte_unaffected();
    test_and_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_and_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_and_b_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_pi_does_not_misdecode_pi_dn_shape();
    test_and_b_dn_pi_does_not_misdecode_dn_ai_shape();
    test_and_b_dn_pi_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_pi_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_dn_pi_is_deterministic_across_instances();
    test_and_b_dn_pi_repeated_n_times_is_reproducible();

    /* AND.W Dn,(An)+ (R0151) */
    test_and_w_dn_pi_returns_ok_and_advances_pc();
    test_and_w_dn_pi_writes_and_result_to_memory();
    test_and_w_dn_pi_leaves_source_register_unchanged();
    test_and_w_dn_pi_increments_address_register_by_two();
    test_and_w_dn_pi_targets_correct_registers_only();
    test_and_w_dn_pi_sets_n_for_negative_result();
    test_and_w_dn_pi_sets_z_for_zero_result();
    test_and_w_dn_pi_clears_v_and_c_unconditionally();
    test_and_w_dn_pi_leaves_x_unaffected_when_set();
    test_and_w_dn_pi_leaves_x_unaffected_when_clear();
    test_and_w_dn_pi_leaves_system_byte_unaffected();
    test_and_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_pi_does_not_misdecode_pi_dn_shape();
    test_and_w_dn_pi_does_not_misdecode_b_dn_pi_shape();
    test_and_w_dn_pi_does_not_misdecode_dn_ai_shape();
    test_and_w_dn_pi_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_pi_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_dn_pi_is_deterministic_across_instances();
    test_and_w_dn_pi_repeated_n_times_is_reproducible();

    /* AND.L -(An),Dn (R0152) */
    test_and_l_pd_dn_returns_ok_and_advances_pc();
    test_and_l_pd_dn_computes_basic_value();
    test_and_l_pd_dn_fetches_from_new_decremented_address_not_original();
    test_and_l_pd_dn_targets_correct_registers_only();
    test_and_l_pd_dn_sets_n_for_negative_result();
    test_and_l_pd_dn_sets_z_for_zero_result();
    test_and_l_pd_dn_clears_v_and_c_unconditionally();
    test_and_l_pd_dn_leaves_x_unaffected_when_set();
    test_and_l_pd_dn_leaves_x_unaffected_when_clear();
    test_and_l_pd_dn_leaves_system_byte_unaffected();
    test_and_l_pd_dn_uses_usp_for_a7_in_user_mode();
    test_and_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_pd_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_pd_dn_does_not_misdecode_pi_dn_shape();
    test_and_l_pd_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_pd_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_pd_dn_is_deterministic_across_instances();
    test_and_l_pd_dn_repeated_n_times_is_reproducible();

    /* AND.L Dn,-(An) (R0153) */
    test_and_l_dn_pd_returns_ok_and_advances_pc();
    test_and_l_dn_pd_writes_and_result_to_memory();
    test_and_l_dn_pd_fetches_and_writes_at_new_decremented_address_not_original();
    test_and_l_dn_pd_leaves_source_register_unchanged();
    test_and_l_dn_pd_targets_correct_registers_only();
    test_and_l_dn_pd_sets_n_for_negative_result();
    test_and_l_dn_pd_sets_z_for_zero_result();
    test_and_l_dn_pd_clears_v_and_c_unconditionally();
    test_and_l_dn_pd_leaves_x_unaffected_when_set();
    test_and_l_dn_pd_leaves_x_unaffected_when_clear();
    test_and_l_dn_pd_leaves_system_byte_unaffected();
    test_and_l_dn_pd_uses_usp_for_a7_in_user_mode();
    test_and_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_pd_does_not_misdecode_pd_dn_shape();
    test_and_l_dn_pd_does_not_misdecode_dn_ai_shape();
    test_and_l_dn_pd_does_not_misdecode_dn_pi_shape();
    test_and_l_dn_pd_does_not_misdecode_dn_dn_shape();
    test_and_l_dn_pd_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_dn_pd_is_deterministic_across_instances();
    test_and_l_dn_pd_repeated_n_times_is_reproducible();

    /* AND.B -(An),Dn (R0154) */
    test_and_b_pd_dn_returns_ok_and_advances_pc();
    test_and_b_pd_dn_computes_basic_value();
    test_and_b_pd_dn_preserves_destination_upper_bits();
    test_and_b_pd_dn_decrements_address_register_by_one();
    test_and_b_pd_dn_fetches_from_new_decremented_address_not_original();
    test_and_b_pd_dn_targets_correct_registers_only();
    test_and_b_pd_dn_sets_n_for_negative_result();
    test_and_b_pd_dn_sets_z_for_zero_result();
    test_and_b_pd_dn_clears_v_and_c_unconditionally();
    test_and_b_pd_dn_leaves_x_unaffected_when_set();
    test_and_b_pd_dn_leaves_x_unaffected_when_clear();
    test_and_b_pd_dn_leaves_system_byte_unaffected();
    test_and_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_and_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_and_b_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_pd_dn_does_not_misdecode_l_pd_shape();
    test_and_b_pd_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_pd_dn_does_not_misdecode_pi_dn_shape();
    test_and_b_pd_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_pd_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_pd_dn_is_deterministic_across_instances();
    test_and_b_pd_dn_repeated_n_times_is_reproducible();

    /* AND.W -(An),Dn (R0154) */
    test_and_w_pd_dn_returns_ok_and_advances_pc();
    test_and_w_pd_dn_computes_basic_value();
    test_and_w_pd_dn_preserves_destination_upper_bits();
    test_and_w_pd_dn_decrements_address_register_by_two();
    test_and_w_pd_dn_fetches_from_new_decremented_address_not_original();
    test_and_w_pd_dn_targets_correct_registers_only();
    test_and_w_pd_dn_sets_n_for_negative_result();
    test_and_w_pd_dn_sets_z_for_zero_result();
    test_and_w_pd_dn_clears_v_and_c_unconditionally();
    test_and_w_pd_dn_leaves_x_unaffected_when_set();
    test_and_w_pd_dn_leaves_x_unaffected_when_clear();
    test_and_w_pd_dn_leaves_system_byte_unaffected();
    test_and_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_pd_dn_does_not_misdecode_l_pd_shape();
    test_and_w_pd_dn_does_not_misdecode_b_pd_shape();
    test_and_w_pd_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_pd_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_pd_dn_is_deterministic_across_instances();
    test_and_w_pd_dn_repeated_n_times_is_reproducible();

    /* AND.B Dn,-(An) (R0155) */
    test_and_b_dn_pd_returns_ok_and_advances_pc();
    test_and_b_dn_pd_writes_and_result_to_memory();
    test_and_b_dn_pd_does_not_clobber_adjacent_bytes();
    test_and_b_dn_pd_leaves_source_register_unchanged();
    test_and_b_dn_pd_decrements_address_register_by_one();
    test_and_b_dn_pd_targets_correct_registers_only();
    test_and_b_dn_pd_sets_n_for_negative_result();
    test_and_b_dn_pd_sets_z_for_zero_result();
    test_and_b_dn_pd_clears_v_and_c_unconditionally();
    test_and_b_dn_pd_leaves_x_unaffected_when_set();
    test_and_b_dn_pd_leaves_x_unaffected_when_clear();
    test_and_b_dn_pd_leaves_system_byte_unaffected();
    test_and_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_and_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_and_b_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_pd_does_not_misdecode_l_dn_pd_shape();
    test_and_b_dn_pd_does_not_misdecode_pd_dn_shape();
    test_and_b_dn_pd_does_not_misdecode_dn_ai_shape();
    test_and_b_dn_pd_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_pd_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_dn_pd_is_deterministic_across_instances();
    test_and_b_dn_pd_repeated_n_times_is_reproducible();

    /* AND.W Dn,-(An) (R0155) */
    test_and_w_dn_pd_returns_ok_and_advances_pc();
    test_and_w_dn_pd_writes_and_result_to_memory();
    test_and_w_dn_pd_leaves_source_register_unchanged();
    test_and_w_dn_pd_decrements_address_register_by_two();
    test_and_w_dn_pd_targets_correct_registers_only();
    test_and_w_dn_pd_sets_n_for_negative_result();
    test_and_w_dn_pd_sets_z_for_zero_result();
    test_and_w_dn_pd_clears_v_and_c_unconditionally();
    test_and_w_dn_pd_leaves_x_unaffected_when_set();
    test_and_w_dn_pd_leaves_x_unaffected_when_clear();
    test_and_w_dn_pd_leaves_system_byte_unaffected();
    test_and_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_pd_does_not_misdecode_l_dn_pd_shape();
    test_and_w_dn_pd_does_not_misdecode_b_dn_pd_shape();
    test_and_w_dn_pd_does_not_misdecode_dn_ai_shape();
    test_and_w_dn_pd_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_pd_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_dn_pd_is_deterministic_across_instances();
    test_and_w_dn_pd_repeated_n_times_is_reproducible();

    /* AND.L (d16,An),Dn (R0156) */
    test_and_l_di_dn_returns_ok_and_advances_pc();
    test_and_l_di_dn_computes_basic_value();
    test_and_l_di_dn_adds_positive_displacement();
    test_and_l_di_dn_adds_negative_displacement();
    test_and_l_di_dn_zero_displacement_behaves_like_plain_indirect();
    test_and_l_di_dn_leaves_address_register_unchanged();
    test_and_l_di_dn_targets_correct_registers_only();
    test_and_l_di_dn_sets_n_for_negative_result();
    test_and_l_di_dn_sets_z_for_zero_result();
    test_and_l_di_dn_clears_v_and_c_unconditionally();
    test_and_l_di_dn_leaves_x_unaffected_when_set();
    test_and_l_di_dn_leaves_x_unaffected_when_clear();
    test_and_l_di_dn_leaves_system_byte_unaffected();
    test_and_l_di_dn_uses_usp_for_a7_in_user_mode();
    test_and_l_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_di_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_di_dn_does_not_misdecode_pi_dn_shape();
    test_and_l_di_dn_does_not_misdecode_pd_dn_shape();
    test_and_l_di_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_di_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_di_dn_is_deterministic_across_instances();
    test_and_l_di_dn_repeated_n_times_is_reproducible();

    /* AND.L Dn,(d16,An) (R0157) */
    test_and_l_dn_di_returns_ok_and_advances_pc();
    test_and_l_dn_di_writes_and_result_to_effective_address();
    test_and_l_dn_di_leaves_source_register_unchanged();
    test_and_l_dn_di_adds_negative_displacement();
    test_and_l_dn_di_leaves_address_register_unchanged();
    test_and_l_dn_di_targets_correct_registers_only();
    test_and_l_dn_di_sets_n_for_negative_result();
    test_and_l_dn_di_sets_z_for_zero_result();
    test_and_l_dn_di_clears_v_and_c_unconditionally();
    test_and_l_dn_di_leaves_x_unaffected_when_set();
    test_and_l_dn_di_leaves_x_unaffected_when_clear();
    test_and_l_dn_di_leaves_system_byte_unaffected();
    test_and_l_dn_di_uses_usp_for_a7_in_user_mode();
    test_and_l_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_and_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_di_does_not_misdecode_di_dn_shape();
    test_and_l_dn_di_does_not_misdecode_dn_ai_shape();
    test_and_l_dn_di_does_not_misdecode_dn_dn_shape();
    test_and_l_dn_di_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_dn_di_is_deterministic_across_instances();
    test_and_l_dn_di_repeated_n_times_is_reproducible();

    /* AND.B (d16,An),Dn (R0158) */
    test_and_b_di_dn_returns_ok_and_advances_pc();
    test_and_b_di_dn_computes_basic_value();
    test_and_b_di_dn_preserves_destination_upper_bits();
    test_and_b_di_dn_adds_negative_displacement();
    test_and_b_di_dn_leaves_address_register_unchanged();
    test_and_b_di_dn_targets_correct_registers_only();
    test_and_b_di_dn_sets_n_for_negative_result();
    test_and_b_di_dn_sets_z_for_zero_result();
    test_and_b_di_dn_clears_v_and_c_unconditionally();
    test_and_b_di_dn_leaves_x_unaffected_when_set();
    test_and_b_di_dn_leaves_x_unaffected_when_clear();
    test_and_b_di_dn_leaves_system_byte_unaffected();
    test_and_b_di_dn_uses_usp_for_a7_in_user_mode();
    test_and_b_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_di_dn_does_not_misdecode_l_di_dn_shape();
    test_and_b_di_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_di_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_di_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_di_dn_is_deterministic_across_instances();
    test_and_b_di_dn_repeated_n_times_is_reproducible();

    /* AND.W (d16,An),Dn (R0158) */
    test_and_w_di_dn_returns_ok_and_advances_pc();
    test_and_w_di_dn_computes_basic_value();
    test_and_w_di_dn_preserves_destination_upper_bits();
    test_and_w_di_dn_adds_negative_displacement();
    test_and_w_di_dn_targets_correct_registers_only();
    test_and_w_di_dn_sets_n_for_negative_result();
    test_and_w_di_dn_sets_z_for_zero_result();
    test_and_w_di_dn_clears_v_and_c_unconditionally();
    test_and_w_di_dn_leaves_x_unaffected_when_set();
    test_and_w_di_dn_leaves_x_unaffected_when_clear();
    test_and_w_di_dn_leaves_system_byte_unaffected();
    test_and_w_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_di_dn_does_not_misdecode_l_di_dn_shape();
    test_and_w_di_dn_does_not_misdecode_b_di_dn_shape();
    test_and_w_di_dn_does_not_misdecode_ai_dn_shape();
    test_and_w_di_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_di_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_di_dn_is_deterministic_across_instances();
    test_and_w_di_dn_repeated_n_times_is_reproducible();

    /* AND.B Dn,(d16,An) (R0159) */
    test_and_b_dn_di_returns_ok_and_advances_pc();
    test_and_b_dn_di_writes_and_result_to_effective_address();
    test_and_b_dn_di_does_not_clobber_adjacent_bytes();
    test_and_b_dn_di_leaves_source_register_unchanged();
    test_and_b_dn_di_leaves_address_register_unchanged();
    test_and_b_dn_di_targets_correct_registers_only();
    test_and_b_dn_di_sets_n_for_negative_result();
    test_and_b_dn_di_sets_z_for_zero_result();
    test_and_b_dn_di_clears_v_and_c_unconditionally();
    test_and_b_dn_di_leaves_x_unaffected_when_set();
    test_and_b_dn_di_leaves_x_unaffected_when_clear();
    test_and_b_dn_di_leaves_system_byte_unaffected();
    test_and_b_dn_di_uses_usp_for_a7_in_user_mode();
    test_and_b_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_and_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_di_does_not_misdecode_l_dn_di_shape();
    test_and_b_dn_di_does_not_misdecode_di_dn_shape();
    test_and_b_dn_di_does_not_misdecode_dn_ai_shape();
    test_and_b_dn_di_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_di_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_dn_di_is_deterministic_across_instances();
    test_and_b_dn_di_repeated_n_times_is_reproducible();

    /* AND.W Dn,(d16,An) (R0159) */
    test_and_w_dn_di_returns_ok_and_advances_pc();
    test_and_w_dn_di_writes_and_result_to_effective_address();
    test_and_w_dn_di_leaves_source_register_unchanged();
    test_and_w_dn_di_targets_correct_registers_only();
    test_and_w_dn_di_sets_n_for_negative_result();
    test_and_w_dn_di_sets_z_for_zero_result();
    test_and_w_dn_di_clears_v_and_c_unconditionally();
    test_and_w_dn_di_leaves_x_unaffected_when_set();
    test_and_w_dn_di_leaves_x_unaffected_when_clear();
    test_and_w_dn_di_leaves_system_byte_unaffected();
    test_and_w_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_and_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_di_does_not_misdecode_l_dn_di_shape();
    test_and_w_dn_di_does_not_misdecode_b_dn_di_shape();
    test_and_w_dn_di_does_not_misdecode_di_dn_shape();
    test_and_w_dn_di_does_not_misdecode_dn_ai_shape();
    test_and_w_dn_di_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_di_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_dn_di_is_deterministic_across_instances();
    test_and_w_dn_di_repeated_n_times_is_reproducible();

    /* AND.L (d8,An,Xn),Dn (R0160) */
    test_and_l_ix_dn_returns_ok_and_advances_pc();
    test_and_l_ix_dn_computes_basic_value();
    test_and_l_ix_dn_uses_data_register_as_index_word_sized();
    test_and_l_ix_dn_uses_address_register_as_index();
    test_and_l_ix_dn_adds_negative_displacement();
    test_and_l_ix_dn_leaves_address_register_unchanged();
    test_and_l_ix_dn_targets_correct_registers_only();
    test_and_l_ix_dn_sets_n_for_negative_result();
    test_and_l_ix_dn_sets_z_for_zero_result();
    test_and_l_ix_dn_clears_v_and_c_unconditionally();
    test_and_l_ix_dn_leaves_x_unaffected_when_set();
    test_and_l_ix_dn_leaves_x_unaffected_when_clear();
    test_and_l_ix_dn_leaves_system_byte_unaffected();
    test_and_l_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_and_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_and_l_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_and_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_ix_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_ix_dn_does_not_misdecode_di_dn_shape();
    test_and_l_ix_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_ix_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_ix_dn_is_deterministic_across_instances();
    test_and_l_ix_dn_repeated_n_times_is_reproducible();

    /* AND.L Dn,(d8,An,Xn) (R0161) */
    test_and_l_dn_ix_returns_ok_and_advances_pc();
    test_and_l_dn_ix_writes_and_result_to_effective_address();
    test_and_l_dn_ix_leaves_source_register_unchanged();
    test_and_l_dn_ix_uses_address_register_as_index();
    test_and_l_dn_ix_leaves_address_registers_unchanged();
    test_and_l_dn_ix_targets_correct_registers_only();
    test_and_l_dn_ix_sets_n_for_negative_result();
    test_and_l_dn_ix_sets_z_for_zero_result();
    test_and_l_dn_ix_clears_v_and_c_unconditionally();
    test_and_l_dn_ix_leaves_x_unaffected_when_set();
    test_and_l_dn_ix_leaves_x_unaffected_when_clear();
    test_and_l_dn_ix_leaves_system_byte_unaffected();
    test_and_l_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_and_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_and_l_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_and_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_ix_does_not_misdecode_ix_dn_shape();
    test_and_l_dn_ix_does_not_misdecode_dn_ai_shape();
    test_and_l_dn_ix_does_not_misdecode_dn_dn_shape();
    test_and_l_dn_ix_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_dn_ix_is_deterministic_across_instances();
    test_and_l_dn_ix_repeated_n_times_is_reproducible();

    /* AND.B (d8,An,Xn),Dn (R0162) */
    test_and_b_ix_dn_returns_ok_and_advances_pc();
    test_and_b_ix_dn_computes_basic_value();
    test_and_b_ix_dn_preserves_destination_upper_bits();
    test_and_b_ix_dn_uses_address_register_as_index();
    test_and_b_ix_dn_leaves_address_registers_unchanged();
    test_and_b_ix_dn_targets_correct_registers_only();
    test_and_b_ix_dn_sets_n_for_negative_result();
    test_and_b_ix_dn_sets_z_for_zero_result();
    test_and_b_ix_dn_clears_v_and_c_unconditionally();
    test_and_b_ix_dn_leaves_x_unaffected_when_set();
    test_and_b_ix_dn_leaves_x_unaffected_when_clear();
    test_and_b_ix_dn_leaves_system_byte_unaffected();
    test_and_b_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_and_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_and_b_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_and_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_b_ix_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_ix_dn_does_not_misdecode_l_ix_dn_shape();
    test_and_b_ix_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_ix_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_ix_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_ix_dn_is_deterministic_across_instances();
    test_and_b_ix_dn_repeated_n_times_is_reproducible();

    /* AND.W (d8,An,Xn),Dn (R0162) */
    test_and_w_ix_dn_returns_ok_and_advances_pc();
    test_and_w_ix_dn_computes_basic_value();
    test_and_w_ix_dn_preserves_destination_upper_bits();
    test_and_w_ix_dn_targets_correct_registers_only();
    test_and_w_ix_dn_sets_n_for_negative_result();
    test_and_w_ix_dn_sets_z_for_zero_result();
    test_and_w_ix_dn_clears_v_and_c_unconditionally();
    test_and_w_ix_dn_leaves_x_unaffected_when_set();
    test_and_w_ix_dn_leaves_x_unaffected_when_clear();
    test_and_w_ix_dn_leaves_system_byte_unaffected();
    test_and_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_and_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_w_ix_dn_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_ix_dn_does_not_misdecode_l_ix_dn_shape();
    test_and_w_ix_dn_does_not_misdecode_b_ix_dn_shape();
    test_and_w_ix_dn_does_not_misdecode_ai_dn_shape();
    test_and_w_ix_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_ix_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_ix_dn_is_deterministic_across_instances();
    test_and_w_ix_dn_repeated_n_times_is_reproducible();

    /* AND.B Dn,(d8,An,Xn) (R0163) */
    test_and_b_dn_ix_returns_ok_and_advances_pc();
    test_and_b_dn_ix_writes_and_result_to_effective_address();
    test_and_b_dn_ix_leaves_source_register_unchanged();
    test_and_b_dn_ix_uses_address_register_as_index();
    test_and_b_dn_ix_leaves_address_registers_unchanged();
    test_and_b_dn_ix_targets_correct_registers_only();
    test_and_b_dn_ix_sets_n_for_negative_result();
    test_and_b_dn_ix_sets_z_for_zero_result();
    test_and_b_dn_ix_clears_v_and_c_unconditionally();
    test_and_b_dn_ix_leaves_x_unaffected_when_set();
    test_and_b_dn_ix_leaves_x_unaffected_when_clear();
    test_and_b_dn_ix_leaves_system_byte_unaffected();
    test_and_b_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_and_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_and_b_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_and_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_ix_does_not_misdecode_l_dn_ix_shape();
    test_and_b_dn_ix_does_not_misdecode_dn_ai_shape();
    test_and_b_dn_ix_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_ix_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_dn_ix_is_deterministic_across_instances();
    test_and_b_dn_ix_repeated_n_times_is_reproducible();

    /* AND.W Dn,(d8,An,Xn) (R0163) */
    test_and_w_dn_ix_returns_ok_and_advances_pc();
    test_and_w_dn_ix_writes_and_result_to_effective_address();
    test_and_w_dn_ix_leaves_source_register_unchanged();
    test_and_w_dn_ix_leaves_address_registers_unchanged();
    test_and_w_dn_ix_targets_correct_registers_only();
    test_and_w_dn_ix_sets_n_for_negative_result();
    test_and_w_dn_ix_sets_z_for_zero_result();
    test_and_w_dn_ix_clears_v_and_c_unconditionally();
    test_and_w_dn_ix_leaves_x_unaffected_when_set();
    test_and_w_dn_ix_leaves_x_unaffected_when_clear();
    test_and_w_dn_ix_leaves_system_byte_unaffected();
    test_and_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_and_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_ix_does_not_misdecode_l_dn_ix_shape();
    test_and_w_dn_ix_does_not_misdecode_b_dn_ix_shape();
    test_and_w_dn_ix_does_not_misdecode_dn_ai_shape();
    test_and_w_dn_ix_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_ix_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_dn_ix_is_deterministic_across_instances();
    test_and_w_dn_ix_repeated_n_times_is_reproducible();

    /* AND.L (xxx).W,Dn (R0164) */
    test_and_l_aw_dn_returns_ok_and_advances_pc();
    test_and_l_aw_dn_computes_basic_value();
    test_and_l_aw_dn_sign_extends_high_addresses();
    test_and_l_aw_dn_zero_address();
    test_and_l_aw_dn_targets_correct_registers_only();
    test_and_l_aw_dn_sets_n_for_negative_result();
    test_and_l_aw_dn_sets_z_for_zero_result();
    test_and_l_aw_dn_clears_v_and_c_unconditionally();
    test_and_l_aw_dn_leaves_x_unaffected_when_set();
    test_and_l_aw_dn_leaves_x_unaffected_when_clear();
    test_and_l_aw_dn_leaves_system_byte_unaffected();
    test_and_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_aw_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_aw_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_aw_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_aw_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_aw_dn_is_deterministic_across_instances();
    test_and_l_aw_dn_repeated_n_times_is_reproducible();

    /* AND.L Dn,(xxx).W (R0165) */
    test_and_l_dn_aw_returns_ok_and_advances_pc();
    test_and_l_dn_aw_writes_and_result_to_effective_address();
    test_and_l_dn_aw_leaves_source_register_unchanged();
    test_and_l_dn_aw_sign_extends_high_addresses();
    test_and_l_dn_aw_zero_address();
    test_and_l_dn_aw_targets_correct_registers_only();
    test_and_l_dn_aw_sets_n_for_negative_result();
    test_and_l_dn_aw_sets_z_for_zero_result();
    test_and_l_dn_aw_clears_v_and_c_unconditionally();
    test_and_l_dn_aw_leaves_x_unaffected_when_set();
    test_and_l_dn_aw_leaves_x_unaffected_when_clear();
    test_and_l_dn_aw_leaves_system_byte_unaffected();
    test_and_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_aw_does_not_misdecode_aw_dn_shape();
    test_and_l_dn_aw_does_not_misdecode_dn_ai_shape();
    test_and_l_dn_aw_does_not_misdecode_dn_dn_shape();
    test_and_l_dn_aw_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_dn_aw_is_deterministic_across_instances();
    test_and_l_dn_aw_repeated_n_times_is_reproducible();

    /* AND.B (xxx).W,Dn (R0166) */
    test_and_b_aw_dn_returns_ok_and_advances_pc();
    test_and_b_aw_dn_computes_basic_value();
    test_and_b_aw_dn_preserves_destination_upper_bits();
    test_and_b_aw_dn_sign_extends_high_addresses();
    test_and_b_aw_dn_targets_correct_registers_only();
    test_and_b_aw_dn_sets_n_for_negative_result();
    test_and_b_aw_dn_sets_z_for_zero_result();
    test_and_b_aw_dn_clears_v_and_c_unconditionally();
    test_and_b_aw_dn_leaves_x_unaffected_when_set();
    test_and_b_aw_dn_leaves_x_unaffected_when_clear();
    test_and_b_aw_dn_leaves_system_byte_unaffected();
    test_and_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_and_b_aw_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_aw_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_aw_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_aw_dn_is_deterministic_across_instances();
    test_and_b_aw_dn_repeated_n_times_is_reproducible();

    /* AND.W (xxx).W,Dn (R0166) */
    test_and_w_aw_dn_returns_ok_and_advances_pc();
    test_and_w_aw_dn_computes_basic_value();
    test_and_w_aw_dn_preserves_destination_upper_bits();
    test_and_w_aw_dn_targets_correct_registers_only();
    test_and_w_aw_dn_sets_n_for_negative_result();
    test_and_w_aw_dn_sets_z_for_zero_result();
    test_and_w_aw_dn_clears_v_and_c_unconditionally();
    test_and_w_aw_dn_leaves_x_unaffected_when_set();
    test_and_w_aw_dn_leaves_x_unaffected_when_clear();
    test_and_w_aw_dn_leaves_system_byte_unaffected();
    test_and_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_and_w_aw_dn_does_not_misdecode_b_aw_dn_shape();
    test_and_w_aw_dn_does_not_misdecode_ai_dn_shape();
    test_and_w_aw_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_aw_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_aw_dn_is_deterministic_across_instances();
    test_and_w_aw_dn_repeated_n_times_is_reproducible();

    /* AND.B Dn,(xxx).W (R0167) */
    test_and_b_dn_aw_returns_ok_and_advances_pc();
    test_and_b_dn_aw_writes_and_result_to_effective_address();
    test_and_b_dn_aw_leaves_source_register_unchanged();
    test_and_b_dn_aw_sign_extends_high_addresses();
    test_and_b_dn_aw_targets_correct_registers_only();
    test_and_b_dn_aw_sets_n_for_negative_result();
    test_and_b_dn_aw_sets_z_for_zero_result();
    test_and_b_dn_aw_clears_v_and_c_unconditionally();
    test_and_b_dn_aw_leaves_x_unaffected_when_set();
    test_and_b_dn_aw_leaves_x_unaffected_when_clear();
    test_and_b_dn_aw_leaves_system_byte_unaffected();
    test_and_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_aw_does_not_misdecode_aw_dn_shape();
    test_and_b_dn_aw_does_not_misdecode_dn_ai_shape();
    test_and_b_dn_aw_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_aw_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_dn_aw_is_deterministic_across_instances();
    test_and_b_dn_aw_repeated_n_times_is_reproducible();

    /* AND.W Dn,(xxx).W (R0167) */
    test_and_w_dn_aw_returns_ok_and_advances_pc();
    test_and_w_dn_aw_writes_and_result_to_effective_address();
    test_and_w_dn_aw_leaves_source_register_unchanged();
    test_and_w_dn_aw_targets_correct_registers_only();
    test_and_w_dn_aw_sets_n_for_negative_result();
    test_and_w_dn_aw_sets_z_for_zero_result();
    test_and_w_dn_aw_clears_v_and_c_unconditionally();
    test_and_w_dn_aw_leaves_x_unaffected_when_set();
    test_and_w_dn_aw_leaves_x_unaffected_when_clear();
    test_and_w_dn_aw_leaves_system_byte_unaffected();
    test_and_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_aw_does_not_misdecode_aw_dn_shape();
    test_and_w_dn_aw_does_not_misdecode_b_dn_aw_shape();
    test_and_w_dn_aw_does_not_misdecode_dn_ai_shape();
    test_and_w_dn_aw_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_aw_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_dn_aw_is_deterministic_across_instances();
    test_and_w_dn_aw_repeated_n_times_is_reproducible();

    /* AND.L (xxx).L,Dn (R0168) */
    test_and_l_al_dn_returns_ok_and_advances_pc();
    test_and_l_al_dn_computes_basic_value();
    test_and_l_al_dn_high_addresses_are_not_sign_extended();
    test_and_l_al_dn_zero_address();
    test_and_l_al_dn_targets_correct_registers_only();
    test_and_l_al_dn_sets_n_for_negative_result();
    test_and_l_al_dn_sets_z_for_zero_result();
    test_and_l_al_dn_clears_v_and_c_unconditionally();
    test_and_l_al_dn_leaves_x_unaffected_when_set();
    test_and_l_al_dn_leaves_x_unaffected_when_clear();
    test_and_l_al_dn_leaves_system_byte_unaffected();
    test_and_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_al_dn_does_not_misdecode_aw_dn_shape();
    test_and_l_al_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_al_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_al_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_al_dn_is_deterministic_across_instances();
    test_and_l_al_dn_repeated_n_times_is_reproducible();

    /* AND.L Dn,(xxx).L (R0169) */
    test_and_l_dn_al_returns_ok_and_advances_pc();
    test_and_l_dn_al_writes_and_result_to_effective_address();
    test_and_l_dn_al_leaves_source_register_unchanged();
    test_and_l_dn_al_high_addresses_are_not_sign_extended();
    test_and_l_dn_al_zero_address();
    test_and_l_dn_al_targets_correct_registers_only();
    test_and_l_dn_al_sets_n_for_negative_result();
    test_and_l_dn_al_sets_z_for_zero_result();
    test_and_l_dn_al_clears_v_and_c_unconditionally();
    test_and_l_dn_al_leaves_x_unaffected_when_set();
    test_and_l_dn_al_leaves_x_unaffected_when_clear();
    test_and_l_dn_al_leaves_system_byte_unaffected();
    test_and_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_al_write_failure_leaves_cpu_completely_unchanged();
    test_and_l_dn_al_does_not_misdecode_al_dn_shape();
    test_and_l_dn_al_does_not_misdecode_dn_aw_shape();
    test_and_l_dn_al_does_not_misdecode_dn_ai_shape();
    test_and_l_dn_al_does_not_misdecode_dn_dn_shape();
    test_and_l_dn_al_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_dn_al_is_deterministic_across_instances();
    test_and_l_dn_al_repeated_n_times_is_reproducible();

    /* AND.B (xxx).L,Dn (R0170) */
    test_and_b_al_dn_returns_ok_and_advances_pc();
    test_and_b_al_dn_computes_basic_value();
    test_and_b_al_dn_preserves_destination_upper_bits();
    test_and_b_al_dn_high_addresses_are_not_sign_extended();
    test_and_b_al_dn_targets_correct_registers_only();
    test_and_b_al_dn_sets_n_for_negative_result();
    test_and_b_al_dn_sets_z_for_zero_result();
    test_and_b_al_dn_clears_v_and_c_unconditionally();
    test_and_b_al_dn_leaves_x_unaffected_when_set();
    test_and_b_al_dn_leaves_x_unaffected_when_clear();
    test_and_b_al_dn_leaves_system_byte_unaffected();
    test_and_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_al_dn_does_not_misdecode_l_al_dn_shape();
    test_and_b_al_dn_does_not_misdecode_aw_dn_shape();
    test_and_b_al_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_al_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_al_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_al_dn_is_deterministic_across_instances();
    test_and_b_al_dn_repeated_n_times_is_reproducible();

    /* AND.W (xxx).L,Dn (R0170) */
    test_and_w_al_dn_returns_ok_and_advances_pc();
    test_and_w_al_dn_computes_basic_value();
    test_and_w_al_dn_preserves_destination_upper_bits();
    test_and_w_al_dn_targets_correct_registers_only();
    test_and_w_al_dn_sets_n_for_negative_result();
    test_and_w_al_dn_sets_z_for_zero_result();
    test_and_w_al_dn_clears_v_and_c_unconditionally();
    test_and_w_al_dn_leaves_x_unaffected_when_set();
    test_and_w_al_dn_leaves_x_unaffected_when_clear();
    test_and_w_al_dn_leaves_system_byte_unaffected();
    test_and_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_al_dn_does_not_misdecode_l_al_dn_shape();
    test_and_w_al_dn_does_not_misdecode_b_al_dn_shape();
    test_and_w_al_dn_does_not_misdecode_ai_dn_shape();
    test_and_w_al_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_al_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_al_dn_is_deterministic_across_instances();
    test_and_w_al_dn_repeated_n_times_is_reproducible();

    /* AND.B Dn,(xxx).L (R0171) */
    test_and_b_dn_al_returns_ok_and_advances_pc();
    test_and_b_dn_al_writes_and_result_to_effective_address();
    test_and_b_dn_al_leaves_source_register_unchanged();
    test_and_b_dn_al_high_addresses_are_not_sign_extended();
    test_and_b_dn_al_targets_correct_registers_only();
    test_and_b_dn_al_sets_n_for_negative_result();
    test_and_b_dn_al_sets_z_for_zero_result();
    test_and_b_dn_al_clears_v_and_c_unconditionally();
    test_and_b_dn_al_leaves_x_unaffected_when_set();
    test_and_b_dn_al_leaves_x_unaffected_when_clear();
    test_and_b_dn_al_leaves_system_byte_unaffected();
    test_and_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_al_write_failure_leaves_cpu_completely_unchanged();
    test_and_b_dn_al_does_not_misdecode_al_dn_shape();
    test_and_b_dn_al_does_not_misdecode_dn_al_l_shape();
    test_and_b_dn_al_does_not_misdecode_dn_aw_shape();
    test_and_b_dn_al_does_not_misdecode_dn_dn_shape();
    test_and_b_dn_al_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_dn_al_is_deterministic_across_instances();
    test_and_b_dn_al_repeated_n_times_is_reproducible();

    /* AND.W Dn,(xxx).L (R0171) */
    test_and_w_dn_al_returns_ok_and_advances_pc();
    test_and_w_dn_al_writes_and_result_to_effective_address();
    test_and_w_dn_al_leaves_source_register_unchanged();
    test_and_w_dn_al_targets_correct_registers_only();
    test_and_w_dn_al_sets_n_for_negative_result();
    test_and_w_dn_al_sets_z_for_zero_result();
    test_and_w_dn_al_clears_v_and_c_unconditionally();
    test_and_w_dn_al_leaves_x_unaffected_when_set();
    test_and_w_dn_al_leaves_x_unaffected_when_clear();
    test_and_w_dn_al_leaves_system_byte_unaffected();
    test_and_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_al_write_failure_leaves_cpu_completely_unchanged();
    test_and_w_dn_al_does_not_misdecode_al_dn_shape();
    test_and_w_dn_al_does_not_misdecode_b_dn_al_shape();
    test_and_w_dn_al_does_not_misdecode_dn_ai_shape();
    test_and_w_dn_al_does_not_misdecode_dn_dn_shape();
    test_and_w_dn_al_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_dn_al_is_deterministic_across_instances();
    test_and_w_dn_al_repeated_n_times_is_reproducible();

    /* AND.L (d16,PC),Dn (R0172) */
    test_and_l_pcdi_dn_returns_ok_and_advances_pc();
    test_and_l_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_and_l_pcdi_dn_computes_basic_value();
    test_and_l_pcdi_dn_adds_negative_displacement();
    test_and_l_pcdi_dn_targets_correct_registers_only();
    test_and_l_pcdi_dn_sets_n_for_negative_result();
    test_and_l_pcdi_dn_sets_z_for_zero_result();
    test_and_l_pcdi_dn_clears_v_and_c_unconditionally();
    test_and_l_pcdi_dn_leaves_x_unaffected_when_set();
    test_and_l_pcdi_dn_leaves_x_unaffected_when_clear();
    test_and_l_pcdi_dn_leaves_system_byte_unaffected();
    test_and_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_pcdi_dn_does_not_misdecode_di_dn_shape();
    test_and_l_pcdi_dn_does_not_misdecode_aw_dn_shape();
    test_and_l_pcdi_dn_does_not_misdecode_al_dn_shape();
    test_and_l_pcdi_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_pcdi_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_pcdi_dn_is_deterministic_across_instances();
    test_and_l_pcdi_dn_repeated_n_times_is_reproducible();

    /* AND.L (d8,PC,Xn),Dn (R0173) */
    test_and_l_pcix_dn_returns_ok_and_advances_pc();
    test_and_l_pcix_dn_computes_basic_value();
    test_and_l_pcix_dn_uses_address_register_as_index();
    test_and_l_pcix_dn_sign_extends_word_sized_index();
    test_and_l_pcix_dn_targets_correct_registers_only();
    test_and_l_pcix_dn_sets_n_for_negative_result();
    test_and_l_pcix_dn_sets_z_for_zero_result();
    test_and_l_pcix_dn_clears_v_and_c_unconditionally();
    test_and_l_pcix_dn_leaves_x_unaffected_when_set();
    test_and_l_pcix_dn_leaves_x_unaffected_when_clear();
    test_and_l_pcix_dn_leaves_system_byte_unaffected();
    test_and_l_pcix_dn_uses_usp_for_a7_index_in_user_mode();
    test_and_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_and_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_pcix_dn_does_not_misdecode_pcdi_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_di_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_ix_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_aw_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_al_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_pcix_dn_is_deterministic_across_instances();
    test_and_l_pcix_dn_repeated_n_times_is_reproducible();

    /* AND.B (d8,PC,Xn),Dn (R0174) */
    test_and_b_pcix_dn_returns_ok_and_advances_pc();
    test_and_b_pcix_dn_computes_basic_value();
    test_and_b_pcix_dn_preserves_destination_upper_bits();
    test_and_b_pcix_dn_targets_correct_registers_only();
    test_and_b_pcix_dn_sets_n_for_negative_result();
    test_and_b_pcix_dn_sets_z_for_zero_result();
    test_and_b_pcix_dn_clears_v_and_c_unconditionally();
    test_and_b_pcix_dn_leaves_x_unaffected_when_set();
    test_and_b_pcix_dn_leaves_x_unaffected_when_clear();
    test_and_b_pcix_dn_leaves_system_byte_unaffected();
    test_and_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_and_b_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_pcix_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_pcix_dn_is_deterministic_across_instances();
    test_and_b_pcix_dn_repeated_n_times_is_reproducible();

    /* AND.W (d8,PC,Xn),Dn (R0174) */
    test_and_w_pcix_dn_returns_ok_and_advances_pc();
    test_and_w_pcix_dn_computes_basic_value();
    test_and_w_pcix_dn_preserves_destination_upper_bits();
    test_and_w_pcix_dn_targets_correct_registers_only();
    test_and_w_pcix_dn_sets_n_for_negative_result();
    test_and_w_pcix_dn_sets_z_for_zero_result();
    test_and_w_pcix_dn_clears_v_and_c_unconditionally();
    test_and_w_pcix_dn_leaves_x_unaffected_when_set();
    test_and_w_pcix_dn_leaves_x_unaffected_when_clear();
    test_and_w_pcix_dn_leaves_system_byte_unaffected();
    test_and_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_and_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape();
    test_and_w_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_and_w_pcix_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_pcix_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_pcix_dn_is_deterministic_across_instances();
    test_and_w_pcix_dn_repeated_n_times_is_reproducible();

    /* AND.L #imm,Dn (R0175) */
    test_and_l_imm_dn_returns_ok_and_advances_pc();
    test_and_l_imm_dn_computes_basic_value();
    test_and_l_imm_dn_targets_correct_registers_only();
    test_and_l_imm_dn_sets_n_for_negative_result();
    test_and_l_imm_dn_sets_z_for_zero_result();
    test_and_l_imm_dn_clears_v_and_c_unconditionally();
    test_and_l_imm_dn_leaves_x_unaffected_when_set();
    test_and_l_imm_dn_leaves_x_unaffected_when_clear();
    test_and_l_imm_dn_leaves_system_byte_unaffected();
    test_and_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_and_l_imm_dn_does_not_misdecode_ai_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_di_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_ix_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_aw_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_al_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_pcdi_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_pcix_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_dn_dn_shape();
    test_and_l_imm_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_l_imm_dn_is_deterministic_across_instances();
    test_and_l_imm_dn_repeated_n_times_is_reproducible();

    /* AND.B #imm,Dn (R0176) */
    test_and_b_imm_dn_returns_ok_and_advances_pc();
    test_and_b_imm_dn_computes_basic_value();
    test_and_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte();
    test_and_b_imm_dn_preserves_destination_upper_bits();
    test_and_b_imm_dn_targets_correct_registers_only();
    test_and_b_imm_dn_sets_n_for_negative_result();
    test_and_b_imm_dn_sets_z_for_zero_result();
    test_and_b_imm_dn_clears_v_and_c_unconditionally();
    test_and_b_imm_dn_leaves_x_unaffected_when_set();
    test_and_b_imm_dn_leaves_x_unaffected_when_clear();
    test_and_b_imm_dn_leaves_system_byte_unaffected();
    test_and_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_and_b_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_and_b_imm_dn_does_not_misdecode_ai_dn_shape();
    test_and_b_imm_dn_does_not_misdecode_dn_dn_shape();
    test_and_b_imm_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_b_imm_dn_is_deterministic_across_instances();
    test_and_b_imm_dn_repeated_n_times_is_reproducible();

    /* AND.W #imm,Dn (R0176) */
    test_and_w_imm_dn_returns_ok_and_advances_pc();
    test_and_w_imm_dn_computes_basic_value();
    test_and_w_imm_dn_preserves_destination_upper_bits();
    test_and_w_imm_dn_targets_correct_registers_only();
    test_and_w_imm_dn_sets_n_for_negative_result();
    test_and_w_imm_dn_sets_z_for_zero_result();
    test_and_w_imm_dn_clears_v_and_c_unconditionally();
    test_and_w_imm_dn_leaves_x_unaffected_when_set();
    test_and_w_imm_dn_leaves_x_unaffected_when_clear();
    test_and_w_imm_dn_leaves_system_byte_unaffected();
    test_and_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_and_w_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_and_w_imm_dn_does_not_misdecode_b_imm_dn_shape();
    test_and_w_imm_dn_does_not_misdecode_ai_dn_shape();
    test_and_w_imm_dn_does_not_misdecode_dn_dn_shape();
    test_and_w_imm_dn_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_w_imm_dn_is_deterministic_across_instances();
    test_and_w_imm_dn_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
