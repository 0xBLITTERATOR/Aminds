/*
 * test_cpu_move.c
 *
 * Host-Side Automated Validation for the MOVE Dn,Dn mnemonic family:
 * R0008 (CPU Register-To-Register Move, MOVE.L Dn,Dn) and R0009 (CPU
 * Move Byte/Word, MOVE.B/W Dn,Dn) both contribute test functions to
 * this single file - one file per mnemonic, not per opcode, matching
 * the precedent test_cpu_ext.c set for EXT.W/EXT.L (R0007). This is a
 * planned, Gate-0-anticipated ADDITION of R0009's own opcodes to this
 * mnemonic's continuation file, not a correction of an outdated
 * assumption - a different category from R0007's mid-file update to
 * test_cpu_swap.c. See
 * releases/R0009_CPU_Move_Byte_Word/R0009_CPU_Move_Byte_Word.md,
 * Section 9. Same tiny dependency-free [PASS]/[FAIL] style as
 * test_cpu_ext.c. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * R0025 note: MOVE.L (An),Dn also contributes test functions to this
 * file - the CPU Architecture milestone's first memory-addressing-
 * mode instruction, still the MOVE mnemonic, still Dn-direct on the
 * destination side, so it belongs in this same "one file per
 * mnemonic" continuation rather than a new file. See
 * releases/R0025_CPU_Move_Address_Register_Indirect/specs/move_ai_semantics.md.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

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

/* MOVEA.L D0,A0 shape (0x2040): destination mode = 001 (An direct)
 * instead of 000 (Dn direct). Real MC68000 hardware treats this as
 * MOVEA, not MOVE - MOVEA affects NO condition codes, the opposite of
 * MOVE's behavior. Must not be misdecoded as this Release's
 * Dn,Dn-only MOVE.L. */
#define OPCODE_MOVEA_L_D0_A0 ((uint16_t)0x2040u)

/* MOVEA.W D0,A0 shape (0x3040): destination mode 001 with the .W size
 * field. Like .L above, this IS a legitimate different instruction
 * (MOVEA.W, no CCR effect) - R0009. */
#define OPCODE_MOVEA_W_D0_A0 ((uint16_t)0x3040u)

/* Destination-mode-001 with the .B size field (0x1040): unlike .W/.L,
 * there is NO MOVEA.B on real MC68000 hardware - address registers
 * cannot hold byte quantities. This is a RESERVED/ILLEGAL opcode
 * pattern (would trap as Illegal Instruction on real silicon), not a
 * valid different instruction - a distinct fact from the .W/.L
 * MOVEA adjacency, per
 * releases/R0009_CPU_Move_Byte_Word/specs/move_semantics_bw.md. Both
 * still correctly fall through to AM_ERROR_OPCODE_NOT_IMPLEMENTED
 * here, for different underlying reasons. */
#define OPCODE_MOVE_B_RESERVED_D0_A0 ((uint16_t)0x1040u)

/* MOVE.L An,Dn shape (source mode 001, "Address Register Direct",
 * instead of 010, "Address Register Indirect"): 0x2008 (dst=D0,
 * src=A0). A different, legal, but NOT YET IMPLEMENTED addressing
 * mode - must not be misdecoded as (An),Dn's own indirect fetch. */
#define OPCODE_MOVE_L_AN_DIRECT_SHAPE ((uint16_t)0x2008u)

/* MOVE.L (An),(An) shape (source mode 010 instead of 000, on top of
 * this Release's own destination mode 010): 0x2090 (dst=A0 indirect,
 * src=A0 indirect). A different, legal, but NOT YET IMPLEMENTED
 * memory-to-memory addressing combination - must not be misdecoded as
 * Dn,(An)'s own register-to-memory store. */
#define OPCODE_MOVE_L_AI_AI_SHAPE ((uint16_t)0x2090u)

/* MOVE.B/W An,Dn shape (source mode 001 instead of 010), the byte/word
 * siblings of OPCODE_MOVE_L_AN_DIRECT_SHAPE above: 0x1008 (byte,
 * dst=D0, src=A0), 0x3008 (word, dst=D0, src=A0). Different, legal,
 * but NOT YET IMPLEMENTED addressing modes at these sizes - must not
 * be misdecoded as (An),Dn's own indirect fetch. */
#define OPCODE_MOVE_B_AN_DIRECT_SHAPE ((uint16_t)0x1008u)
#define OPCODE_MOVE_W_AN_DIRECT_SHAPE ((uint16_t)0x3008u)

/* MOVE.B/W (An),(An) shape (source mode 010 instead of 000, on top of
 * destination mode 010), the byte/word siblings of
 * OPCODE_MOVE_L_AI_AI_SHAPE above: 0x1090 (byte), 0x3090 (word). A
 * different, legal, but NOT YET IMPLEMENTED memory-to-memory
 * addressing combination at these sizes - must not be misdecoded as
 * Dn,(An)'s own register-to-memory store. */
#define OPCODE_MOVE_B_AI_AI_SHAPE ((uint16_t)0x1090u)
#define OPCODE_MOVE_W_AI_AI_SHAPE ((uint16_t)0x3090u)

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

static uint16_t move_opcode(uint16_t match, unsigned dst, unsigned src)
{
    return (uint16_t)(match | (dst << 9) | src);
}

static uint16_t move_l_opcode(unsigned dst, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH, dst, src);
}

static uint16_t move_b_opcode(unsigned dst, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_DN_MATCH, dst, src);
}

static uint16_t move_w_opcode(unsigned dst, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_DN_MATCH, dst, src);
}

static uint16_t move_l_ai_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH, dst, src_an);
}

static uint16_t move_l_dn_ai_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH, dst_an, src);
}

static uint16_t move_b_ai_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_AI_DN_MATCH, dst, src_an);
}

static uint16_t move_w_ai_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH, dst, src_an);
}

static uint16_t move_b_dn_ai_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_AI_MATCH, dst_an, src);
}

static uint16_t move_w_dn_ai_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_AI_MATCH, dst_an, src);
}

static uint16_t move_l_pi_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_PI_DN_MATCH, dst, src_an);
}

static uint16_t move_l_dn_pi_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_PI_MATCH, dst_an, src);
}

static uint16_t move_b_pi_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_PI_DN_MATCH, dst, src_an);
}

static uint16_t move_w_pi_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_PI_DN_MATCH, dst, src_an);
}

static uint16_t move_b_dn_pi_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_PI_MATCH, dst_an, src);
}

static uint16_t move_w_dn_pi_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_PI_MATCH, dst_an, src);
}

static uint16_t move_l_pd_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_PD_DN_MATCH, dst, src_an);
}

static uint16_t move_l_dn_pd_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_PD_MATCH, dst_an, src);
}

static uint16_t move_b_pd_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_PD_DN_MATCH, dst, src_an);
}

static uint16_t move_w_pd_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_PD_DN_MATCH, dst, src_an);
}

static uint16_t move_b_dn_pd_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_PD_MATCH, dst_an, src);
}

static uint16_t move_w_dn_pd_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_PD_MATCH, dst_an, src);
}

static uint16_t move_l_di_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DI_DN_MATCH, dst, src_an);
}

static uint16_t move_l_dn_di_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_DI_MATCH, dst_an, src);
}

static uint16_t move_b_di_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DI_DN_MATCH, dst, src_an);
}

static uint16_t move_w_di_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DI_DN_MATCH, dst, src_an);
}

static uint16_t move_b_dn_di_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_DI_MATCH, dst_an, src);
}

static uint16_t move_w_dn_di_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_DI_MATCH, dst_an, src);
}

static uint16_t move_l_ix_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_IX_DN_MATCH, dst, src_an);
}

static uint16_t ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

static uint16_t move_l_dn_ix_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_IX_MATCH, dst_an, src);
}

static uint16_t move_b_ix_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_IX_DN_MATCH, dst, src_an);
}

static uint16_t move_w_ix_opcode(unsigned dst, unsigned src_an)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_IX_DN_MATCH, dst, src_an);
}

static uint16_t move_b_dn_ix_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_IX_MATCH, dst_an, src);
}

static uint16_t move_w_dn_ix_opcode(unsigned dst_an, unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_IX_MATCH, dst_an, src);
}

static uint16_t move_l_aw_opcode(unsigned dst)
{
    /* no source-register field at all - the low 3 bits are fixed at 000 (the abs.W selector) */
    return move_opcode(AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH, dst, 0);
}

static uint16_t move_l_dn_aw_opcode(unsigned src)
{
    /* no destination-register field at all - bits 11-9 are fixed at 000 (the abs.W selector) */
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_AW_MATCH, 0, src);
}

static uint16_t move_b_aw_opcode(unsigned dst)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_AW_DN_MATCH, dst, 0);
}

static uint16_t move_w_aw_opcode(unsigned dst)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_AW_DN_MATCH, dst, 0);
}

static uint16_t move_b_dn_aw_opcode(unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_AW_MATCH, 0, src);
}

static uint16_t move_w_dn_aw_opcode(unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_AW_MATCH, 0, src);
}

static uint16_t move_l_al_opcode(unsigned dst)
{
    /* no source-register field at all - the low 3 bits are fixed at 001 (the abs.L selector) */
    return move_opcode(AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH, dst, 0);
}

static uint16_t move_l_dn_al_opcode(unsigned src)
{
    /* no destination-register field at all - bits 11-9 are fixed at 001 (the abs.L selector) */
    return move_opcode(AM_CPU_OPCODE_MOVE_L_DN_AL_MATCH, 0, src);
}

static uint16_t move_b_al_opcode(unsigned dst)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_AL_DN_MATCH, dst, 0);
}

static uint16_t move_w_al_opcode(unsigned dst)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_AL_DN_MATCH, dst, 0);
}

static uint16_t move_b_dn_al_opcode(unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_DN_AL_MATCH, 0, src);
}

static uint16_t move_w_dn_al_opcode(unsigned src)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_DN_AL_MATCH, 0, src);
}

static uint16_t move_l_pcdi_opcode(unsigned dst)
{
    /* no source-register field at all - the low 3 bits are fixed at 010 (the PC-relative-displacement selector) */
    return move_opcode(AM_CPU_OPCODE_MOVE_L_PCDI_DN_MATCH, dst, 0);
}

static uint16_t move_b_pcdi_opcode(unsigned dst)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH, dst, 0);
}

static uint16_t move_w_pcdi_opcode(unsigned dst)
{
    return move_opcode(AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH, dst, 0);
}

static uint16_t move_l_pcix_opcode(unsigned dst)
{
    /* no source-register field at all - the low 3 bits are fixed at 011 (the PC-relative-indexed selector) */
    return move_opcode(AM_CPU_OPCODE_MOVE_L_PCIX_DN_MATCH, dst, 0);
}

static void test_move_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_move_copies_source_value_to_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_copies_source_value_to_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, move_l_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x12345678u, "D1 receives D0's value");
}

static void test_move_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, move_l_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (source) is unchanged - this is a copy, not a move-and-clear");
}

static void test_move_sets_n_for_negative_source_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sets_n_for_negative_source_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, move_l_opcode(1, 0));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the copied value is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero value");
}

static void test_move_sets_z_for_zero_source_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sets_z_for_zero_source_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, move_l_opcode(1, 0));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the copied value is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero value");
}

static void test_move_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, move_l_opcode(1, 0));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_move_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, move_l_opcode(1, 0));
    cpu.pc = 0x00000070u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, move_l_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, move_l_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L");
}

static void test_move_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, move_l_opcode(7, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0xAAAAAAAAu;
    cpu.d[7] = 0x11111111u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0xAAAAAAAAu,
          "dst=7,src=0: D7 receives D0's value (fields not shifted/masked incorrectly)");
}

static void test_move_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, move_l_opcode(0, 7));
    cpu.pc = 0x000000B0u;
    cpu.d[7] = 0x55555555u;
    cpu.d[0] = 0x22222222u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x55555555u,
          "dst=0,src=7: D0 receives D7's value (mirrored endpoint, no bit-mixing either direction)");
}

static void test_move_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, move_l_opcode(2, 5));
    cpu.pc = 0x000000C0u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0005u, "D2 receives D5's poisoned value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_same_register_source_and_destination_is_legal_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_same_register_source_and_destination_is_legal_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, move_l_opcode(3, 3)); /* MOVE.L D3,D3 */
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0x9ABCDEF0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x9ABCDEF0u, "the value is unchanged by the self-copy");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "flags are still correctly computed from the value (N set)");
    CHECK(cpu.pc == 0x000000D2u, "pc still advances by exactly 2");
}

static void test_move_does_not_misdecode_movea_destination_mode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_does_not_misdecode_movea_destination_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x000000E0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, "
          "not misdecoded as MOVE.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000F0u, move_l_opcode(4, 2));
    am_memory_write16(&memory_b, 0x000000F0u, move_l_opcode(4, 2));
    cpu_a.pc = 0x000000F0u;
    cpu_b.pc = 0x000000F0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000100u + 8u, "pc advances by exactly 2*N after N MOVE.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.L sequence twice is reproducible");
}

/* ===================== MOVE.B (R0009) ===================== */

static void test_move_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, move_b_opcode(1, 0));
    cpu.pc = 0x00000110u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000112u, "pc advances by exactly 2");
}

static void test_move_b_copies_low_byte_to_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_copies_low_byte_to_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, move_b_opcode(1, 0));
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x000000ABu, "D1's low byte receives D0's low byte");
}

static void test_move_b_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, move_b_opcode(1, 0));
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (source) is completely unchanged");
}

static void test_move_b_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, move_b_opcode(1, 0));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0xFFFFFF01u; /* upper 24 bits "look negative", low byte is a small positive value */
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u,
          "only the source's low byte (0x01) is copied - its stale upper bits never leak in");
}

static void test_move_b_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, move_b_opcode(1, 0));
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x000000CDu;
    cpu.d[1] = 0xBEEFBE00u; /* distinctive poison in the upper 24 bits */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBECDu,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_move_b_n_reflects_byte_not_full_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_n_reflects_byte_not_full_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, move_b_opcode(1, 0));
    cpu.pc = 0x00000160u;
    cpu.d[0] = 0x00000080u; /* low byte negative (bit 7 set); rest is 0 ("positive-looking") */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "N is set from the byte's own sign bit, even though the full register looked positive");
}

static void test_move_b_n_clear_despite_negative_looking_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_n_clear_despite_negative_looking_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, move_b_opcode(1, 0));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 0xFFFFFF7Fu; /* low byte positive (bit 7 clear); rest of register "looks negative" */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) == 0u,
          "N is clear from the byte's own sign bit, even though the full register looked negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_sets_z_for_zero_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_sets_z_for_zero_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, move_b_opcode(1, 0));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0xFFFFFF00u; /* low byte zero; rest of register non-zero (must not affect Z) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "Z is set from the byte's own zero-ness, not the full register");
}

static void test_move_b_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, move_b_opcode(1, 0));
    cpu.pc = 0x00000190u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_move_b_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_b_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, move_b_opcode(1, 0));
    cpu.pc = 0x000001A0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_b_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, move_b_opcode(1, 0));
    cpu.pc = 0x000001B0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, move_b_opcode(1, 0));
    cpu.pc = 0x000001C0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B");
}

static void test_move_b_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, move_b_opcode(7, 0));
    cpu.pc = 0x000001D0u;
    cpu.d[0] = 0x000000AAu;
    cpu.d[7] = 0x00000011u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x000000AAu, "dst=7,src=0: D7's low byte receives D0's low byte");
}

static void test_move_b_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, move_b_opcode(0, 7));
    cpu.pc = 0x000001E0u;
    cpu.d[7] = 0x00000055u;
    cpu.d[0] = 0x00000022u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000055u, "dst=0,src=7: D0's low byte receives D7's low byte");
}

static void test_move_b_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, move_b_opcode(2, 5));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0005u,
          "D2's low byte receives D5's low byte (0x05); upper 24 bits preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_same_register_source_and_destination_is_legal_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_same_register_source_and_destination_is_legal_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, move_b_opcode(3, 3)); /* MOVE.B D3,D3 */
    cpu.pc = 0x00000200u;
    cpu.d[3] = 0x9ABCDE80u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.B D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x9ABCDE80u, "the value is unchanged by the self-copy");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "flags are still correctly computed from the byte (N set)");
    CHECK(cpu.pc == 0x00000202u, "pc still advances by exactly 2");
}

static void test_move_b_does_not_misdecode_reserved_destination_mode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_does_not_misdecode_reserved_destination_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000210u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a reserved/illegal opcode pattern (byte size, destination mode 001 - no MOVEA.B exists) "
          "is rejected, not misdecoded as MOVE.B Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000220u, move_b_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000220u, move_b_opcode(4, 2));
    cpu_a.pc = 0x00000220u;
    cpu_b.pc = 0x00000220u;
    cpu_a.d[2] = 0x1357u;
    cpu_b.d[2] = 0x1357u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_b_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000230u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000230u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000230u;
    cpu_b.pc = 0x00000230u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000230u + 8u, "pc advances by exactly 2*N after N MOVE.B instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.B sequence twice is reproducible");
}

/* ===================== MOVE.W (R0009) ===================== */

static void test_move_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, move_w_opcode(1, 0));
    cpu.pc = 0x00000240u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000242u, "pc advances by exactly 2");
}

static void test_move_w_copies_low_word_to_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_copies_low_word_to_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, move_w_opcode(1, 0));
    cpu.pc = 0x00000250u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000ABCDu, "D1's low word receives D0's low word");
}

static void test_move_w_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, move_w_opcode(1, 0));
    cpu.pc = 0x00000260u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (source) is completely unchanged");
}

static void test_move_w_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, move_w_opcode(1, 0));
    cpu.pc = 0x00000270u;
    cpu.d[0] = 0xFFFF0001u; /* upper 16 bits "look negative", low word is a small positive value */
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u,
          "only the source's low word (0x0001) is copied - its stale upper bits never leak in");
}

static void test_move_w_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, move_w_opcode(1, 0));
    cpu.pc = 0x00000280u;
    cpu.d[0] = 0x0000CDEFu;
    cpu.d[1] = 0xBEEF0000u; /* distinctive poison in the upper 16 bits */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFCDEFu,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_move_w_n_reflects_word_not_full_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_n_reflects_word_not_full_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, move_w_opcode(1, 0));
    cpu.pc = 0x00000290u;
    cpu.d[0] = 0x00008000u; /* low word negative (bit 15 set); rest is 0 ("positive-looking") */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "N is set from the word's own sign bit, even though the full register looked positive");
}

static void test_move_w_n_clear_despite_negative_looking_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_n_clear_despite_negative_looking_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, move_w_opcode(1, 0));
    cpu.pc = 0x000002A0u;
    cpu.d[0] = 0xFFFF7FFFu; /* low word positive (bit 15 clear); rest "looks negative" */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) == 0u,
          "N is clear from the word's own sign bit, even though the full register looked negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_sets_z_for_zero_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_sets_z_for_zero_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, move_w_opcode(1, 0));
    cpu.pc = 0x000002B0u;
    cpu.d[0] = 0xFFFF0000u; /* low word zero; rest of register non-zero (must not affect Z) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "Z is set from the word's own zero-ness, not the full register");
}

static void test_move_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, move_w_opcode(1, 0));
    cpu.pc = 0x000002C0u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_move_w_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_w_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, move_w_opcode(1, 0));
    cpu.pc = 0x000002D0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_w_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, move_w_opcode(1, 0));
    cpu.pc = 0x000002E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, move_w_opcode(1, 0));
    cpu.pc = 0x000002F0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W");
}

static void test_move_w_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, move_w_opcode(7, 0));
    cpu.pc = 0x00000300u;
    cpu.d[0] = 0x0000AAAAu;
    cpu.d[7] = 0x00001111u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x0000AAAAu, "dst=7,src=0: D7's low word receives D0's low word");
}

static void test_move_w_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, move_w_opcode(0, 7));
    cpu.pc = 0x00000310u;
    cpu.d[7] = 0x00005555u;
    cpu.d[0] = 0x00002222u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00005555u, "dst=0,src=7: D0's low word receives D7's low word");
}

static void test_move_w_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, move_w_opcode(2, 5));
    cpu.pc = 0x00000320u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0005u,
          "D2's low word receives D5's low word (0x0005); upper bits preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_same_register_source_and_destination_is_legal_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_same_register_source_and_destination_is_legal_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, move_w_opcode(3, 3)); /* MOVE.W D3,D3 */
    cpu.pc = 0x00000330u;
    cpu.d[3] = 0x9ABC8000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.W D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x9ABC8000u, "the value is unchanged by the self-copy");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "flags are still correctly computed from the word (N set)");
    CHECK(cpu.pc == 0x00000332u, "pc still advances by exactly 2");
}

static void test_move_w_does_not_misdecode_movea_destination_mode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_does_not_misdecode_movea_destination_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000340u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, legitimate MOVEA.W) is rejected, "
          "not misdecoded as MOVE.W Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000350u, move_w_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000350u, move_w_opcode(4, 2));
    cpu_a.pc = 0x00000350u;
    cpu_b.pc = 0x00000350u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000360u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000360u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000360u;
    cpu_b.pc = 0x00000360u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000360u + 8u, "pc advances by exactly 2*N after N MOVE.W instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.W sequence twice is reproducible");
}

/* ===================== Cross-size (R0009) ===================== */

static void test_move_size_field_discriminates_b_w_l(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_size_field_discriminates_b_w_l\n");

    /* Same seed value, dispatched via .B's real opcode: only the low
     * byte of the destination should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, move_b_opcode(1, 0));
    cpu.pc = 0x00000370u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x00000078u,
          ".B dispatches to handle_move_b_dn_dn: only the low byte changes");

    /* .W's real opcode: only the low word should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, move_w_opcode(1, 0));
    cpu.pc = 0x00000380u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x00005678u,
          ".W dispatches to handle_move_w_dn_dn: only the low word changes");

    /* .L's real opcode: the entire register should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000390u, move_l_opcode(1, 0));
    cpu.pc = 0x00000390u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345678u,
          ".L dispatches to handle_move_l_dn_dn: the entire register changes - "
          "the three sibling 0xF1F8-shaped masks never cross-dispatch");
}

/* ===================== MOVE.L (An),Dn (R0025) ===================== */

static void test_move_l_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_l_ai_fetches_value_from_memory_at_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_fetches_value_from_memory_at_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x12345678u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x12345678u, "D1 receives the 32-bit value stored at the address held in A0");
}

static void test_move_l_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x12345678u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on the register, unlike postincrement/predecrement's own future forms");
}

static void test_move_l_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (An),Dn");
}

static void test_move_l_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(5, 2)); /* dst=D5, src=A2 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write32(&memory, 0x00000100u, 0xCAFEF00Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xABCD1234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xABCD1234u,
          "MOVE.L (A7),D0 in user mode fetches from the address held in usp, "
          "resolved via read_address_register - A7 is not a physical cpu->a[] entry");
}

static void test_move_l_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x11223344u,
          "MOVE.L (A7),D0 in supervisor mode fetches from the address held in ssp instead");
}

static void test_move_l_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* address+4 = 1026 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated before the failed read");
}

static void test_move_l_ai_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_ai_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as (An),Dn's own "
          "mode-010 indirect fetch - MOVE.L An,Dn is a distinct, not-yet-implemented addressing mode");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_ai_opcode(3, 2));
    am_memory_write16(&memory_b, 0x00000010u, move_l_ai_opcode(3, 2));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    am_memory_write32(&memory_a, 0x00000100u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000100u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (An),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_l_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    am_memory_write32(&memory_a, 0x00000100u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000100u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_ai_opcode((unsigned)i, 0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.L (An),Dn instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au
              && cpu_a.d[2] == 0x0000002Au && cpu_a.d[3] == 0x0000002Au,
          "all four destination registers received the same fetched value from A0's own address");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.L (An),Dn sequence twice is reproducible");
}

/* ===================== MOVE.L Dn,(An) (R0026) ===================== */

static void test_move_l_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,(A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_l_dn_ai_stores_value_to_memory_at_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ai_stores_value_to_memory_at_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x12345678u, "the 32-bit value from D0 is stored at the address held in A1");
}

static void test_move_l_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_l_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u,
          "A1 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect, the same fact R0025's own read side established");
}

static void test_move_l_dn_ai_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative moved value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved value");
}

static void test_move_l_dn_ai_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved value");
}

static void test_move_l_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,(An)");
}

static void test_move_l_dn_ai_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ai_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xDEAD0003u, "the value stored is D3's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0xABCD1234u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCD1234u,
          "MOVE.L D0,(A7) in user mode stores at the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unchanged - no side effect on A7 either");
}

static void test_move_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x11223344u, "MOVE.L D0,(A7) in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* address+4 = 1026 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write32 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_l_dn_ai_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "Dn,(An)'s own destination-mode-010 store - reusing R0008's own regression constant "
          "from this Release's own side too");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AI_AI_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-010 opcode (a not-yet-implemented memory-to-memory form) is "
          "rejected, not misdecoded as Dn,(An)'s own register-to-memory store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_ai_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_ai_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,(An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    static const uint32_t addresses[4] = { 0x00000100u, 0x00000104u, 0x00000108u, 0x0000010Cu };
    static const uint32_t values[4] = { 0x00000011u, 0x00000022u, 0x00000033u, 0x00000044u };

    printf("test_move_l_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.a[i] = addresses[i];
        cpu_b.a[i] = addresses[i];
        cpu_a.d[i] = values[i];
        cpu_b.d[i] = values[i];
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_ai_opcode((unsigned)i, (unsigned)i); /* MOVE.L Di,(Ai) */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.L Dn,(An) instructions");
    for (i = 0; i < 4; i++) {
        uint32_t stored = 0;
        am_memory_read32(&memory_a, addresses[i], &stored);
        CHECK(stored == values[i], "each of the four addresses received its own Di's own value");
    }
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "repeating the same 4-instruction MOVE.L Dn,(An) sequence twice is reproducible");
}

/* ===================== MOVE.B (An),Dn (R0027) ===================== */

static void test_move_b_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_b_ai_dn_fetches_byte_from_memory_at_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_fetches_byte_from_memory_at_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x7Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0000007Bu, "D1's low byte receives the byte fetched from Memory");
}

static void test_move_b_ai_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCDEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCDE11u, "only D1's low byte changes; bits 31-8 survive untouched");
}

static void test_move_b_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_move_b_ai_dn_n_reflects_byte_not_full_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_n_reflects_byte_not_full_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u; /* destination's own upper bits are NOT negative-looking */
    am_memory_write8(&memory, 0x00000100u, 0x80u); /* fetched byte alone is negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set from the fetched byte's own sign bit (0x80)");
}

static void test_move_b_ai_dn_sets_z_for_zero_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_sets_z_for_zero_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCDEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched byte");
}

static void test_move_b_ai_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_ai_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_ai_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_ai_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_ai_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (An),Dn");
}

static void test_move_b_ai_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000100u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write8(&memory, 0x00000100u, 0x42u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0042u, "D2's low byte receives the fetched byte; upper 24 bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000100u, "A3 itself (the address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 0x0000005Au,
          "MOVE.B (A7),D0 in user mode fetches from the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unchanged");
}

static void test_move_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write8(&memory, 0x00000200u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 0x00000066u,
          "MOVE.B (A7),D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* == AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated before the failed read");
}

static void test_move_b_ai_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_ai_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as (An),Dn's own "
          "mode-010 indirect fetch - MOVE.B An,Dn is a distinct, not-yet-implemented addressing mode");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_ai_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_ai_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write8(&memory_a, 0x00000100u, 0x99u);
    am_memory_write8(&memory_b, 0x00000100u, 0x99u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (An),Dn with identical starting state are byte-for-byte identical");
}

static void test_move_b_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0x77u);
    am_memory_write8(&memory_b, 0x00000100u, 0x77u);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_ai_opcode((unsigned)i, 0); /* MOVE.B (A0),Di */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.B (An),Dn instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0x77u && (cpu_a.d[1] & 0xFFu) == 0x77u
              && (cpu_a.d[2] & 0xFFu) == 0x77u && (cpu_a.d[3] & 0xFFu) == 0x77u,
          "all four destination registers received the same fetched byte from A0's own address");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.B (An),Dn sequence twice is reproducible");
}

/* ===================== MOVE.W (An),Dn (R0027) ===================== */

static void test_move_w_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_w_ai_dn_fetches_word_from_memory_at_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_fetches_word_from_memory_at_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7BCDu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x00007BCDu, "D1's low word receives the word fetched from Memory");
}

static void test_move_w_ai_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABC1122u, "only D1's low word changes; bits 31-16 survive untouched");
}

static void test_move_w_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_move_w_ai_dn_n_reflects_word_not_full_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_n_reflects_word_not_full_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u; /* destination's own upper bits are NOT negative-looking */
    am_memory_write16(&memory, 0x00000100u, 0x8000u); /* fetched word alone is negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set from the fetched word's own sign bit (0x8000)");
}

static void test_move_w_ai_dn_sets_z_for_zero_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_sets_z_for_zero_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched word");
}

static void test_move_w_ai_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_ai_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_ai_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_ai_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_ai_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (An),Dn");
}

static void test_move_w_ai_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000100u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write16(&memory, 0x00000100u, 0x4243u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD4243u, "D2's low word receives the fetched word; upper 16 bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000100u, "A3 itself (the address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00005A5Au,
          "MOVE.W (A7),D0 in user mode fetches from the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unchanged");
}

static void test_move_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write16(&memory, 0x00000200u, 0x6666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00006666u,
          "MOVE.W (A7),D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FFu; /* address+2 = 1025 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated before the failed read");
}

static void test_move_w_ai_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_ai_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_W_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as (An),Dn's own "
          "mode-010 indirect fetch - MOVE.W An,Dn is a distinct, not-yet-implemented addressing mode");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_ai_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_ai_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write16(&memory_a, 0x00000100u, 0x9999u);
    am_memory_write16(&memory_b, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (An),Dn with identical starting state are byte-for-byte identical");
}

static void test_move_w_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0x7777u);
    am_memory_write16(&memory_b, 0x00000100u, 0x7777u);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_ai_opcode((unsigned)i, 0); /* MOVE.W (A0),Di */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.W (An),Dn instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0x7777u && (cpu_a.d[1] & 0xFFFFu) == 0x7777u
              && (cpu_a.d[2] & 0xFFFFu) == 0x7777u && (cpu_a.d[3] & 0xFFFFu) == 0x7777u,
          "all four destination registers received the same fetched word from A0's own address");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.W (An),Dn sequence twice is reproducible");
}

/* ===================== MOVE.B Dn,(An) (R0028) ===================== */

static void test_move_b_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,(A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_b_dn_ai_stores_byte_to_memory_at_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ai_stores_byte_to_memory_at_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x123456ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu, "D0's own low byte is stored at the address held in A1");
}

static void test_move_b_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x123456ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x123456ABu, "D0 (the source) is unchanged");
}

static void test_move_b_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x123456ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 (the address register) is completely unchanged");
}

static void test_move_b_dn_ai_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte (0x80)");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_dn_ai_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x9ABCDE00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x000000FFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,(An)");
}

static void test_move_b_dn_ai_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ai_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x03u, "the byte stored is D3's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu,
          "MOVE.B D0,(A7) in user mode stores at the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unchanged");
}

static void test_move_b_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x00000044u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x44u, "MOVE.B D0,(A7) in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* == AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write8 checks bounds before "
          "writing, so the failed write left no trace");
}

static void test_move_b_dn_ai_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a destination-mode-001 opcode is rejected, not misdecoded as Dn,(An)'s own "
          "destination-mode-010 store - reusing R0009's own reserved-shape regression constant");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_AI_AI_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-010 opcode (a not-yet-implemented memory-to-memory form) is "
          "rejected, not misdecoded as Dn,(An)'s own register-to-memory store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_ai_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_ai_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x000000DFu;
    cpu_b.d[3] = 0x000000DFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,(An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    static const uint32_t addresses[4] = { 0x00000100u, 0x00000101u, 0x00000102u, 0x00000103u };
    static const uint8_t values[4] = { 0x11u, 0x22u, 0x33u, 0x44u };

    printf("test_move_b_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.a[i] = addresses[i];
        cpu_b.a[i] = addresses[i];
        cpu_a.d[i] = values[i];
        cpu_b.d[i] = values[i];
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_ai_opcode((unsigned)i, (unsigned)i); /* MOVE.B Di,(Ai) */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.B Dn,(An) instructions");
    for (i = 0; i < 4; i++) {
        uint8_t stored = 0;
        am_memory_read8(&memory_a, addresses[i], &stored);
        CHECK(stored == values[i], "each of the four addresses received its own Di's own low byte");
    }
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "repeating the same 4-instruction MOVE.B Dn,(An) sequence twice is reproducible");
}

/* ===================== MOVE.W Dn,(An) (R0028) ===================== */

static void test_move_w_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,(A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_w_dn_ai_stores_word_to_memory_at_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ai_stores_word_to_memory_at_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x1234ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCDu, "D0's own low word is stored at the address held in A1");
}

static void test_move_w_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x1234ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x1234ABCDu, "D0 (the source) is unchanged");
}

static void test_move_w_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x1234ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 (the address register) is completely unchanged");
}

static void test_move_w_dn_ai_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word (0x8000)");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_dn_ai_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x9ABC0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,(An)");
}

static void test_move_w_dn_ai_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ai_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x0003u, "the word stored is D3's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCDu,
          "MOVE.W D0,(A7) in user mode stores at the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unchanged");
}

static void test_move_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x00004444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x4444u, "MOVE.W D0,(A7) in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FFu; /* address+2 = 1025 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x0000ABCDu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write16 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_w_dn_ai_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, legitimate MOVEA.W) is rejected, "
          "not misdecoded as Dn,(An)'s own destination-mode-010 store - reusing R0009's "
          "own MOVEA.W regression constant");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_W_AI_AI_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-010 opcode (a not-yet-implemented memory-to-memory form) is "
          "rejected, not misdecoded as Dn,(An)'s own register-to-memory store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_ai_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_ai_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,(An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    static const uint32_t addresses[4] = { 0x00000100u, 0x00000102u, 0x00000104u, 0x00000106u };
    static const uint16_t values[4] = { 0x0011u, 0x0022u, 0x0033u, 0x0044u };

    printf("test_move_w_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.a[i] = addresses[i];
        cpu_b.a[i] = addresses[i];
        cpu_a.d[i] = values[i];
        cpu_b.d[i] = values[i];
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_ai_opcode((unsigned)i, (unsigned)i); /* MOVE.W Di,(Ai) */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.W Dn,(An) instructions");
    for (i = 0; i < 4; i++) {
        uint16_t stored = 0;
        am_memory_read16(&memory_a, addresses[i], &stored);
        CHECK(stored == values[i], "each of the four addresses received its own Di's own low word");
    }
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "repeating the same 4-instruction MOVE.W Dn,(An) sequence twice is reproducible");
}

/* ===================== MOVE.L (An)+,Dn (R0029) ===================== */

static void test_move_l_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_l_pi_dn_fetches_from_original_address_and_increments_by_four_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_fetches_from_original_address_and_increments_by_four_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xAAAAAAAAu); /* value at the ORIGINAL address */
    am_memory_write32(&memory, 0x00000104u, 0xBBBBBBBBu); /* poison at the POST-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAAAAAAAAu,
          "D1 receives the value from A0's ORIGINAL address (0x100), not the post-increment one");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 (the .L operand size) after the read");
}

static void test_move_l_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_pi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_pi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (An)+,Dn");
}

static void test_move_l_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000100u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write32(&memory, 0x00000100u, 0x76543210u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x76543210u, "D2 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000104u, "A3 itself (the address register used) is incremented by 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x5A5A5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x5A5A5A5Au,
          "MOVE.L (A7)+,D0 in user mode fetches from the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000104u,
          "usp itself is incremented by 4, resolved via write_address_register - the same "
          "A7 alias applies symmetrically to the write-back");
}

static void test_move_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */

    am_memory_write32(&memory, 0x00000200u, 0x66666666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x66666666u,
          "MOVE.L (A7)+,D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* address+4 = 1026 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated and A0 was NOT "
          "incremented before the failed read");
}

static void test_move_l_pi_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pi_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as postincrement's "
          "own mode-011 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_pi_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};

    printf("test_move_l_pi_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    {
        am_memory_t memory = {0};
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
        cpu.pc = 0x00000010u;
        cpu.a[0] = 0x00000100u;
        am_memory_write32(&memory, 0x00000100u, 0x11223344u);

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK(cpu.d[1] == 0x11223344u,
              "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real effect, "
              "unaffected by this Release's own new mode-011 table row");
        CHECK(cpu.a[0] == 0x00000100u,
              "A0 is NOT incremented - plain indirect (R0025) has no side effect on An, "
              "unlike this Release's own postincrement form; the two rows do not bleed into "
              "each other's own behavior");
    }
}

static void test_move_l_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_pi_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_pi_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write32(&memory_a, 0x00000100u, 0x9999u);
    am_memory_write32(&memory_b, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (An)+,Dn with identical starting state are byte-for-byte identical");
}

static void test_move_l_pi_dn_repeated_n_times_walks_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint32_t values[4] = { 0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u };

    printf("test_move_l_pi_dn_repeated_n_times_walks_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory, 0x00000100u + (uint32_t)(i * 4), values[i]);
    }
    cpu.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_pi_opcode((unsigned)i, 0); /* MOVE.L (A0)+,Di, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.L (An)+,Dn instructions");
    CHECK(cpu.d[0] == values[0] && cpu.d[1] == values[1] && cpu.d[2] == values[2] && cpu.d[3] == values[3],
          "each of the four instructions received the NEXT sequential long from memory - the "
          "quintessential postincrement use case, walking through memory one instruction at a time");
    CHECK(cpu.a[0] == 0x00000110u, "A0 ends up incremented by 4*4=16 total, one full walk through the array");
}

/* ===================== MOVE.L Dn,(An)+ (R0030) ===================== */

static void test_move_l_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,(A1)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_l_dn_pi_stores_to_original_address_and_increments_by_four_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pi_stores_to_original_address_and_increments_by_four_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xCAFEF00Du;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xCAFEF00Du, "D0's value is stored at A1's ORIGINAL address (0x100)");
    CHECK(cpu.a[1] == 0x00000104u, "A1 is incremented by exactly 4 (the .L operand size) after the write");
}

static void test_move_l_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xCAFEF00Du;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xCAFEF00Du, "D0 (the source) is unchanged");
}

static void test_move_l_dn_pi_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero value");
}

static void test_move_l_dn_pi_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero value");
}

static void test_move_l_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,(An)+");
}

static void test_move_l_dn_pi_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pi_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xDEAD0003u, "the value stored is D3's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself (the address register used) is incremented by 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x5A5A5A5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x5A5A5A5Au,
          "MOVE.L D0,(A7)+ in user mode stores at the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000104u,
          "usp itself is incremented by 4, resolved via write_address_register");
}

static void test_move_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x66666666u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x66666666u,
          "MOVE.L D0,(A7)+ in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* address+4 = 1026 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced and A0 was NOT "
          "incremented before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write32 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_l_dn_pi_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "postincrement's own destination-mode-011 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_pi_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pi_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0)); /* R0026's own real MOVE.L D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x11223344u,
          "R0026's own MOVE.L Dn,(An) (destination mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is NOT incremented - plain indirect (R0026) has no side effect on An, unlike "
          "this Release's own postincrement form; the two rows do not bleed into each "
          "other's own behavior");
}

static void test_move_l_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_pi_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_pi_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,(An)+ with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_pi_repeated_n_times_walks_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint32_t values[4] = { 0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u };

    printf("test_move_l_dn_pi_repeated_n_times_walks_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        cpu.d[i] = values[i];
    }
    cpu.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_pi_opcode(0, (unsigned)i); /* MOVE.L Di,(A0)+, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.L Dn,(An)+ instructions");
    for (i = 0; i < 4; i++) {
        uint32_t stored = 0;
        am_memory_read32(&memory, 0x00000100u + (uint32_t)(i * 4), &stored);
        CHECK(stored == values[i],
              "each of the four instructions wrote the NEXT sequential long into memory - the "
              "quintessential postincrement use case, walking through memory one instruction at a time");
    }
    CHECK(cpu.a[0] == 0x00000110u, "A0 ends up incremented by 4*4=16 total, one full walk through the array");
}

/* ===================== MOVE.B (An)+,Dn (R0031) ===================== */

static void test_move_b_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_b_pi_dn_fetches_from_original_address_and_increments_by_one_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_fetches_from_original_address_and_increments_by_one_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u; /* A0, NOT A7 - the baseline "no exception" case */
    am_memory_write8(&memory, 0x00000100u, 0x7Bu);
    am_memory_write8(&memory, 0x00000101u, 0x99u); /* poison at the would-be post-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0000007Bu,
          "D1's low byte receives the byte from A0's ORIGINAL address");
    CHECK(cpu.a[0] == 0x00000101u,
          "A0 (not A7) is incremented by exactly 1 for a byte operand - the normal, "
          "non-exceptional case");
}

static void test_move_b_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched byte");
}

static void test_move_b_pi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched byte");
}

static void test_move_b_pi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (An)+,Dn");
}

static void test_move_b_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCDEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCDE11u, "only D1's low byte changes; bits 31-8 survive untouched");
}

static void test_move_b_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000100u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write8(&memory, 0x00000100u, 0x42u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0042u, "D2's low byte receives the fetched byte; upper 24 bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 for a byte operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 0x0000005Au,
          "MOVE.B (A7)+,D0 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION: usp is incremented by 2, NOT 1, keeping the "
          "stack pointer word-aligned - contrast with A3's own +1 in the targets_correct_"
          "registers_only test above");
}

static void test_move_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write8(&memory, 0x00000200u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 0x00000066u,
          "MOVE.B (A7)+,D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* == AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated and A0 was NOT "
          "incremented before the failed read");
}

static void test_move_b_pi_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as postincrement's "
          "own mode-011 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_pi_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pi_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is NOT incremented - plain indirect (R0027) has no side effect on An, unlike "
          "this Release's own postincrement form");
}

static void test_move_b_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_pi_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_pi_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write8(&memory_a, 0x00000100u, 0x99u);
    am_memory_write8(&memory_b, 0x00000100u, 0x99u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (An)+,Dn with identical starting state are byte-for-byte identical");
}

static void test_move_b_pi_dn_repeated_n_times_walks_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint8_t values[4] = { 0x11u, 0x22u, 0x33u, 0x44u };

    printf("test_move_b_pi_dn_repeated_n_times_walks_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        am_memory_write8(&memory, 0x00000100u + (uint32_t)i, values[i]);
    }
    cpu.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_pi_opcode((unsigned)i, 0); /* MOVE.B (A0)+,Di, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.B (An)+,Dn instructions");
    CHECK((cpu.d[0] & 0xFFu) == values[0] && (cpu.d[1] & 0xFFu) == values[1]
              && (cpu.d[2] & 0xFFu) == values[2] && (cpu.d[3] & 0xFFu) == values[3],
          "each of the four instructions received the NEXT sequential byte from memory");
    CHECK(cpu.a[0] == 0x00000104u, "A0 ends up incremented by 1*4=4 total, one full walk through the array");
}

/* ===================== MOVE.W (An)+,Dn (R0031) ===================== */

static void test_move_w_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_w_pi_dn_fetches_from_original_address_and_increments_by_two_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_fetches_from_original_address_and_increments_by_two_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7BCDu);
    am_memory_write16(&memory, 0x00000102u, 0x9999u); /* poison at the would-be post-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x00007BCDu,
          "D1's low word receives the word from A0's ORIGINAL address");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 (the .W operand size)");
}

static void test_move_w_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched word");
}

static void test_move_w_pi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched word");
}

static void test_move_w_pi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_pi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_pi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_pi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_pi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (An)+,Dn");
}

static void test_move_w_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABC1122u, "only D1's low word changes; bits 31-16 survive untouched");
}

static void test_move_w_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000100u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write16(&memory, 0x00000100u, 0x4243u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD4243u, "D2's low word receives the fetched word; upper 16 bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000102u, "A3 is incremented by exactly 2 for a word operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00005A5Au,
          "MOVE.W (A7)+,D0 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "usp is incremented by 2 - identical to any other register at word size, since "
          "word's own increment is already even and needs no A7-specific exception");
}

static void test_move_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write16(&memory, 0x00000200u, 0x6666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00006666u,
          "MOVE.W (A7)+,D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u, "ssp is incremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FFu; /* address+2 = 1025 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated and A0 was NOT "
          "incremented before the failed read");
}

static void test_move_w_pi_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_W_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as postincrement's "
          "own mode-011 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_pi_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pi_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x3344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3344u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is NOT incremented - plain indirect (R0027) has no side effect on An, unlike "
          "this Release's own postincrement form");
}

static void test_move_w_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_pi_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_pi_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write16(&memory_a, 0x00000100u, 0x9999u);
    am_memory_write16(&memory_b, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (An)+,Dn with identical starting state are byte-for-byte identical");
}

static void test_move_w_pi_dn_repeated_n_times_walks_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint16_t values[4] = { 0x1111u, 0x2222u, 0x3333u, 0x4444u };

    printf("test_move_w_pi_dn_repeated_n_times_walks_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory, 0x00000100u + (uint32_t)(i * 2), values[i]);
    }
    cpu.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_pi_opcode((unsigned)i, 0); /* MOVE.W (A0)+,Di, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.W (An)+,Dn instructions");
    CHECK((cpu.d[0] & 0xFFFFu) == values[0] && (cpu.d[1] & 0xFFFFu) == values[1]
              && (cpu.d[2] & 0xFFFFu) == values[2] && (cpu.d[3] & 0xFFFFu) == values[3],
          "each of the four instructions received the NEXT sequential word from memory");
    CHECK(cpu.a[0] == 0x00000108u, "A0 ends up incremented by 2*4=8 total, one full walk through the array");
}

/* ===================== MOVE.B Dn,(An)+ (R0032) ===================== */

static void test_move_b_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,(A1)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_b_dn_pi_stores_to_original_address_and_increments_by_one_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pi_stores_to_original_address_and_increments_by_one_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u; /* A1, NOT A7 - the baseline "no exception" case */
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu, "D0's own low byte is stored at A1's ORIGINAL address");
    CHECK(cpu.a[1] == 0x00000101u, "A1 (not A7) is incremented by exactly 1 for a byte operand");
}

static void test_move_b_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x000000ABu, "D0 (the source) is unchanged");
}

static void test_move_b_dn_pi_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pi_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_dn_pi_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pi_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x9ABCDE00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x000000FFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,(An)+");
}

static void test_move_b_dn_pi_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pi_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x03u, "the byte stored is D3's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000101u, "A2 (not A7) is incremented by exactly 1 for a byte operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu, "MOVE.B D0,(A7)+ in user mode stores at the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, REAPPLIED ON WRITE-BACK: usp is incremented by "
          "2, NOT 1 - contrast with A2's own +1 in the targets_correct_registers test above");
}

static void test_move_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x00000044u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x44u, "MOVE.B D0,(A7)+ in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode on write-back: "
          "ssp is incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* == AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced and A0 was NOT "
          "incremented before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write8 checks bounds before "
          "writing, so the failed write left no trace");
}

static void test_move_b_dn_pi_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_pi_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a destination-mode-001 opcode is rejected, not misdecoded as postincrement's own "
          "destination-mode-011 store - reusing R0009's own reserved-shape regression constant");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_pi_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pi_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.B D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000033u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "R0028's own MOVE.B Dn,(An) (destination mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is NOT incremented - plain indirect (R0028) has no side effect on An, unlike "
          "this Release's own postincrement form");
}

static void test_move_b_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_pi_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_pi_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x000000DFu;
    cpu_b.d[3] = 0x000000DFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,(An)+ with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_pi_repeated_n_times_walks_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint8_t values[4] = { 0x11u, 0x22u, 0x33u, 0x44u };

    printf("test_move_b_dn_pi_repeated_n_times_walks_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        cpu.d[i] = values[i];
    }
    cpu.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_pi_opcode(0, (unsigned)i); /* MOVE.B Di,(A0)+, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.B Dn,(An)+ instructions");
    for (i = 0; i < 4; i++) {
        uint8_t stored = 0;
        am_memory_read8(&memory, 0x00000100u + (uint32_t)i, &stored);
        CHECK(stored == values[i], "each of the four instructions wrote the NEXT sequential byte into memory");
    }
    CHECK(cpu.a[0] == 0x00000104u, "A0 ends up incremented by 1*4=4 total, one full walk through the array");
}

/* ===================== MOVE.W Dn,(An)+ (R0032) ===================== */

static void test_move_w_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,(A1)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_w_dn_pi_stores_to_original_address_and_increments_by_two_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pi_stores_to_original_address_and_increments_by_two_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCDu, "D0's own low word is stored at A1's ORIGINAL address");
    CHECK(cpu.a[1] == 0x00000102u, "A1 is incremented by exactly 2 (the .W operand size)");
}

static void test_move_w_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0000ABCDu, "D0 (the source) is unchanged");
}

static void test_move_w_dn_pi_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pi_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_dn_pi_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pi_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x9ABC0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,(An)+");
}

static void test_move_w_dn_pi_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pi_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x0003u, "the word stored is D3's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000102u, "A2 is incremented by exactly 2 for a word operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCDu, "MOVE.W D0,(A7)+ in user mode stores at the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "usp is incremented by 2 - identical to any other register at word size, since "
          "word's own increment is already even and needs no A7-specific exception");
}

static void test_move_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x00004444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x4444u, "MOVE.W D0,(A7)+ in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u, "ssp is incremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FFu; /* address+2 = 1025 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[1] = 0x0000ABCDu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced and A0 was NOT "
          "incremented before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write16 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_w_dn_pi_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_pi_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, legitimate MOVEA.W) is rejected, "
          "not misdecoded as postincrement's own destination-mode-011 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_pi_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pi_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.W D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00003344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3344u,
          "R0028's own MOVE.W Dn,(An) (destination mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-011 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is NOT incremented - plain indirect (R0028) has no side effect on An, unlike "
          "this Release's own postincrement form");
}

static void test_move_w_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_pi_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_pi_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,(An)+ with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_pi_repeated_n_times_walks_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint16_t values[4] = { 0x1111u, 0x2222u, 0x3333u, 0x4444u };

    printf("test_move_w_dn_pi_repeated_n_times_walks_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        cpu.d[i] = values[i];
    }
    cpu.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_pi_opcode(0, (unsigned)i); /* MOVE.W Di,(A0)+, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.W Dn,(An)+ instructions");
    for (i = 0; i < 4; i++) {
        uint16_t stored = 0;
        am_memory_read16(&memory, 0x00000100u + (uint32_t)(i * 2), &stored);
        CHECK(stored == values[i], "each of the four instructions wrote the NEXT sequential word into memory");
    }
    CHECK(cpu.a[0] == 0x00000108u, "A0 ends up incremented by 2*4=8 total, one full walk through the array");
}

/* ===================== MOVE.L -(An),Dn (R0033) ===================== */

static void test_move_l_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_l_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    am_memory_write32(&memory, 0x00000100u, 0xAAAAAAAAu); /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 0xBBBBBBBBu); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAAAAAAAAu,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the value from the NEW address (0x100), "
          "the mirror image of postincrement's own access-before-increment (R0029)");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_move_l_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_pd_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_pd_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L -(An),Dn");
}

static void test_move_l_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000104u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write32(&memory, 0x00000100u, 0x76543210u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x76543210u, "D2 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000100u, "A3 itself (the address register used) is decremented by 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x5A5A5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x5A5A5A5Au,
          "MOVE.L -(A7),D0 in user mode fetches from the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u,
          "usp itself is decremented by 4, resolved via write_address_register");
}

static void test_move_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write32(&memory, 0x00000200u, 0x66666666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x66666666u,
          "MOVE.L -(A7),D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000002u; /* new address would be 0xFFFFFFFE (wraps below zero): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range (wrapped) address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated and A0 was NOT "
          "decremented before the failed read");
}

static void test_move_l_pd_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pd_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as predecrement's "
          "own mode-100 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_pd_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};

    printf("test_move_l_pd_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    {
        am_memory_t memory = {0};
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
        cpu.pc = 0x00000010u;
        cpu.a[0] = 0x00000100u;
        am_memory_write32(&memory, 0x00000100u, 0x11223344u);

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK(cpu.d[1] == 0x11223344u,
              "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
              "effect, unaffected by this Release's own new mode-100 table row");
        CHECK(cpu.a[0] == 0x00000100u,
              "A0 is NOT decremented - plain indirect (R0025) has no side effect on An");
    }
}

static void test_move_l_pd_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};

    printf("test_move_l_pd_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    {
        am_memory_t memory = {0};
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
        cpu.pc = 0x00000010u;
        cpu.a[0] = 0x00000100u;
        am_memory_write32(&memory, 0x00000100u, 0x99887766u);

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK(cpu.d[1] == 0x99887766u,
              "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
              "effect, unaffected by this Release's own new mode-100 table row");
        CHECK(cpu.a[0] == 0x00000104u,
              "A0 is incremented (not decremented) by exactly 4 - postincrement's own real "
              "effect (R0029), the OPPOSITE direction from this Release's own predecrement, "
              "the first time this project checks non-collision against TWO already-real "
              "sibling rows at once");
    }
}

static void test_move_l_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_pd_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_pd_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000104u;
    cpu_b.a[3] = 0x00000104u;
    am_memory_write32(&memory_a, 0x00000100u, 0x9999u);
    am_memory_write32(&memory_b, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L -(An),Dn with identical starting state are byte-for-byte identical");
}

static void test_move_l_pd_dn_repeated_n_times_walks_backward_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint32_t values[4] = { 0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u };

    printf("test_move_l_pd_dn_repeated_n_times_walks_backward_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory, 0x00000100u + (uint32_t)(i * 4), values[i]);
    }
    cpu.a[0] = 0x00000110u; /* one past the last long (0x10C) - the "top of stack" starting point */
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_pd_opcode((unsigned)i, 0); /* MOVE.L -(A0),Di, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.L -(An),Dn instructions");
    CHECK(cpu.d[0] == values[3] && cpu.d[1] == values[2] && cpu.d[2] == values[1] && cpu.d[3] == values[0],
          "each of the four instructions received the PREVIOUS sequential long from memory, "
          "walking BACKWARD - the mirror image of postincrement's own forward walk (R0029)");
    CHECK(cpu.a[0] == 0x00000100u, "A0 ends up decremented by 4*4=16 total, one full walk through the array");
}

/* ===================== MOVE.L Dn,-(An) (R0034) ===================== */

static void test_move_l_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,-(A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_l_dn_pd_stores_to_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored_new = 0;
    uint32_t stored_original = 0;

    printf("test_move_l_dn_pd_stores_to_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u; /* ORIGINAL address */
    cpu.d[0] = 0xCAFEF00Du;
    am_memory_write32(&memory, 0x00000104u, 0xBBBBBBBBu); /* poison at the ORIGINAL address - must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored_new);
    am_memory_read32(&memory, 0x00000104u, &stored_original);
    CHECK(stored_new == 0xCAFEF00Du,
          "*** DECREMENT-BEFORE-ACCESS: D0's value is stored at the NEW address (0x100), "
          "the mirror image of postincrement's own access-before-increment (R0030)");
    CHECK(stored_original == 0xBBBBBBBBu, "the ORIGINAL address (0x104) is left untouched");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 4 (the .L operand size)");
}

static void test_move_l_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0xCAFEF00Du;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xCAFEF00Du, "D0 (the source) is unchanged");
}

static void test_move_l_dn_pd_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pd_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero value");
}

static void test_move_l_dn_pd_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pd_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero value");
}

static void test_move_l_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,-(An)");
}

static void test_move_l_dn_pd_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pd_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xDEAD0003u, "the value stored is D3's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is decremented by 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000104u;
    cpu.d[0] = 0x5A5A5A5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x5A5A5A5Au,
          "MOVE.L D0,-(A7) in user mode stores at the address held in usp, resolved via "
          "read_address_register - A7 is not a physical cpu->a[] entry");
    CHECK(cpu.usp == 0x00000100u,
          "usp itself is decremented by 4, resolved via write_address_register");
}

static void test_move_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x66666666u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x66666666u,
          "MOVE.L D0,-(A7) in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000002u; /* new address would be 0xFFFFFFFE (wraps below zero): out of range */
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range (wrapped) address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced and A0 was NOT "
          "decremented before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write32 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_l_dn_pd_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_pd_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "predecrement's own destination-mode-100 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_pd_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};

    printf("test_move_l_dn_pd_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    {
        am_memory_t memory = {0};
        uint32_t stored = 0;

        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0)); /* R0026's own real MOVE.L D0,(A1) */
        cpu.pc = 0x00000010u;
        cpu.a[1] = 0x00000100u;
        cpu.d[0] = 0x11223344u;

        am_cpu_execute_instruction(&cpu, &memory);

        am_memory_read32(&memory, 0x00000100u, &stored);
        CHECK(stored == 0x11223344u,
              "R0026's own MOVE.L Dn,(An) (destination mode 010) still decodes to its own "
              "real effect, unaffected by this Release's own new mode-100 table row");
        CHECK(cpu.a[1] == 0x00000100u,
              "A1 is NOT decremented - plain indirect (R0026) has no side effect on An");
    }
}

static void test_move_l_dn_pd_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};

    printf("test_move_l_dn_pd_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    {
        am_memory_t memory = {0};
        uint32_t stored = 0;

        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0)); /* R0030's own real MOVE.L D0,(A1)+ */
        cpu.pc = 0x00000010u;
        cpu.a[1] = 0x00000100u;
        cpu.d[0] = 0x99887766u;

        am_cpu_execute_instruction(&cpu, &memory);

        am_memory_read32(&memory, 0x00000100u, &stored);
        CHECK(stored == 0x99887766u,
              "R0030's own MOVE.L Dn,(An)+ (destination mode 011) still decodes to its own "
              "real effect, unaffected by this Release's own new mode-100 table row");
        CHECK(cpu.a[1] == 0x00000104u,
              "A1 is incremented (not decremented) by exactly 4 - postincrement's own real "
              "effect (R0030), the OPPOSITE direction from this Release's own predecrement, "
              "the write-side mirror of R0033's own dual non-collision proof");
    }
}

static void test_move_l_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_pd_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_pd_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000104u;
    cpu_b.a[2] = 0x00000104u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,-(An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_pd_repeated_n_times_walks_backward_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint32_t values[4] = { 0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u };

    printf("test_move_l_dn_pd_repeated_n_times_walks_backward_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        cpu.d[i] = values[i];
    }
    cpu.a[0] = 0x00000110u; /* one past the last long slot - the "top of stack" starting point */
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_pd_opcode(0, (unsigned)i); /* MOVE.L Di,-(A0), same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.L Dn,-(An) instructions");
    CHECK(cpu.a[0] == 0x00000100u, "A0 ends up decremented by 4*4=16 total, one full walk through the array");
    {
        uint32_t stored0 = 0, stored1 = 0, stored2 = 0, stored3 = 0;
        am_memory_read32(&memory, 0x0000010Cu, &stored0); /* D0 was written FIRST, to the highest address */
        am_memory_read32(&memory, 0x00000108u, &stored1);
        am_memory_read32(&memory, 0x00000104u, &stored2);
        am_memory_read32(&memory, 0x00000100u, &stored3); /* D3 was written LAST, to the lowest address */
        CHECK(stored0 == values[0] && stored1 == values[1] && stored2 == values[2] && stored3 == values[3],
              "each of the four instructions wrote its own Di's value at the NEXT lower "
              "address, walking BACKWARD - the mirror image of postincrement's own forward "
              "walk (R0030)");
    }
}

/* ===================== MOVE.B -(An),Dn (R0035) ===================== */

static void test_move_b_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_b_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* A0, NOT A7 - the baseline "no exception" case */
    am_memory_write8(&memory, 0x00000100u, 0x7Bu);
    am_memory_write8(&memory, 0x00000101u, 0x99u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x0000007Bu,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the byte from the NEW address (0x100)");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (not A7) is decremented by exactly 1 for a byte operand - the normal, "
          "non-exceptional case");
}

static void test_move_b_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched byte");
}

static void test_move_b_pd_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched byte");
}

static void test_move_b_pd_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B -(An),Dn");
}

static void test_move_b_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x9ABCDEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCDE11u, "only D1's low byte changes; bits 31-8 survive untouched");
}

static void test_move_b_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000101u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write8(&memory, 0x00000100u, 0x42u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0042u, "D2's low byte receives the fetched byte; upper 24 bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 for a byte operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    am_memory_write8(&memory, 0x00000100u, 0x5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 0x0000005Au,
          "MOVE.B -(A7),D0 in user mode fetches from the address held in usp, after decrement");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE EXCEPTION: usp is decremented by 2, NOT 1, keeping the "
          "stack pointer word-aligned - contrast with A3's own -1 in the targets_correct_"
          "registers_only test above");
}

static void test_move_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write8(&memory, 0x00000200u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 0x00000066u,
          "MOVE.B -(A7),D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address would be 0xFFFFFFFF (wraps below zero): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range (wrapped) address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated and A0 was NOT "
          "decremented before the failed read");
}

static void test_move_b_pd_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as predecrement's "
          "own mode-100 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_pd_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is NOT decremented - plain indirect (R0027) has no side effect on An");
}

static void test_move_b_pd_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pd_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0)); /* R0031's own real MOVE.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "R0031's own MOVE.B (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000101u,
          "A0 is incremented (not decremented) by exactly 1 - postincrement's own real "
          "effect (R0031), the OPPOSITE direction from this Release's own predecrement");
}

static void test_move_b_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_pd_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_pd_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000101u;
    cpu_b.a[3] = 0x00000101u;
    am_memory_write8(&memory_a, 0x00000100u, 0x99u);
    am_memory_write8(&memory_b, 0x00000100u, 0x99u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B -(An),Dn with identical starting state are byte-for-byte identical");
}

static void test_move_b_pd_dn_repeated_n_times_walks_backward_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint8_t values[4] = { 0x11u, 0x22u, 0x33u, 0x44u };

    printf("test_move_b_pd_dn_repeated_n_times_walks_backward_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        am_memory_write8(&memory, 0x00000100u + (uint32_t)i, values[i]);
    }
    cpu.a[0] = 0x00000104u; /* one past the last byte - the "top of stack" starting point */
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_pd_opcode((unsigned)i, 0); /* MOVE.B -(A0),Di, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.B -(An),Dn instructions");
    CHECK((cpu.d[0] & 0xFFu) == values[3] && (cpu.d[1] & 0xFFu) == values[2]
              && (cpu.d[2] & 0xFFu) == values[1] && (cpu.d[3] & 0xFFu) == values[0],
          "each of the four instructions received the PREVIOUS sequential byte from memory, "
          "walking BACKWARD");
    CHECK(cpu.a[0] == 0x00000100u, "A0 ends up decremented by 1*4=4 total, one full walk through the array");
}

/* ===================== MOVE.W -(An),Dn (R0035) ===================== */

static void test_move_w_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_w_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x7BCDu);
    am_memory_write16(&memory, 0x00000102u, 0x9999u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x00007BCDu,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the word from the NEW address (0x100)");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 (the .W operand size)");
}

static void test_move_w_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched word");
}

static void test_move_w_pd_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched word");
}

static void test_move_w_pd_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_pd_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_pd_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_pd_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_pd_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W -(An),Dn");
}

static void test_move_w_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x9ABCFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABC1122u, "only D1's low word changes; bits 31-16 survive untouched");
}

static void test_move_w_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(2, 3)); /* dst=D2, src=A3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000102u; /* override poison_registers' own out-of-range A3 so the read succeeds */
    am_memory_write16(&memory, 0x00000100u, 0x4243u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD4243u, "D2's low word receives the fetched word; upper 16 bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[3] == 0xDEAD0003u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[3] == 0x00000100u, "A3 is decremented by exactly 2 for a word operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00005A5Au,
          "MOVE.W -(A7),D0 in user mode fetches from the address held in usp, after decrement");
    CHECK(cpu.usp == 0x00000100u,
          "usp is decremented by 2 - identical to any other register at word size, since "
          "word's own decrement is already even and needs no A7-specific exception");
}

static void test_move_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(0, 7)); /* dst=D0, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write16(&memory, 0x00000200u, 0x6666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00006666u,
          "MOVE.W -(A7),D0 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp is decremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address would be 0xFFFFFFFE (wraps below zero): out of range */
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a read from an out-of-range (wrapped) address fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - D1 was NOT updated and A0 was NOT "
          "decremented before the failed read");
}

static void test_move_w_pd_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_W_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as predecrement's "
          "own mode-100 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_pd_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x3344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3344u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is NOT decremented - plain indirect (R0027) has no side effect on An");
}

static void test_move_w_pd_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pd_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0)); /* R0031's own real MOVE.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "R0031's own MOVE.W (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[0] == 0x00000102u,
          "A0 is incremented (not decremented) by exactly 2 - postincrement's own real "
          "effect (R0031), the OPPOSITE direction from this Release's own predecrement");
}

static void test_move_w_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_pd_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_pd_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000102u;
    cpu_b.a[3] = 0x00000102u;
    am_memory_write16(&memory_a, 0x00000100u, 0x9999u);
    am_memory_write16(&memory_b, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W -(An),Dn with identical starting state are byte-for-byte identical");
}

static void test_move_w_pd_dn_repeated_n_times_walks_backward_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint16_t values[4] = { 0x1111u, 0x2222u, 0x3333u, 0x4444u };

    printf("test_move_w_pd_dn_repeated_n_times_walks_backward_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory, 0x00000100u + (uint32_t)(i * 2), values[i]);
    }
    cpu.a[0] = 0x00000108u; /* one past the last word - the "top of stack" starting point */
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_pd_opcode((unsigned)i, 0); /* MOVE.W -(A0),Di, same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.W -(An),Dn instructions");
    CHECK((cpu.d[0] & 0xFFFFu) == values[3] && (cpu.d[1] & 0xFFFFu) == values[2]
              && (cpu.d[2] & 0xFFFFu) == values[1] && (cpu.d[3] & 0xFFFFu) == values[0],
          "each of the four instructions received the PREVIOUS sequential word from memory, "
          "walking BACKWARD");
    CHECK(cpu.a[0] == 0x00000100u, "A0 ends up decremented by 2*4=8 total, one full walk through the array");
}

/* ===================== MOVE.B Dn,-(An) (R0036) ===================== */

static void test_move_b_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,-(A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_b_dn_pd_stores_to_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored_new = 0;
    uint8_t stored_original = 0;

    printf("test_move_b_dn_pd_stores_to_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u; /* ORIGINAL address, A1 not A7 */
    cpu.d[0] = 0x000000ABu;
    am_memory_write8(&memory, 0x00000101u, 0x99u); /* poison at the ORIGINAL address - must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored_new);
    am_memory_read8(&memory, 0x00000101u, &stored_original);
    CHECK(stored_new == 0xABu,
          "*** DECREMENT-BEFORE-ACCESS: D0's own low byte is stored at the NEW address (0x100)");
    CHECK(stored_original == 0x99u, "the ORIGINAL address (0x101) is left untouched");
    CHECK(cpu.a[1] == 0x00000100u, "A1 (not A7) is decremented by exactly 1 for a byte operand");
}

static void test_move_b_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x000000ABu, "D0 (the source) is unchanged");
}

static void test_move_b_dn_pd_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pd_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_dn_pd_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pd_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x9ABCDE00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x000000FFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,-(An)");
}

static void test_move_b_dn_pd_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pd_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x03u, "the byte stored is D3's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 (not A7) is decremented by exactly 1 for a byte operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[0] = 0x000000ABu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu, "MOVE.B D0,-(A7) in user mode stores at the address held in usp, after decrement");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE EXCEPTION, REAPPLIED ON WRITE-BACK: usp is decremented by "
          "2, NOT 1 - contrast with A2's own -1 in the targets_correct_registers test above");
}

static void test_move_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x00000044u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x44u, "MOVE.B D0,-(A7) in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode on write-back: "
          "ssp is decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address would be 0xFFFFFFFF (wraps below zero): out of range */
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range (wrapped) address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced and A0 was NOT "
          "decremented before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write8 checks bounds before "
          "writing, so the failed write left no trace");
}

static void test_move_b_dn_pd_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_pd_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a destination-mode-001 opcode is rejected, not misdecoded as predecrement's own "
          "destination-mode-100 store - reusing R0009's own reserved-shape regression constant");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_pd_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pd_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.B D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000033u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "R0028's own MOVE.B Dn,(An) (destination mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is NOT decremented - plain indirect (R0028) has no side effect on An");
}

static void test_move_b_dn_pd_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_pd_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.B D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000077u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x77u,
          "R0032's own MOVE.B Dn,(An)+ (destination mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[1] == 0x00000101u,
          "A1 is incremented (not decremented) by exactly 1 - postincrement's own real "
          "effect (R0032), the OPPOSITE direction from this Release's own predecrement");
}

static void test_move_b_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_pd_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_pd_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000101u;
    cpu_b.a[2] = 0x00000101u;
    cpu_a.d[3] = 0x000000DFu;
    cpu_b.d[3] = 0x000000DFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,-(An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_pd_repeated_n_times_walks_backward_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint8_t values[4] = { 0x11u, 0x22u, 0x33u, 0x44u };

    printf("test_move_b_dn_pd_repeated_n_times_walks_backward_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        cpu.d[i] = values[i];
    }
    cpu.a[0] = 0x00000104u; /* one past the last byte - the "top of stack" starting point */
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_pd_opcode(0, (unsigned)i); /* MOVE.B Di,-(A0), same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.B Dn,-(An) instructions");
    CHECK(cpu.a[0] == 0x00000100u, "A0 ends up decremented by 1*4=4 total, one full walk through the array");
    {
        uint8_t stored0 = 0, stored1 = 0, stored2 = 0, stored3 = 0;
        am_memory_read8(&memory, 0x00000103u, &stored0); /* D0 was written FIRST, to the highest address */
        am_memory_read8(&memory, 0x00000102u, &stored1);
        am_memory_read8(&memory, 0x00000101u, &stored2);
        am_memory_read8(&memory, 0x00000100u, &stored3); /* D3 was written LAST, to the lowest address */
        CHECK(stored0 == values[0] && stored1 == values[1] && stored2 == values[2] && stored3 == values[3],
              "each of the four instructions wrote its own Di's value at the NEXT lower "
              "address, walking BACKWARD");
    }
}

/* ===================== MOVE.W Dn,-(An) (R0036) ===================== */

static void test_move_w_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,-(A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_move_w_dn_pd_stores_to_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored_new = 0;
    uint16_t stored_original = 0;

    printf("test_move_w_dn_pd_stores_to_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u; /* ORIGINAL address */
    cpu.d[0] = 0x0000ABCDu;
    am_memory_write16(&memory, 0x00000102u, 0x9999u); /* poison at the ORIGINAL address - must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored_new);
    am_memory_read16(&memory, 0x00000102u, &stored_original);
    CHECK(stored_new == 0xABCDu,
          "*** DECREMENT-BEFORE-ACCESS: D0's own low word is stored at the NEW address (0x100)");
    CHECK(stored_original == 0x9999u, "the ORIGINAL address (0x102) is left untouched");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 2 (the .W operand size)");
}

static void test_move_w_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0000ABCDu, "D0 (the source) is unchanged");
}

static void test_move_w_dn_pd_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pd_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_dn_pd_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pd_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x9ABC0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,-(An)");
}

static void test_move_w_dn_pd_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pd_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(2, 3)); /* dst=A2, src=D3 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x0003u, "the word stored is D3's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 is decremented by exactly 2 for a word operand");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[0] = 0x0000ABCDu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCDu, "MOVE.W D0,-(A7) in user mode stores at the address held in usp, after decrement");
    CHECK(cpu.usp == 0x00000100u,
          "usp is decremented by 2 - identical to any other register at word size, since "
          "word's own decrement is already even and needs no A7-specific exception");
}

static void test_move_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(7, 0)); /* dst=A7, src=D0 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x00004444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x4444u, "MOVE.W D0,-(A7) in supervisor mode stores at the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp is decremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address would be 0xFFFFFFFE (wraps below zero): out of range */
    cpu.d[1] = 0x0000ABCDu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a write to an out-of-range (wrapped) address fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc was NOT advanced and A0 was NOT "
          "decremented before the failed write");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write16 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_w_dn_pd_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_pd_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, legitimate MOVEA.W) is rejected, "
          "not misdecoded as predecrement's own destination-mode-100 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_pd_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pd_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.W D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00003344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3344u,
          "R0028's own MOVE.W Dn,(An) (destination mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is NOT decremented - plain indirect (R0028) has no side effect on An");
}

static void test_move_w_dn_pd_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_pd_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.W D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00007777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7777u,
          "R0032's own MOVE.W Dn,(An)+ (destination mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-100 table row");
    CHECK(cpu.a[1] == 0x00000102u,
          "A1 is incremented (not decremented) by exactly 2 - postincrement's own real "
          "effect (R0032), the OPPOSITE direction from this Release's own predecrement");
}

static void test_move_w_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_pd_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_pd_opcode(2, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000102u;
    cpu_b.a[2] = 0x00000102u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,-(An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_pd_repeated_n_times_walks_backward_through_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;
    static const uint16_t values[4] = { 0x1111u, 0x2222u, 0x3333u, 0x4444u };

    printf("test_move_w_dn_pd_repeated_n_times_walks_backward_through_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    for (i = 0; i < 4; i++) {
        cpu.d[i] = values[i];
    }
    cpu.a[0] = 0x00000108u; /* one past the last word - the "top of stack" starting point */
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_pd_opcode(0, (unsigned)i); /* MOVE.W Di,-(A0), same A0 every time */
        am_memory_write16(&memory, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu, &memory);
    }

    CHECK(cpu.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N MOVE.W Dn,-(An) instructions");
    CHECK(cpu.a[0] == 0x00000100u, "A0 ends up decremented by 2*4=8 total, one full walk through the array");
    {
        uint16_t stored0 = 0, stored1 = 0, stored2 = 0, stored3 = 0;
        am_memory_read16(&memory, 0x00000106u, &stored0); /* D0 was written FIRST, to the highest address */
        am_memory_read16(&memory, 0x00000104u, &stored1);
        am_memory_read16(&memory, 0x00000102u, &stored2);
        am_memory_read16(&memory, 0x00000100u, &stored3); /* D3 was written LAST, to the lowest address */
        CHECK(stored0 == values[0] && stored1 == values[1] && stored2 == values[2] && stored3 == values[3],
              "each of the four instructions wrote its own Di's value at the NEXT lower "
              "address, walking BACKWARD");
    }
}

/* ===================== MOVE.L (d16,An),Dn (R0037) ===================== */

static void test_move_l_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word, "
          "the first MOVE addressing-mode instruction to need a second word");
}

static void test_move_l_di_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x12345678u); /* A0 + 8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x12345678u,
          "D1 receives the 32-bit value stored at A0's own value PLUS the displacement, "
          "not at A0 alone");
}

static void test_move_l_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    am_memory_write32(&memory, 0x000000C0u + 0x0140u, 0xAAAAAAAAu); /* A0 + 320 = 0x200, in bounds */
    am_memory_write32(&memory, 0x000000C0u, 0x55555555u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAAAAAAAAu,
          "a positive displacement whose top bit is clear (0x0140 = +320) is added "
          "correctly, not confused with a negative/sign-extended value");
}

static void test_move_l_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    am_memory_write32(&memory, 0x000001FCu, 0x99999999u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 0x11111111u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99999999u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to "
          "32 bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value - "
          "the first data-dependent SIGNED addressing-mode arithmetic in this project "
          "(postincrement/predecrement's own deltas, R0031/R0035, are small fixed unsigned "
          "constants, never a signed 16-bit field)");
}

static void test_move_l_di_dn_zero_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_zero_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xCAFEBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xCAFEBEEFu,
          "a zero displacement fetches from A0's own value alone, the same address R0025's "
          "own plain indirect MOVE.L (An),Dn would use - a genuinely different mechanism "
          "(a second word IS always fetched, unlike R0025's own instruction) that happens "
          "to compute an identical effective address at this particular displacement value");
}

static void test_move_l_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x12345678u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect, unlike postincrement/predecrement");
}

static void test_move_l_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_di_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_di_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (d16,An),Dn");
}

static void test_move_l_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(5, 2)); /* dst=D5, src=A2 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write32(&memory, 0x00000104u, 0xCAFEF00Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(0, 7)); /* dst=D0, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0xABCD1234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xABCD1234u,
          "MOVE.L (4,A7),D0 in user mode fetches from usp+displacement - A7 is not a "
          "physical cpu->a[] entry, resolved via read_address_register unchanged");
}

static void test_move_l_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(0, 7)); /* dst=D0, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    am_memory_write32(&memory, 0x00000204u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x11223344u,
          "MOVE.L (4,A7),D0 in supervisor mode fetches from ssp+displacement instead");
}

static void test_move_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_di_opcode(1, 0)); /* opcode ends at 0x400: reading pc+2 (0x400) is in range, but the failure below is engineered via A0 instead */
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is out of Memory's own range - no extension word was ever written past the "
          "opcode, so am_memory_read16(pc+2) fails its own bounds check");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - neither D1 nor pc was touched before the "
          "first read even completed");
}

static void test_move_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* effective address = 0x3FE; +4 = 1026 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "effective-address read fails - the first two-sequential-fallible-read handler "
          "in this project");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read; nothing commits until BOTH "
          "reads succeed");
}

static void test_move_l_di_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-101 displacement fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_di_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u,
          "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0025's own instruction still advances pc by exactly 2 - no extension word, "
          "unaffected by this Release's own two-word instruction");
}

static void test_move_l_di_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x99887766u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u,
          "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[0] == 0x00000104u,
          "A0 is incremented by exactly 4 - postincrement's own real effect (R0029), "
          "unaffected by this Release's own displacement addressing having no side effect");
}

static void test_move_l_di_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_di_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0)); /* R0033's own real MOVE.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x55667788u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u,
          "R0033's own MOVE.L -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is decremented by exactly 4 - predecrement's own real effect (R0033), "
          "the third sibling checked, the first Release in this project needing a "
          "THREE-sibling non-collision proof (plain indirect + postincrement + "
          "predecrement, all coexisting correctly alongside this Release's own new row)");
}

static void test_move_l_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_di_opcode(3, 2));
    am_memory_write16(&memory_b, 0x00000010u, move_l_di_opcode(3, 2));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    am_memory_write32(&memory_a, 0x00000104u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000104u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (d16,An),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_l_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    am_memory_write32(&memory_a, 0x00000104u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000104u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_di_opcode((unsigned)i, 0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.L (d16,An),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au && cpu_a.d[2] == 0x0000002Au
              && cpu_a.d[3] == 0x0000002Au,
          "each of the four instructions fetched the same value from the same effective "
          "address (A0 never changes - displacement addressing has no side effect)");
}

/* ===================== MOVE.L Dn,(d16,An) (R0038) ===================== */

static void test_move_l_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,(0,A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus displacement extension word, "
          "reapplied on the write side exactly as R0037's own read direction established");
}

static void test_move_l_dn_di_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;
    am_memory_write32(&memory, 0x00000100u, 0x99999999u); /* poison at A1 alone: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &stored); /* A1 + 8 */
    CHECK(stored == 0x12345678u,
          "D0's own value is stored at A1's own value PLUS the displacement, not at A1 alone");
    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99999999u, "the address held in A1 alone is left untouched");
}

static void test_move_l_dn_di_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000000C0u;
    cpu.d[0] = 0xAAAAAAAAu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &stored); /* 0xC0 + 0x140 = 0x200 */
    CHECK(stored == 0xAAAAAAAAu,
          "a positive displacement whose top bit is clear (0x0140 = +320) is added "
          "correctly, not confused with a negative/sign-extended value");
}

static void test_move_l_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000200u;
    cpu.d[0] = 0x99999999u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001FCu, &stored); /* A1 - 4 */
    CHECK(stored == 0x99999999u,
          "*** SIGN-EXTENSION on write-back: a negative displacement (0xFFFC = -4) is "
          "sign-extended to 32 bits BEFORE being added to A1, correctly SUBTRACTING from "
          "A1's own value - reapplied on the write side exactly as R0037's own read "
          "direction established");
}

static void test_move_l_dn_di_zero_displacement_behaves_like_plain_indirect_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_zero_displacement_behaves_like_plain_indirect_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xCAFEBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xCAFEBEEFu,
          "a zero displacement stores at A1's own value alone, the same address R0026's "
          "own plain indirect MOVE.L Dn,(An) would use");
}

static void test_move_l_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged");
}

static void test_move_l_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u,
          "A1 (the base address register) is completely unchanged - Displacement "
          "addressing has NO auto-modifying side effect, on the write side either");
}

static void test_move_l_dn_di_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero value");
}

static void test_move_l_dn_di_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero value");
}

static void test_move_l_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,(d16,An)");
}

static void test_move_l_dn_di_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(2, 3)); /* dst=A2, src=D3 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the write succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &stored);
    CHECK(stored == 0xDEAD0003u, "the value stored is D3's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(7, 0)); /* dst=A7, src=D0 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0xABCD1234u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &stored);
    CHECK(stored == 0xABCD1234u,
          "MOVE.L D0,(4,A7) in user mode stores at usp+displacement - A7 is not a "
          "physical cpu->a[] entry, resolved via read_address_register unchanged");
}

static void test_move_l_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(7, 0)); /* dst=A7, src=D0 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &stored);
    CHECK(stored == 0x11223344u,
          "MOVE.L D0,(4,A7) in supervisor mode stores at ssp+displacement instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_dn_di_opcode(1, 0)); /* opcode ends at 0x400: reading pc+2 (0x400) is out of range */
    cpu.pc = 0x000003FEu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE OPERATION: the extension-word read itself (at pc+2) fails "
          "when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - neither pc nor Memory was touched before "
          "the first read even completed");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_l_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000003FEu; /* effective address = 0x3FE; +4 = 1026 > AM_MEMORY_INTERIM_SIZE (1024): out of range */
    cpu.d[0] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE OPERATION, THIS TIME A WRITE: the extension-word read "
          "SUCCEEDS but the subsequent effective-address WRITE fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write32 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_l_dn_di_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_di_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "this Release's own destination-mode-101 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_di_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0)); /* R0026's own real MOVE.L D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x11223344u,
          "R0026's own MOVE.L Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0026's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_l_dn_di_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0)); /* R0030's own real MOVE.L D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99887766u,
          "R0030's own MOVE.L Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[1] == 0x00000104u,
          "A1 is incremented by exactly 4 - postincrement's own real effect (R0030)");
}

static void test_move_l_dn_di_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_di_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0)); /* R0034's own real MOVE.L D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x55667788u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x55667788u,
          "R0034's own MOVE.L Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is decremented by exactly 4 - predecrement's own real effect (R0034), the "
          "third sibling checked, the SECOND three-sibling non-collision proof in this "
          "project (after R0037's own read-direction one)");
}

static void test_move_l_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_di_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_di_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,(d16,An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_di_opcode(0, (unsigned)i); /* MOVE.L Di,(4,A0), same A0 every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.L Dn,(d16,An) instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint32_t stored = 0;
        am_memory_read32(&memory_a, 0x00000104u, &stored); /* A0 + 4, same address every time */
        CHECK(stored == (uint32_t)(0x1000u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address (A0 never changes), so only the "
              "LAST instruction's own value survives");
    }
}

/* ===================== MOVE.B (d16,An),Dn (R0039) ===================== */

static void test_move_b_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied at byte size");
}

static void test_move_b_di_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0xABu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0xABu,
          "D1's own low byte receives the value at A0's own value PLUS the displacement");
}

static void test_move_b_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCDE00u;
    am_memory_write8(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCDEFFu, "D1's own stale upper 24 bits survive; only the low byte changes");
}

static void test_move_b_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    am_memory_write8(&memory, 0x00000200u, 0x5Au); /* 0xC0 + 0x140 = 0x200 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x5Au,
          "a positive displacement (0x0140 = +320) is added correctly at byte size");
}

static void test_move_b_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    am_memory_write8(&memory, 0x000001FCu, 0x77u); /* A0 - 4 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "*** SIGN-EXTENSION at byte size: a negative displacement (0xFFFC = -4) is "
          "sign-extended before being added to A0, correctly SUBTRACTING from its own value");
}

static void test_move_b_di_dn_zero_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_zero_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "a zero displacement fetches from A0's own value alone, the same address "
          "R0027's own plain indirect MOVE.B (An),Dn would use");
}

static void test_move_b_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - Displacement addressing has no side effect");
}

static void test_move_b_di_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_di_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABCDE00u;
    am_memory_write8(&memory, 0x00000104u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_di_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (d16,An),Dn");
}

static void test_move_b_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x0Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFu) == 0x0Du, "D5's own low byte receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x5Bu,
          "MOVE.B (4,A7),D0 in user mode fetches from usp+displacement");
}

static void test_move_b_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write8(&memory, 0x00000204u, 0x44u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x44u,
          "MOVE.B (4,A7),D0 in supervisor mode fetches from ssp+displacement instead");
}

static void test_move_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* out of range (AM_MEMORY_INTERIM_SIZE = 1024) */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_b_di_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a still-reserved shape is rejected, not misdecoded as this Release's own "
          "source-mode-101 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_di_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_b_di_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0)); /* R0031's own real MOVE.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "R0031's own MOVE.B (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is incremented by exactly 1 - postincrement's own real effect (R0031)");
}

static void test_move_b_di_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_di_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0)); /* R0035's own real MOVE.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x22u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x22u,
          "R0035's own MOVE.B -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is decremented by exactly 1 - predecrement's own real effect (R0035), the "
          "third sibling checked at this size, the THIRD three-sibling non-collision "
          "proof in this project");
}

static void test_move_b_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_di_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_di_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write8(&memory_a, 0x00000104u, 0xDFu);
    am_memory_write8(&memory_b, 0x00000104u, 0xDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (d16,An),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_b_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    am_memory_write8(&memory_a, 0x00000104u, 0x2Au);
    am_memory_write8(&memory_b, 0x00000104u, 0x2Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_di_opcode((unsigned)i, 0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.B (d16,An),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0x2Au && (cpu_a.d[1] & 0xFFu) == 0x2Au
              && (cpu_a.d[2] & 0xFFu) == 0x2Au && (cpu_a.d[3] & 0xFFu) == 0x2Au,
          "each of the four instructions fetched the same value from the same effective address");
}

/* ===================== MOVE.W (d16,An),Dn (R0039) ===================== */

static void test_move_w_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied at word size");
}

static void test_move_w_di_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0xABCDu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0xABCDu,
          "D1's own low word receives the value at A0's own value PLUS the displacement");
}

static void test_move_w_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABC0000u;
    am_memory_write16(&memory, 0x00000108u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCFFFFu, "D1's own stale upper 16 bits survive; only the low word changes");
}

static void test_move_w_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    am_memory_write16(&memory, 0x00000200u, 0x5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x5A5Au,
          "a positive displacement (0x0140 = +320) is added correctly at word size");
}

static void test_move_w_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x000001FCu, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "*** SIGN-EXTENSION at word size: a negative displacement (0xFFFC = -4) is "
          "sign-extended before being added to A0, correctly SUBTRACTING from its own value");
}

static void test_move_w_di_dn_zero_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_zero_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x3344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3344u,
          "a zero displacement fetches from A0's own value alone, the same address "
          "R0027's own plain indirect MOVE.W (An),Dn would use");
}

static void test_move_w_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - Displacement addressing has no side effect");
}

static void test_move_w_di_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_di_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x9ABC0000u;
    am_memory_write16(&memory, 0x00000104u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_di_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_di_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_di_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_di_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_di_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (d16,An),Dn");
}

static void test_move_w_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x000Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFFFu) == 0x000Du, "D5's own low word receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x5B5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x5B5Bu,
          "MOVE.W (4,A7),D0 in user mode fetches from usp+displacement");
}

static void test_move_w_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write16(&memory, 0x00000204u, 0x4444u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x4444u,
          "MOVE.W (4,A7),D0 in supervisor mode fetches from ssp+displacement instead");
}

static void test_move_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FFu; /* +2 = 1025 > 1024: out of range */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_w_di_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode is rejected, not misdecoded as this Release's own "
          "source-mode-101 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_di_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x3344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3344u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_w_di_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0)); /* R0031's own real MOVE.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "R0031's own MOVE.W (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 - postincrement's own real effect (R0031)");
}

static void test_move_w_di_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_di_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0)); /* R0035's own real MOVE.W -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x2222u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x2222u,
          "R0035's own MOVE.W -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[0] == 0x00000100u,
          "A0 is decremented by exactly 2 - predecrement's own real effect (R0035), the "
          "fourth three-sibling non-collision proof in this project");
}

static void test_move_w_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_di_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_di_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    am_memory_write16(&memory_a, 0x00000104u, 0x9BDFu);
    am_memory_write16(&memory_b, 0x00000104u, 0x9BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (d16,An),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_w_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    am_memory_write16(&memory_a, 0x00000104u, 0x002Au);
    am_memory_write16(&memory_b, 0x00000104u, 0x002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_di_opcode((unsigned)i, 0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.W (d16,An),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0x002Au && (cpu_a.d[1] & 0xFFFFu) == 0x002Au
              && (cpu_a.d[2] & 0xFFFFu) == 0x002Au && (cpu_a.d[3] & 0xFFFFu) == 0x002Au,
          "each of the four instructions fetched the same value from the same effective address");
}

/* ===================== MOVE.B Dn,(d16,An) (R0040) ===================== */

static void test_move_b_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,(0,A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied on the write side at byte size");
}

static void test_move_b_dn_di_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xABu;
    am_memory_write8(&memory, 0x00000100u, 0x99u); /* poison at A1 alone: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &stored);
    CHECK(stored == 0xABu, "D0's own low byte is stored at A1's own value PLUS the displacement");
    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99u, "the address held in A1 alone is left untouched");
}

static void test_move_b_dn_di_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000000C0u;
    cpu.d[0] = 0x5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x5Au, "a positive displacement (0x0140 = +320) is added correctly at byte size");
}

static void test_move_b_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000200u;
    cpu.d[0] = 0x77u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000001FCu, &stored);
    CHECK(stored == 0x77u,
          "*** SIGN-EXTENSION on write-back at byte size: a negative displacement "
          "(0xFFFC = -4) is sign-extended before being added to A1, correctly "
          "SUBTRACTING from its own value");
}

static void test_move_b_dn_di_zero_displacement_behaves_like_plain_indirect_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_zero_displacement_behaves_like_plain_indirect_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x33u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "a zero displacement stores at A1's own value alone, the same address "
          "R0028's own plain indirect MOVE.B Dn,(An) would use");
}

static void test_move_b_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged");
}

static void test_move_b_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 is completely unchanged - Displacement addressing has no side effect");
}

static void test_move_b_dn_di_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x80u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_dn_di_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x9ABCDE00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x01u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x01u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x01u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,(d16,An)");
}

static void test_move_b_dn_di_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(2, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x03u, "the byte stored is D3's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x5Bu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x5Bu, "MOVE.B D0,(4,A7) in user mode stores at usp+displacement");
}

static void test_move_b_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0x44u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &stored);
    CHECK(stored == 0x44u, "MOVE.B D0,(4,A7) in supervisor mode stores at ssp+displacement instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_b_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000400u; /* out of range (AM_MEMORY_INTERIM_SIZE = 1024) */
    cpu.d[0] = 0xABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address WRITE fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_b_dn_di_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_di_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a still-reserved shape is rejected, not misdecoded as this Release's own "
          "destination-mode-101 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_di_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.B D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x33u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "R0028's own MOVE.B Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.pc == 0x00000012u, "R0028's own instruction still advances pc by exactly 2");
}

static void test_move_b_dn_di_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.B D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x77u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x77u,
          "R0032's own MOVE.B Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[1] == 0x00000101u, "A1 is incremented by exactly 1 - postincrement's own real effect (R0032)");
}

static void test_move_b_dn_di_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_di_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.B D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x22u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x22u,
          "R0036's own MOVE.B Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is decremented by exactly 1 - predecrement's own real effect (R0036), the "
          "fifth three-sibling non-collision proof in this project");
}

static void test_move_b_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_di_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_di_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0xDFu;
    cpu_b.d[3] = 0xDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,(d16,An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x10u + i);
        cpu_b.d[i] = (uint32_t)(0x10u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_di_opcode(0, (unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.B Dn,(d16,An) instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint8_t stored = 0;
        am_memory_read8(&memory_a, 0x00000104u, &stored);
        CHECK(stored == (uint8_t)(0x10u + 3),
              "every repetition wrote to the SAME address (A0 never changes), so only the "
              "LAST instruction's own value survives");
    }
}

/* ===================== MOVE.W Dn,(d16,An) (R0040) ===================== */

static void test_move_w_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,(0,A1) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied on the write side at word size");
}

static void test_move_w_dn_di_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0xABCDu;
    am_memory_write16(&memory, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &stored);
    CHECK(stored == 0xABCDu, "D0's own low word is stored at A1's own value PLUS the displacement");
    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x9999u, "the address held in A1 alone is left untouched");
}

static void test_move_w_dn_di_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000000C0u;
    cpu.d[0] = 0x5A5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &stored);
    CHECK(stored == 0x5A5Au, "a positive displacement (0x0140 = +320) is added correctly at word size");
}

static void test_move_w_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000200u;
    cpu.d[0] = 0x7777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x000001FCu, &stored);
    CHECK(stored == 0x7777u,
          "*** SIGN-EXTENSION on write-back at word size: a negative displacement "
          "(0xFFFC = -4) is sign-extended before being added to A1, correctly "
          "SUBTRACTING from its own value");
}

static void test_move_w_dn_di_zero_displacement_behaves_like_plain_indirect_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_zero_displacement_behaves_like_plain_indirect_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x3344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3344u,
          "a zero displacement stores at A1's own value alone, the same address "
          "R0028's own plain indirect MOVE.W Dn,(An) would use");
}

static void test_move_w_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged");
}

static void test_move_w_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x0001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 is completely unchanged - Displacement addressing has no side effect");
}

static void test_move_w_dn_di_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_dn_di_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x9ABC0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,(d16,An)");
}

static void test_move_w_dn_di_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(2, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x0003u, "the word stored is D3's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D3 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base address register used) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0x5B5Bu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x5B5Bu, "MOVE.W D0,(4,A7) in user mode stores at usp+displacement");
}

static void test_move_w_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0x4444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &stored);
    CHECK(stored == 0x4444u, "MOVE.W D0,(4,A7) in supervisor mode stores at ssp+displacement instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_w_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000003FFu; /* +2 = 1025 > 1024: out of range */
    cpu.d[0] = 0xABCDu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address WRITE fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_w_dn_di_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_di_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode is rejected, not misdecoded as this Release's own "
          "destination-mode-101 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_di_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.W D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x3344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3344u,
          "R0028's own MOVE.W Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.pc == 0x00000012u, "R0028's own instruction still advances pc by exactly 2");
}

static void test_move_w_dn_di_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.W D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x7777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7777u,
          "R0032's own MOVE.W Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[1] == 0x00000102u, "A1 is incremented by exactly 2 - postincrement's own real effect (R0032)");
}

static void test_move_w_dn_di_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_di_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.W D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x2222u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x2222u,
          "R0036's own MOVE.W Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-101 table row");
    CHECK(cpu.a[1] == 0x00000100u,
          "A1 is decremented by exactly 2 - predecrement's own real effect (R0036), the "
          "sixth three-sibling non-collision proof in this project");
}

static void test_move_w_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_di_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_di_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,(d16,An) with identical starting state "
          "are byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_di_opcode(0, (unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0004u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.W Dn,(d16,An) instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint16_t stored = 0;
        am_memory_read16(&memory_a, 0x00000104u, &stored);
        CHECK(stored == (uint16_t)(0x1000u + 3),
              "every repetition wrote to the SAME address (A0 never changes), so only the "
              "LAST instruction's own value survives");
    }
}

/* ===================== MOVE.L (d8,An,Xn),Dn (R0041) ===================== */

static void test_move_l_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_move_l_ix_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(2, 0)); /* dst=D2, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* D1 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000008u; /* index value = 8 */
    am_memory_write32(&memory, 0x0000010Cu, 0x12345678u); /* 0x100 + 8 + 4 = 0x10C */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x12345678u,
          "D2 receives the value at A0 + D1(index) + disp8 - the three-term sum");
}

static void test_move_l_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 0, 0)); /* D1 index, W size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage 0x0001 must be DISCARDED at W size */
    am_memory_write32(&memory, 0x00000100u, 0xAAAAAAAAu); /* 0x104 + (-4) + 0 = 0x100 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAAAAAAAAu,
          "*** W-SIZED INDEX: only D1's own low 16 bits (0xFFFC = -4) are sign-extended "
          "and used - the upper 16 bits (0x0001) are correctly discarded");
}

static void test_move_l_ix_dn_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0)); /* SAME D1, but L size this time */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* same register value as the W-sized test above */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST: the SAME D1 (0x0001FFFC), with only the "
          "size bit flipped to L, uses the FULL 32-bit value (131068) instead of just "
          "the low word - the resulting effective address is far out of Memory's own "
          "1024-byte range, so the read fails - proving the size bit is honored (if it "
          "were ignored, this would incorrectly succeed exactly like the W-sized test)");
}

static void test_move_l_ix_dn_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 1, 0, 0)); /* A1 index, W size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.a[1] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage discarded at W size */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xBBBBBBBBu,
          "an ADDRESS register can also serve as the index (index_is_an bit set) - only "
          "A1's own low 16 bits are sign-extended and used at W size");
}

static void test_move_l_ix_dn_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 1, 1, 0)); /* SAME A1, L size this time */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.a[1] = 0x0001FFFCu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A1 value at L size uses the full 32-bit value, landing far out of "
          "range - the address-register-index mirror of the data-register contrast above");
}

static void test_move_l_ix_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 100)); /* D0=0, L, disp=+100 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000124u, 0x11111111u); /* 0xC0 + 0 + 100 = 0x124 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11111111u,
          "the maximum-range positive 8-bit displacement value (+100) is added correctly");
}

static void test_move_l_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -100)); /* D0=0, L, disp=-100 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x0000019Cu, 0x22222222u); /* 0x200 + 0 - 100 = 0x19C */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x22222222u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT: a negative d8 (-100) is "
          "sign-extended before being added - the first 8-bit (not 16-bit) signed "
          "addressing arithmetic in this project");
}

static void test_move_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0xCAFEBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xCAFEBEEFu,
          "a zero index value and zero displacement fetches from A0 alone, the same "
          "address R0025's own plain indirect MOVE.L (An),Dn would use");
}

static void test_move_l_ix_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed addressing has no side effect on it");
}

static void test_move_l_ix_dn_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000004u;
    am_memory_write32(&memory, 0x00000108u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_l_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_ix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_ix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (d8,An,Xn),Dn");
}

static void test_move_l_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(5, 2)); /* dst=D5, base=A2 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the base register so the read succeeds */
    cpu.d[3] = 0x00000004u; /* override poison for the index register - a small, controlled value */
    am_memory_write32(&memory, 0x00000108u, 0xCAFEF00Du); /* 0x100 + 4 + 4 = 0x108 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to - unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(0, 7)); /* dst=D0, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* index=D1, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0xABCD1234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xABCD1234u,
          "MOVE.L (4,A7,D1.L),D0 in user mode uses usp as the base register's own value");
}

static void test_move_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000204u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x11223344u, "MOVE.L (4,A7,D1.L),D0 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 0x5A5A5A5Au); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x5A5A5A5Au,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode - read_address_register is register-number-"
          "agnostic, proven here at a genuinely new call site (the index field)");
}

static void test_move_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x66778899u); /* 0x100 + ssp(8) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x66778899u,
          "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* index=0, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* +4 = 1026 > 1024: out of range */
    cpu.d[0] = 0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_l_ix_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-110 indexed fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_ix_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u,
          "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.pc == 0x00000012u, "R0025's own instruction still advances pc by exactly 2");
}

static void test_move_l_ix_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x99887766u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u,
          "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 - postincrement's own real effect (R0029)");
}

static void test_move_l_ix_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0)); /* R0033's own real MOVE.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x55667788u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u,
          "R0033's own MOVE.L -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 - predecrement's own real effect (R0033)");
}

static void test_move_l_ix_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_ix_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0)); /* R0037's own real MOVE.L (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x33445566u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x33445566u,
          "R0037's own MOVE.L (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row - the "
          "FIRST FOUR-sibling non-collision proof in this project (plain indirect + "
          "postincrement + predecrement + displacement, all coexisting alongside this "
          "Release's own new row)");
    CHECK(cpu.pc == 0x00000014u,
          "R0037's own instruction still advances pc by exactly 4 (its own extension "
          "word), unaffected by this Release's own indexed addressing");
}

static void test_move_l_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_ix_opcode(3, 2));
    am_memory_write16(&memory_b, 0x00000010u, move_l_ix_opcode(3, 2));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[1] = 0x00000004u;
    cpu_b.d[1] = 0x00000004u;
    am_memory_write32(&memory_a, 0x00000108u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000108u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (d8,An,Xn),Dn with identical starting "
          "state are byte-for-byte identical");
}

static void test_move_l_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[7] = 0u;
    cpu_b.d[7] = 0u;
    am_memory_write32(&memory_a, 0x00000100u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000100u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_ix_opcode((unsigned)i, 0); /* base=A0, index=D7=0, disp=0, every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.L (d8,An,Xn),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au && cpu_a.d[2] == 0x0000002Au
              && cpu_a.d[3] == 0x0000002Au,
          "each of the four instructions fetched the same value from the same effective "
          "address (A0 and D7 never change)");
}

/* ===================== MOVE.L Dn,(d8,An,Xn) (R0042) ===================== */

static void test_move_l_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0)); /* dst=A1(base), src=D0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,(0,A1,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - reapplied on the write side");
}

static void test_move_l_dn_ix_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0)); /* dst=A1(base), src=D0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* index=D2, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    cpu.d[0] = 0x12345678u;
    am_memory_write32(&memory, 0x00000100u, 0x99999999u); /* poison at A1 alone: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000010Cu, &stored); /* 0x100 + 8 + 4 = 0x10C */
    CHECK(stored == 0x12345678u, "D0 is stored at A1 + D2(index) + disp8 - the three-term sum");
    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99999999u, "the address held in A1 alone is left untouched");
}

static void test_move_l_dn_ix_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0)); /* index=D2, W size */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage 0x0001 discarded at W size */
    cpu.d[0] = 0xAAAAAAAAu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored); /* 0x104 + (-4) + 0 = 0x100 */
    CHECK(stored == 0xAAAAAAAAu,
          "*** W-SIZED INDEX on write-back: only D2's own low 16 bits are sign-extended "
          "and used - the upper 16 bits are correctly discarded");
}

static void test_move_l_dn_ix_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* SAME D2, L size this time */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;
    cpu.d[0] = 0xAAAAAAAAu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST: the SAME D2 value, with only the size bit "
          "flipped to L, uses the FULL 32-bit value (131068), landing far out of "
          "Memory's own 1024-byte range - the write fails, proving the size bit is "
          "honored on the write-back side too");
}

static void test_move_l_dn_ix_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 0, 0)); /* index=A2, W size */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    cpu.d[0] = 0xBBBBBBBBu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xBBBBBBBBu,
          "an ADDRESS register can also serve as the index on write-back - only A2's "
          "own low 16 bits are sign-extended and used at W size");
}

static void test_move_l_dn_ix_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 1, 0)); /* SAME A2, L size this time */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    cpu.d[0] = 0xBBBBBBBBu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A2 value at L size uses the full 32-bit value, landing far out of "
          "range - the address-register-index mirror of the data-register contrast above");
}

static void test_move_l_dn_ix_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 100)); /* D2=0, L, disp=+100 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000000C0u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x11111111u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000124u, &stored); /* 0xC0 + 0 + 100 = 0x124 */
    CHECK(stored == 0x11111111u, "the positive 8-bit displacement (+100) is added correctly on write-back");
}

static void test_move_l_dn_ix_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, -100)); /* D2=0, L, disp=-100 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000200u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x22222222u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000019Cu, &stored); /* 0x200 + 0 - 100 = 0x19C */
    CHECK(stored == 0x22222222u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT on write-back: a negative d8 "
          "(-100) is sign-extended before being added");
}

static void test_move_l_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0xCAFEBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xCAFEBEEFu,
          "a zero index value and zero displacement stores at A1 alone, the same "
          "address R0026's own plain indirect MOVE.L Dn,(An) would use");
}

static void test_move_l_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged");
}

static void test_move_l_dn_ix_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 (the base) is completely unchanged");
}

static void test_move_l_dn_ix_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0x00000004u;
    cpu.d[0] = 0x01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_l_dn_ix_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero value");
}

static void test_move_l_dn_ix_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero value");
}

static void test_move_l_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,(d8,An,Xn)");
}

static void test_move_l_dn_ix_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(2, 5)); /* dst_an=A2, src=D5 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the base register so the write succeeds */
    cpu.d[3] = 0x00000004u; /* override poison for the index register - a small controlled value */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &stored); /* 0x100 + 4 + 4 = 0x108 */
    CHECK(stored == 0xDEAD0005u, "the value stored is D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(7, 0)); /* dst_an=A7, src=D0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* index=D1, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xABCD1234u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &stored);
    CHECK(stored == 0xABCD1234u, "MOVE.L D0,(4,A7,D1.L) in user mode stores using usp as the base");
}

static void test_move_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &stored);
    CHECK(stored == 0x11223344u, "MOVE.L D0,(4,A7,D1.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0)); /* dst_an=A1, src=D0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x5A5A5A5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &stored); /* 0x100 + usp(4) + 0 */
    CHECK(stored == 0x5A5A5A5Au,
          "A7 used as the INDEX register on write-back still correctly aliases to usp "
          "in user mode - read_address_register reused unchanged at this role again");
}

static void test_move_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x66778899u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &stored); /* 0x100 + ssp(8) + 0 */
    CHECK(stored == 0x66778899u,
          "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_l_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=0, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000003FEu; /* +4 = 1026 > 1024: out of range */
    cpu.d[2] = 0u;
    cpu.d[0] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address WRITE fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_l_dn_ix_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_ix_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "this Release's own destination-mode-110 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_ix_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0)); /* R0026's own real MOVE.L D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x11223344u,
          "R0026's own MOVE.L Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.pc == 0x00000012u, "R0026's own instruction still advances pc by exactly 2");
}

static void test_move_l_dn_ix_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0)); /* R0030's own real MOVE.L D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99887766u,
          "R0030's own MOVE.L Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[1] == 0x00000104u, "A1 is incremented by exactly 4 - postincrement's own real effect (R0030)");
}

static void test_move_l_dn_ix_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0)); /* R0034's own real MOVE.L D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x55667788u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x55667788u,
          "R0034's own MOVE.L Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 4 - predecrement's own real effect (R0034)");
}

static void test_move_l_dn_ix_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_ix_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0)); /* R0038's own real MOVE.L D0,(d16,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x33445566u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x33445566u,
          "R0038's own MOVE.L Dn,(d16,An) (destination mode 101) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-110 table row - "
          "the write-direction mirror of R0041's own four-sibling read-direction proof");
    CHECK(cpu.pc == 0x00000014u, "R0038's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_ix_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_ix_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[1] = 0x00000004u;
    cpu_b.d[1] = 0x00000004u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,(d8,An,Xn) with identical starting "
          "state are byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[7] = 0u;
    cpu_b.d[7] = 0u;
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x10u + i);
        cpu_b.d[i] = (uint32_t)(0x10u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_ix_opcode(0, (unsigned)i); /* base=A0, src=Di, index=D7=0, disp=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.L Dn,(d8,An,Xn) instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint32_t stored = 0;
        am_memory_read32(&memory_a, 0x00000100u, &stored); /* same address every time (A0, D7=0 never change) */
        CHECK(stored == (uint32_t)(0x10u + 3),
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.B (d8,An,Xn),Dn (R0043) ===================== */

static void test_move_b_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (0,A0,D2.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied at byte size");
}

static void test_move_b_ix_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    am_memory_write8(&memory, 0x0000010Cu, 0xABu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0xABu, "D1's own low byte receives the value at A0 + D2(index) + disp8");
}

static void test_move_b_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    cpu.d[1] = 0x9ABCDE00u;
    am_memory_write8(&memory, 0x0000010Cu, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCDEFFu, "D1's own stale upper 24 bits survive; only the low byte changes");
}

static void test_move_b_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu; /* low word -4; upper garbage discarded at W size */
    am_memory_write8(&memory, 0x00000100u, 0x5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x5Au,
          "*** W-SIZED INDEX at byte size: only D2's own low 16 bits are sign-extended and used");
}

static void test_move_b_ix_dn_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* SAME D2, L size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST at byte size: the SAME D2 value at L size "
          "uses the full 32-bit value, landing far out of range - the read fails");
}

static void test_move_b_ix_dn_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "an ADDRESS register can also serve as the index at byte size - only A2's own "
          "low 16 bits are sign-extended and used at W size");
}

static void test_move_b_ix_dn_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A2 value at L size uses the full 32-bit value, landing out of range");
}

static void test_move_b_ix_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 100));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000124u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x11u, "the positive 8-bit displacement (+100) is added correctly at byte size");
}

static void test_move_b_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, -100));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x0000019Cu, 0x22u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x22u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT at byte size: a negative d8 "
          "(-100) is sign-extended before being added");
}

static void test_move_b_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "a zero index value and zero displacement fetches from A0 alone, the same "
          "address R0027's own plain indirect MOVE.B (An),Dn would use");
}

static void test_move_b_ix_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged");
}

static void test_move_b_ix_dn_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000004u;
    am_memory_write8(&memory, 0x00000104u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_b_ix_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_ix_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[1] = 0x9ABCDE00u;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_ix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (d8,An,Xn),Dn");
}

static void test_move_b_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000108u, 0x0Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFu) == 0x0Du, "D5's own low byte receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x5Bu, "MOVE.B (4,A7,D1.L),D0 in user mode uses usp as the base");
}

static void test_move_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000204u, 0x44u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x44u, "MOVE.B (4,A7,D1.L),D0 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0x5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x5Au,
          "A7 used as the INDEX register at byte size still correctly aliases to usp in user mode");
}

static void test_move_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x66u,
          "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* out of range (AM_MEMORY_INTERIM_SIZE = 1024) */
    cpu.d[2] = 0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_b_ix_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a still-reserved shape is rejected, not misdecoded as this Release's own "
          "source-mode-110 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_ix_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_b_ix_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0)); /* R0031's own real MOVE.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "R0031's own MOVE.B (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is incremented by exactly 1 - postincrement's own real effect (R0031)");
}

static void test_move_b_ix_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0)); /* R0035's own real MOVE.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x22u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x22u,
          "R0035's own MOVE.B -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 1 - predecrement's own real effect (R0035)");
}

static void test_move_b_ix_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_ix_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0)); /* R0039's own real MOVE.B (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0x44u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x44u,
          "R0039's own MOVE.B (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row - the "
          "FOUR-sibling non-collision proof at byte size");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_ix_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_ix_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    cpu_a.d[1] = 0x00000004u;
    cpu_b.d[1] = 0x00000004u;
    am_memory_write8(&memory_a, 0x00000108u, 0xDFu);
    am_memory_write8(&memory_b, 0x00000108u, 0xDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (d8,An,Xn),Dn with identical starting "
          "state are byte-for-byte identical");
}

static void test_move_b_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[7] = 0u;
    cpu_b.d[7] = 0u;
    am_memory_write8(&memory_a, 0x00000100u, 0x2Au);
    am_memory_write8(&memory_b, 0x00000100u, 0x2Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_ix_opcode((unsigned)i, 0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.B (d8,An,Xn),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0x2Au && (cpu_a.d[1] & 0xFFu) == 0x2Au
              && (cpu_a.d[2] & 0xFFu) == 0x2Au && (cpu_a.d[3] & 0xFFu) == 0x2Au,
          "each of the four instructions fetched the same value from the same effective address");
}

/* ===================== MOVE.W (d8,An,Xn),Dn (R0043) ===================== */

static void test_move_w_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (0,A0,D2.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied at word size");
}

static void test_move_w_ix_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    am_memory_write16(&memory, 0x0000010Cu, 0xABCDu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0xABCDu, "D1's own low word receives the value at A0 + D2(index) + disp8");
}

static void test_move_w_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    cpu.d[1] = 0x9ABC0000u;
    am_memory_write16(&memory, 0x0000010Cu, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x9ABCFFFFu, "D1's own stale upper 16 bits survive; only the low word changes");
}

static void test_move_w_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;
    am_memory_write16(&memory, 0x00000100u, 0x5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x5A5Au,
          "*** W-SIZED INDEX at word size: only D2's own low 16 bits are sign-extended and used");
}

static void test_move_w_ix_dn_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST at word size: the SAME D2 value at L size "
          "uses the full 32-bit value, landing far out of range - the read fails");
}

static void test_move_w_ix_dn_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "an ADDRESS register can also serve as the index at word size - only A2's own "
          "low 16 bits are sign-extended and used at W size");
}

static void test_move_w_ix_dn_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A2 value at L size uses the full 32-bit value, landing out of range");
}

static void test_move_w_ix_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 100));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000124u, 0x1111u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x1111u, "the positive 8-bit displacement (+100) is added correctly at word size");
}

static void test_move_w_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, -100));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x0000019Cu, 0x2222u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x2222u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT at word size: a negative d8 "
          "(-100) is sign-extended before being added");
}

static void test_move_w_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x3344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3344u,
          "a zero index value and zero displacement fetches from A0 alone, the same "
          "address R0027's own plain indirect MOVE.W (An),Dn would use");
}

static void test_move_w_ix_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged");
}

static void test_move_w_ix_dn_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000004u;
    am_memory_write16(&memory, 0x00000104u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_w_ix_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_ix_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[1] = 0x9ABC0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_ix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_ix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_ix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_ix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_ix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (d8,An,Xn),Dn");
}

static void test_move_w_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write16(&memory, 0x00000108u, 0x000Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFFFu) == 0x000Du, "D5's own low word receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0x5B5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x5B5Bu, "MOVE.W (4,A7,D1.L),D0 in user mode uses usp as the base");
}

static void test_move_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000204u, 0x4444u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x4444u, "MOVE.W (4,A7,D1.L),D0 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0x5A5Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x5A5Au,
          "A7 used as the INDEX register at word size still correctly aliases to usp in user mode");
}

static void test_move_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0x6677u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x6677u,
          "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FFu; /* +2 = 1025 > 1024: out of range */
    cpu.d[2] = 0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_w_ix_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode is rejected, not misdecoded as this Release's own "
          "source-mode-110 fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_ix_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x3344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3344u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_w_ix_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0)); /* R0031's own real MOVE.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "R0031's own MOVE.W (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 - postincrement's own real effect (R0031)");
}

static void test_move_w_ix_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0)); /* R0035's own real MOVE.W -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x2222u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x2222u,
          "R0035's own MOVE.W -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 - predecrement's own real effect (R0035)");
}

static void test_move_w_ix_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_ix_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0)); /* R0039's own real MOVE.W (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0x4455u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x4455u,
          "R0039's own MOVE.W (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row - the "
          "FOUR-sibling non-collision proof at word size");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_ix_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_ix_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[3] = 0x00000100u;
    cpu_b.a[3] = 0x00000100u;
    cpu_a.d[1] = 0x00000004u;
    cpu_b.d[1] = 0x00000004u;
    am_memory_write16(&memory_a, 0x00000108u, 0x9BDFu);
    am_memory_write16(&memory_b, 0x00000108u, 0x9BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (d8,An,Xn),Dn with identical starting "
          "state are byte-for-byte identical");
}

static void test_move_w_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[7] = 0u;
    cpu_b.d[7] = 0u;
    am_memory_write16(&memory_a, 0x00000100u, 0x002Au);
    am_memory_write16(&memory_b, 0x00000100u, 0x002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_ix_opcode((unsigned)i, 0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.W (d8,An,Xn),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0x002Au && (cpu_a.d[1] & 0xFFFFu) == 0x002Au
              && (cpu_a.d[2] & 0xFFFFu) == 0x002Au && (cpu_a.d[3] & 0xFFFFu) == 0x002Au,
          "each of the four instructions fetched the same value from the same effective address");
}

/* ===================== MOVE.B Dn,(d8,An,Xn) (R0044) ===================== */

static void test_move_b_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,(0,A1,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied on the write side at byte size");
}

static void test_move_b_dn_ix_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    cpu.d[0] = 0xABu;
    am_memory_write8(&memory, 0x00000100u, 0x99u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000010Cu, &stored);
    CHECK(stored == 0xABu, "D0's own low byte is stored at A1 + D2(index) + disp8");
    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99u, "the address held in A1 alone is left untouched");
}

static void test_move_b_dn_ix_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;
    cpu.d[0] = 0x5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x5Au,
          "*** W-SIZED INDEX on write-back at byte size: only D2's own low 16 bits "
          "are sign-extended and used");
}

static void test_move_b_dn_ix_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;
    cpu.d[0] = 0x5Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST at byte size: the SAME D2 value at L "
          "size uses the full 32-bit value, landing far out of range - the write fails");
}

static void test_move_b_dn_ix_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    cpu.d[0] = 0x77u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x77u,
          "an ADDRESS register can also serve as the index on write-back at byte size");
}

static void test_move_b_dn_ix_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    cpu.d[0] = 0x77u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A2 value at L size uses the full 32-bit value, landing out of range");
}

static void test_move_b_dn_ix_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 100));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000000C0u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x11u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000124u, &stored);
    CHECK(stored == 0x11u, "the positive 8-bit displacement (+100) is added correctly on write-back");
}

static void test_move_b_dn_ix_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, -100));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000200u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x22u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000019Cu, &stored);
    CHECK(stored == 0x22u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT on write-back at byte size");
}

static void test_move_b_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x33u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "a zero index value and zero displacement stores at A1 alone, the same "
          "address R0028's own plain indirect MOVE.B Dn,(An) would use");
}

static void test_move_b_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged");
}

static void test_move_b_dn_ix_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 (the base) is completely unchanged");
}

static void test_move_b_dn_ix_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0x00000004u;
    cpu.d[0] = 0x01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_b_dn_ix_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x80u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte");
}

static void test_move_b_dn_ix_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x9ABCDE00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte");
}

static void test_move_b_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0xFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x01u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,(d8,An,Xn)");
}

static void test_move_b_dn_ix_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(2, 5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x05u, "the byte stored is D5's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x5Bu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x5Bu, "MOVE.B D0,(4,A7,D1.L) in user mode stores using usp as the base");
}

static void test_move_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x44u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &stored);
    CHECK(stored == 0x44u, "MOVE.B D0,(4,A7,D1.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x5Au,
          "A7 used as the INDEX register on write-back at byte size still correctly "
          "aliases to usp in user mode");
}

static void test_move_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x66u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x66u,
          "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_b_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_b_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000400u; /* out of range (AM_MEMORY_INTERIM_SIZE = 1024) */
    cpu.d[2] = 0u;
    cpu.d[0] = 0xABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address WRITE fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_b_dn_ix_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_ix_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_B_RESERVED_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a still-reserved shape is rejected, not misdecoded as this Release's own "
          "destination-mode-110 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_ix_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.B D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x33u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "R0028's own MOVE.B Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.pc == 0x00000012u, "R0028's own instruction still advances pc by exactly 2");
}

static void test_move_b_dn_ix_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.B D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x77u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x77u,
          "R0032's own MOVE.B Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[1] == 0x00000101u, "A1 is incremented by exactly 1 - postincrement's own real effect (R0032)");
}

static void test_move_b_dn_ix_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.B D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x22u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x22u,
          "R0036's own MOVE.B Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 1 - predecrement's own real effect (R0036)");
}

static void test_move_b_dn_ix_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_ix_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0)); /* R0040's own real MOVE.B D0,(d16,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x44u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x44u,
          "R0040's own MOVE.B Dn,(d16,An) (destination mode 101) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-110 table row - "
          "the FOUR-sibling non-collision proof at byte size, write-direction sibling set");
    CHECK(cpu.pc == 0x00000014u, "R0040's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_ix_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_ix_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[1] = 0x00000004u;
    cpu_b.d[1] = 0x00000004u;
    cpu_a.d[3] = 0xDFu;
    cpu_b.d[3] = 0xDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,(d8,An,Xn) with identical starting "
          "state are byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[7] = 0u;
    cpu_b.d[7] = 0u;
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x10u + i);
        cpu_b.d[i] = (uint32_t)(0x10u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_ix_opcode(0, (unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.B Dn,(d8,An,Xn) instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint8_t stored = 0;
        am_memory_read8(&memory_a, 0x00000100u, &stored);
        CHECK(stored == (uint8_t)(0x10u + 3),
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.W Dn,(d8,An,Xn) (R0044) ===================== */

static void test_move_w_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,(0,A1,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, reapplied on the write side at word size");
}

static void test_move_w_dn_ix_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0x00000008u;
    cpu.d[0] = 0xABCDu;
    am_memory_write16(&memory, 0x00000100u, 0x9999u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000010Cu, &stored);
    CHECK(stored == 0xABCDu, "D0's own low word is stored at A1 + D2(index) + disp8");
    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x9999u, "the address held in A1 alone is left untouched");
}

static void test_move_w_dn_ix_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;
    cpu.d[0] = 0x5A5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x5A5Au,
          "*** W-SIZED INDEX on write-back at word size: only D2's own low 16 bits "
          "are sign-extended and used");
}

static void test_move_w_dn_ix_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[2] = 0x0001FFFCu;
    cpu.d[0] = 0x5A5Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST at word size: the SAME D2 value at L "
          "size uses the full 32-bit value, landing far out of range - the write fails");
}

static void test_move_w_dn_ix_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 0, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    cpu.d[0] = 0x7777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7777u,
          "an ADDRESS register can also serve as the index on write-back at word size");
}

static void test_move_w_dn_ix_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.a[2] = 0x0001FFFCu;
    cpu.d[0] = 0x7777u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A2 value at L size uses the full 32-bit value, landing out of range");
}

static void test_move_w_dn_ix_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 100));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000000C0u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x1111u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000124u, &stored);
    CHECK(stored == 0x1111u, "the positive 8-bit displacement (+100) is added correctly on write-back");
}

static void test_move_w_dn_ix_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, -100));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000200u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x2222u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000019Cu, &stored);
    CHECK(stored == 0x2222u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT on write-back at word size");
}

static void test_move_w_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x3344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3344u,
          "a zero index value and zero displacement stores at A1 alone, the same "
          "address R0028's own plain indirect MOVE.W Dn,(An) would use");
}

static void test_move_w_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (the source) is unchanged");
}

static void test_move_w_dn_ix_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x0001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000100u, "A1 (the base) is completely unchanged");
}

static void test_move_w_dn_ix_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0x00000004u;
    cpu.d[0] = 0x0001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_w_dn_ix_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word");
}

static void test_move_w_dn_ix_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x9ABC0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word");
}

static void test_move_w_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,(d8,An,Xn)");
}

static void test_move_w_dn_ix_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(2, 5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x0005u, "the word stored is D5's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x5B5Bu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x5B5Bu, "MOVE.W D0,(4,A7,D1.L) in user mode stores using usp as the base");
}

static void test_move_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(7, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x4444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &stored);
    CHECK(stored == 0x4444u, "MOVE.W D0,(4,A7,D1.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x5A5Au;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &stored);
    CHECK(stored == 0x5A5Au,
          "A7 used as the INDEX register on write-back at word size still correctly "
          "aliases to usp in user mode");
}

static void test_move_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x6677u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x6677u,
          "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_w_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_w_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x000003FFu; /* +2 = 1025 > 1024: out of range */
    cpu.d[2] = 0u;
    cpu.d[0] = 0xABCDu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address WRITE fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_w_dn_ix_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_ix_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_W_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode is rejected, not misdecoded as this Release's own "
          "destination-mode-110 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_ix_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.W D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x3344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3344u,
          "R0028's own MOVE.W Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.pc == 0x00000012u, "R0028's own instruction still advances pc by exactly 2");
}

static void test_move_w_dn_ix_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.W D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x7777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7777u,
          "R0032's own MOVE.W Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[1] == 0x00000102u, "A1 is incremented by exactly 2 - postincrement's own real effect (R0032)");
}

static void test_move_w_dn_ix_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.W D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x2222u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x2222u,
          "R0036's own MOVE.W Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-110 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 2 - predecrement's own real effect (R0036)");
}

static void test_move_w_dn_ix_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_ix_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0)); /* R0040's own real MOVE.W D0,(d16,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x4455u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x4455u,
          "R0040's own MOVE.W Dn,(d16,An) (destination mode 101) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-110 table row - "
          "the FOUR-sibling non-collision proof at word size, write-direction sibling set");
    CHECK(cpu.pc == 0x00000014u, "R0040's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_ix_opcode(2, 3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_ix_opcode(2, 3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[2] = 0x00000100u;
    cpu_b.a[2] = 0x00000100u;
    cpu_a.d[1] = 0x00000004u;
    cpu_b.d[1] = 0x00000004u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,(d8,An,Xn) with identical starting "
          "state are byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[7] = 0u;
    cpu_b.d[7] = 0u;
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_ix_opcode(0, (unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 7, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.W Dn,(d8,An,Xn) instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint16_t stored = 0;
        am_memory_read16(&memory_a, 0x00000100u, &stored);
        CHECK(stored == (uint16_t)(0x1000u + 3),
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.L (xxx).W,Dn (R0045) ===================== */

static void test_move_l_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_move_l_aw_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x12345678u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x12345678u,
          "D1 receives the value at the address given DIRECTLY by the extension word - "
          "no register is read or added at all");
}

static void test_move_l_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, THE DEFINING REAL-HARDWARE FACT OF ABSOLUTE SHORT: an "
          "extension word with its own top bit set (0x8000) sign-extends to a HIGH "
          "32-bit address (0xFFFF8000), not a low one (0x00008000) - proven via a "
          "directed failure, since 0xFFFF8000 is far outside this project's own "
          "1024-byte interim Memory (if sign-extension were wrongly implemented as "
          "zero-extension, this read would incorrectly SUCCEED instead)");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000000u, 0xCAFEBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xCAFEBEEFu, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_move_l_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_aw_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_aw_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_aw_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_aw_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (xxx).W,Dn");
}

static void test_move_l_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 0xCAFEF00Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* +4 = 1026 > 1024: out of range */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_l_aw_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/000 absolute-short fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_aw_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u,
          "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000012u, "R0025's own instruction still advances pc by exactly 2");
}

static void test_move_l_aw_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x99887766u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u,
          "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 - postincrement's own real effect (R0029)");
}

static void test_move_l_aw_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0)); /* R0033's own real MOVE.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x55667788u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u,
          "R0033's own MOVE.L -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 - predecrement's own real effect (R0033)");
}

static void test_move_l_aw_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0)); /* R0037's own real MOVE.L (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x33445566u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x33445566u,
          "R0037's own MOVE.L (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000014u, "R0037's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_aw_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_aw_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0)); /* R0041's own real MOVE.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x778899AAu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x778899AAu,
          "R0041's own MOVE.L (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row - "
          "the FIRST FIVE-sibling non-collision proof in this project (plain indirect + "
          "postincrement + predecrement + displacement + indexed, all coexisting "
          "alongside this Release's own new row)");
    CHECK(cpu.pc == 0x00000014u, "R0041's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write32(&memory_a, 0x00000100u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000100u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (xxx).W,Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_l_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000100u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_aw_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.L (xxx).W,Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au && cpu_a.d[2] == 0x0000002Au
              && cpu_a.d[3] == 0x0000002Au,
          "each of the four instructions fetched the same value from the same fixed "
          "absolute address");
}

/* ===================== MOVE.L Dn,(xxx).W (R0046) ===================== */

static void test_move_l_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_move_l_dn_aw_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x12345678u,
          "the address given DIRECTLY by the extension word receives D1's own value - "
          "no register is read or added at all");
}

static void test_move_l_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x12345678u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION re-verified on the WRITE side: an extension word with its "
          "own top bit set (0x8000) sign-extends to a HIGH 32-bit address (0xFFFF8000), "
          "not a low one (0x00008000) - proven via a directed failure, since 0xFFFF8000 "
          "is far outside this project's own 1024-byte interim Memory");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xCAFEBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &stored);
    CHECK(stored == 0xCAFEBEEFu, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_move_l_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u, "D1 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_l_dn_aw_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative moved value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved value");
}

static void test_move_l_dn_aw_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved value");
}

static void test_move_l_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,(xxx).W");
}

static void test_move_l_dn_aw_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(5)); /* src=D5 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xCAFEF00Du;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xCAFEF00Du, "the effective address receives D5's own value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xCAFEF00Du
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "D5 (the source) is unchanged, every other D register is unchanged too");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, on EITHER side of this instruction");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_dn_aw_opcode(1)); /* opcode ends at 0x400: reading pc+2 (0x400) is out of range */
    cpu.pc = 0x000003FEu;
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_l_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* +4 = 1026 > 1024: out of range */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address write fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write32 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_l_dn_aw_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_aw_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "this Release's own destination-mode-111/register-000 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_aw_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0)); /* R0026's own real MOVE.L D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x11223344u,
          "R0026's own MOVE.L Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0026's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_l_dn_aw_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0)); /* R0030's own real MOVE.L D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99887766u,
          "R0030's own MOVE.L Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[1] == 0x00000104u, "A1 is incremented by exactly 4 - postincrement's own real effect (R0030)");
}

static void test_move_l_dn_aw_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0)); /* R0034's own real MOVE.L D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x55667788u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x55667788u,
          "R0034's own MOVE.L Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 4 - predecrement's own real effect (R0034)");
}

static void test_move_l_dn_aw_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0)); /* R0038's own real MOVE.L D0,(8,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x33445566u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x33445566u,
          "R0038's own MOVE.L Dn,(d16,An) (destination mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000014u, "R0038's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_dn_aw_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_aw_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0)); /* R0042's own real MOVE.L D0,(0,A1,D2.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, distinct from source D0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x778899AAu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x778899AAu,
          "R0042's own MOVE.L Dn,(d8,An,Xn) (destination mode 110) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-111/000 table row - "
          "the FIRST FIVE-sibling non-collision proof on the WRITE side (plain indirect + "
          "postincrement + predecrement + displacement + indexed, all coexisting alongside "
          "this Release's own new row)");
    CHECK(cpu.pc == 0x00000014u, "R0042's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_aw_opcode((unsigned)i); /* MOVE.L Di,(0x100).W, same address every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.L Dn,(xxx).W instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint32_t stored = 0;
        am_memory_read32(&memory_a, 0x00000100u, &stored); /* same address every time */
        CHECK(stored == (uint32_t)(0x1000u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.B (xxx).W,Dn (R0047) ===================== */

static void test_move_b_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_move_b_aw_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x7Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x7Au, "D1's own low byte receives the byte at the effective address");
}

static void test_move_b_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCDDu;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC11u, "D1's own stale upper 24 bits are preserved, only the low byte changes");
}

static void test_move_b_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: sign-extends to 0xFFFF8000 */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION re-verified at byte size: an extension word with its own top "
          "bit set (0x8000) sign-extends to a HIGH 32-bit address (0xFFFF8000), far outside "
          "this project's own 1024-byte interim Memory");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_aw_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched byte");
}

static void test_move_b_aw_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFF00u;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched byte");
}

static void test_move_b_aw_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_aw_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_aw_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (xxx).W,Dn");
}

static void test_move_b_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 0x42u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFu) == 0x42u, "D5's own low byte receives the fetched byte");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own stale upper bits are preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index register "
          "to read or write at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* address 1024, one past the last valid byte (0..1023) */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_b_aw_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/000 absolute-short byte fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_aw_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_b_aw_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0)); /* R0031's own real MOVE.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x66u,
          "R0031's own MOVE.B (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is incremented by exactly 1 - postincrement's own byte-size effect (R0031)");
}

static void test_move_b_aw_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0)); /* R0035's own real MOVE.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x55u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x55u,
          "R0035's own MOVE.B -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 1 - predecrement's own byte-size effect (R0035)");
}

static void test_move_b_aw_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0)); /* R0039's own real MOVE.B (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0x44u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x44u,
          "R0039's own MOVE.B (d16,An),Dn (source mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_aw_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_aw_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0)); /* R0043's own real MOVE.B (0,A0,D2.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0043's own MOVE.B (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row - the "
          "FIRST FIVE-sibling non-collision proof against the byte/word-READ sibling set "
          "(R0027 + R0031 + R0035 + R0039 + R0043, a DIFFERENT set than R0045's own "
          "`.L`-read five-sibling proof)");
    CHECK(cpu.pc == 0x00000014u, "R0043's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write8(&memory_a, 0x00000100u, 0x9Bu);
    am_memory_write8(&memory_b, 0x00000100u, 0x9Bu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_move_b_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0x2Au);
    am_memory_write8(&memory_b, 0x00000100u, 0x2Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_aw_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.B (xxx).W,Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0x2Au && (cpu_a.d[1] & 0xFFu) == 0x2Au && (cpu_a.d[2] & 0xFFu) == 0x2Au
              && (cpu_a.d[3] & 0xFFu) == 0x2Au,
          "each of the four instructions fetched the same value from the same fixed absolute address");
}

/* ===================== MOVE.W (xxx).W,Dn (R0047) ===================== */

static void test_move_w_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_move_w_aw_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x7A5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7A5Bu, "D1's own low word receives the word at the effective address");
}

static void test_move_w_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCDDu;
    am_memory_write16(&memory, 0x00000100u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB1122u, "D1's own stale upper 16 bits are preserved, only the low word changes");
}

static void test_move_w_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: sign-extends to 0xFFFF8000 */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION re-verified at word size: an extension word with its own top "
          "bit set (0x8000) sign-extends to a HIGH 32-bit address (0xFFFF8000), far outside "
          "this project's own 1024-byte interim Memory");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_aw_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) fetched word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched word");
}

static void test_move_w_aw_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched word");
}

static void test_move_w_aw_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_aw_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_aw_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_aw_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_aw_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (xxx).W,Dn");
}

static void test_move_w_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 0x4242u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFFFu) == 0x4242u, "D5's own low word receives the fetched word");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own stale upper bits are preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index register "
          "to read or write at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FFu); /* +2 = 1025 > 1024: out of range */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_w_aw_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, unrelated size field) is rejected, "
          "not misdecoded as this Release's own mode-111/000 absolute-short word fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_aw_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_w_aw_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0)); /* R0031's own real MOVE.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x6666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x6666u,
          "R0031's own MOVE.W (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 - postincrement's own word-size effect (R0031)");
}

static void test_move_w_aw_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0)); /* R0035's own real MOVE.W -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x5555u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x5555u,
          "R0035's own MOVE.W -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 - predecrement's own word-size effect (R0035)");
}

static void test_move_w_aw_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0)); /* R0039's own real MOVE.W (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0x4444u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x4444u,
          "R0039's own MOVE.W (d16,An),Dn (source mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_aw_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_aw_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0)); /* R0043's own real MOVE.W (0,A0,D2.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x3333u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3333u,
          "R0043's own MOVE.W (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row - the "
          "FIRST FIVE-sibling non-collision proof at word size against the byte/word-READ "
          "sibling set (R0027 + R0031 + R0035 + R0039 + R0043)");
    CHECK(cpu.pc == 0x00000014u, "R0043's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write16(&memory_a, 0x00000100u, 0x9BDFu);
    am_memory_write16(&memory_b, 0x00000100u, 0x9BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_move_w_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0x002Au);
    am_memory_write16(&memory_b, 0x00000100u, 0x002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_aw_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.W (xxx).W,Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0x002Au && (cpu_a.d[1] & 0xFFFFu) == 0x002Au
              && (cpu_a.d[2] & 0xFFFFu) == 0x002Au && (cpu_a.d[3] & 0xFFFFu) == 0x002Au,
          "each of the four instructions fetched the same value from the same fixed absolute address");
}

/* ===================== MOVE.B Dn,(xxx).W (R0048) ===================== */

static void test_move_b_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_move_b_dn_aw_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;
    am_memory_write8(&memory, 0x00000101u, 0x99u); /* neighboring byte: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu, "D1's own low byte is stored at the address given directly by the extension word");
    am_memory_read8(&memory, 0x00000101u, &stored);
    CHECK(stored == 0x99u, "the neighboring byte is left untouched - only one byte is written");
}

static void test_move_b_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: sign-extends to 0xFFFF8000 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION re-verified on the byte-size WRITE side: an extension word "
          "with its own top bit set (0x8000) sign-extends to a HIGH 32-bit address "
          "(0xFFFF8000), far outside this project's own 1024-byte interim Memory");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u, "D1 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_b_dn_aw_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) moved byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved byte");
}

static void test_move_b_dn_aw_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFF00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved byte");
}

static void test_move_b_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000FFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,(xxx).W");
}

static void test_move_b_dn_aw_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(5)); /* src=D5 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0x00000042u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x42u, "the effective address receives D5's own low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0x00000042u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "D5 (the source) is unchanged, every other D register is unchanged too");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, on EITHER side of this instruction");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_dn_aw_opcode(1)); /* opcode ends at 0x400: reading pc+2 (0x400) is out of range */
    cpu.pc = 0x000003FEu;
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_b_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* address 1024, one past the last valid byte (0..1023) */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address write fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write8 checks bounds before "
          "writing, so the failed write left no partial trace");
}

static void test_move_b_dn_aw_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_aw_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, unrelated size field) is rejected, "
          "not misdecoded as this Release's own destination-mode-111/register-000 byte store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_aw_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.B D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000077u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x77u,
          "R0028's own MOVE.B Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0028's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_b_dn_aw_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.B D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000066u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x66u,
          "R0032's own MOVE.B Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[1] == 0x00000101u, "A1 is incremented by exactly 1 - postincrement's own byte-size effect (R0032)");
}

static void test_move_b_dn_aw_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.B D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x00000055u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x55u,
          "R0036's own MOVE.B Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 1 - predecrement's own byte-size effect (R0036)");
}

static void test_move_b_dn_aw_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0)); /* R0040's own real MOVE.B D0,(8,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000044u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x44u,
          "R0040's own MOVE.B Dn,(d16,An) (destination mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000014u, "R0040's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_dn_aw_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_aw_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0)); /* R0044's own real MOVE.B D0,(0,A1,D2.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, distinct from source D0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00000033u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "R0044's own MOVE.B Dn,(d8,An,Xn) (destination mode 110) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-111/000 table row - "
          "the FIRST FIVE-sibling non-collision proof against the byte/word-WRITE sibling "
          "set (R0028 + R0032 + R0036 + R0040 + R0044)");
    CHECK(cpu.pc == 0x00000014u, "R0044's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x0000009Bu;
    cpu_b.d[3] = 0x0000009Bu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x10u + i);
        cpu_b.d[i] = (uint32_t)(0x10u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_aw_opcode((unsigned)i); /* MOVE.B Di,(0x100).W, same address every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.B Dn,(xxx).W instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint8_t stored = 0;
        am_memory_read8(&memory_a, 0x00000100u, &stored); /* same address every time */
        CHECK(stored == (uint8_t)(0x10u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.W Dn,(xxx).W (R0048) ===================== */

static void test_move_w_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_move_w_dn_aw_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;
    am_memory_write16(&memory, 0x00000102u, 0x9999u); /* neighboring word: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7A5Bu, "D1's own low word is stored at the address given directly by the extension word");
    am_memory_read16(&memory, 0x00000102u, &stored);
    CHECK(stored == 0x9999u, "the neighboring word is left untouched - only one word is written");
}

static void test_move_w_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: sign-extends to 0xFFFF8000 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION re-verified on the word-size WRITE side: an extension word "
          "with its own top bit set (0x8000) sign-extends to a HIGH 32-bit address "
          "(0xFFFF8000), far outside this project's own 1024-byte interim Memory");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u, "D1 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_w_dn_aw_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_aw_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) moved word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved word");
}

static void test_move_w_dn_aw_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_aw_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved word");
}

static void test_move_w_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,(xxx).W");
}

static void test_move_w_dn_aw_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(5)); /* src=D5 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0x00004242u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x4242u, "the effective address receives D5's own low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0x00004242u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "D5 (the source) is unchanged, every other D register is unchanged too");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, on EITHER side of this instruction");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_dn_aw_opcode(1)); /* opcode ends at 0x400: reading pc+2 (0x400) is out of range */
    cpu.pc = 0x000003FEu;
    cpu.d[1] = 0x00007A5Bu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_w_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FFu); /* +2 = 1025 > 1024: out of range */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address write fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write16 checks bounds before "
          "writing, so the failed write left no partial trace");
}

static void test_move_w_dn_aw_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.W D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00007777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7777u,
          "R0028's own MOVE.W Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0028's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_w_dn_aw_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.W D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00006666u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x6666u,
          "R0032's own MOVE.W Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[1] == 0x00000102u, "A1 is incremented by exactly 2 - postincrement's own word-size effect (R0032)");
}

static void test_move_w_dn_aw_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.W D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x00005555u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x5555u,
          "R0036's own MOVE.W Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 2 - predecrement's own word-size effect (R0036)");
}

static void test_move_w_dn_aw_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0)); /* R0040's own real MOVE.W D0,(8,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00004444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x4444u,
          "R0040's own MOVE.W Dn,(d16,An) (destination mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/000 table row");
    CHECK(cpu.pc == 0x00000014u, "R0040's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_dn_aw_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_aw_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0)); /* R0044's own real MOVE.W D0,(0,A1,D2.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, distinct from source D0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00003333u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3333u,
          "R0044's own MOVE.W Dn,(d8,An,Xn) (destination mode 110) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-111/000 table row - "
          "the FIRST FIVE-sibling non-collision proof at word size against the byte/word-"
          "WRITE sibling set (R0028 + R0032 + R0036 + R0040 + R0044)");
    CHECK(cpu.pc == 0x00000014u, "R0044's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x00009BDFu;
    cpu_b.d[3] = 0x00009BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_aw_opcode((unsigned)i); /* MOVE.W Di,(0x100).W, same address every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.W Dn,(xxx).W instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    {
        uint16_t stored = 0;
        am_memory_read16(&memory_a, 0x00000100u, &stored); /* same address every time */
        CHECK(stored == (uint16_t)(0x1000u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.L (xxx).L,Dn (R0049) ===================== */

static void test_move_l_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u); /* absolute address = 0x100, full 32 bits */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L ($100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus FOUR bytes forming the 32-bit "
          "absolute address, a NEW advancement amount never used before in this project");
}

static void test_move_l_al_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x12345678u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x12345678u,
          "D1 receives the value at the address given DIRECTLY by the two extension "
          "words, combined as a single big-endian 32-bit read - no register is read or "
          "added at all");
}

static void test_move_l_al_dn_no_sign_extension_needed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_no_sign_extension_needed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    /* address word 0x8000_0100 - top bit set, but this is Absolute LONG: no sign-extension,
     * the full 32-bit value IS the address directly. Use a small, in-range address instead
     * of the historically-real top-half-of-memory address, since this project's own interim
     * Memory is only 1024 bytes - the point is that the read SUCCEEDS using the value as-is. */
    am_memory_write32(&memory, 0x00000012u, 0x00000200u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000200u, 0xCAFEBEEFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xCAFEBEEFu,
          "*** NO SIGN-EXTENSION, unlike every Absolute Short handler (R0045-R0048): the "
          "32-bit extension-word value read directly IS the address, with no sign-extend "
          "step of any kind");
}

static void test_move_l_al_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000000u, 0xDEADF00Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xDEADF00Du, "an extension-word value of 0x00000000 correctly addresses address 0");
}

static void test_move_l_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_al_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_al_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_al_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_al_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (xxx).L,Dn");
}

static void test_move_l_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 0xCAFEF00Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, move_l_al_opcode(1));
    cpu.pc = 0x000003FCu; /* opcode ends at 0x3FE; reading 4 bytes at pc+2 (0x3FE..0x401) exceeds 1024 */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when pc+2..pc+5 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FEu); /* +4 = 1026 > 1024: out of range */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_l_al_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/001 absolute-long fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_al_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u,
          "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000012u, "R0025's own instruction still advances pc by exactly 2");
}

static void test_move_l_al_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x99887766u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u,
          "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 - postincrement's own real effect (R0029)");
}

static void test_move_l_al_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0)); /* R0033's own real MOVE.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x55667788u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u,
          "R0033's own MOVE.L -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 - predecrement's own real effect (R0033)");
}

static void test_move_l_al_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0)); /* R0037's own real MOVE.L (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x33445566u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x33445566u,
          "R0037's own MOVE.L (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0037's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_al_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0)); /* R0041's own real MOVE.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x778899AAu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x778899AAu,
          "R0041's own MOVE.L (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0041's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_al_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_al_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1)); /* R0045's own real MOVE.L (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0xABCDEF01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xABCDEF01u,
          "R0045's own MOVE.L (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/001 "
          "table row - the FIRST SIX-sibling non-collision proof in this project (plain "
          "indirect + postincrement + predecrement + displacement + indexed + absolute "
          "short, all coexisting alongside this Release's own new row)");
    CHECK(cpu.pc == 0x00000014u, "R0045's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write32(&memory_a, 0x00000100u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000100u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (xxx).L,Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_l_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000100u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_al_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.L (xxx).L,Dn instructions (pc advancing by 6 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au && cpu_a.d[2] == 0x0000002Au
              && cpu_a.d[3] == 0x0000002Au,
          "each of the four instructions fetched the same value from the same fixed "
          "absolute address");
}

/* ===================== MOVE.L Dn,(xxx).L (R0050) ===================== */

static void test_move_l_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D1,$100.L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus FOUR bytes forming the 32-bit "
          "absolute address");
}

static void test_move_l_dn_al_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x12345678u,
          "the address given DIRECTLY by the two extension words (read as one 32-bit "
          "big-endian value) receives D1's own value - no register is read or added "
          "at all");
}

static void test_move_l_dn_al_no_sign_extension_needed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_no_sign_extension_needed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    /* address word 0x00000200 - small, in-range; the point is confirming the value is used
     * AS-IS with no sign-extend step, reapplying R0049's own confirmation-test shape on
     * the write side */
    am_memory_write32(&memory, 0x00000012u, 0x00000200u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xCAFEBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &stored);
    CHECK(stored == 0xCAFEBEEFu,
          "*** NO SIGN-EXTENSION, re-verified on the write side: the 32-bit extension-"
          "word value read directly IS the write address, with no sign-extend step");
}

static void test_move_l_dn_al_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xDEADF00Du;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &stored);
    CHECK(stored == 0xDEADF00Du, "an extension-word value of 0x00000000 correctly addresses address 0");
}

static void test_move_l_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u, "D1 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_l_dn_al_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_al_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative moved value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved value");
}

static void test_move_l_dn_al_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_al_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved value");
}

static void test_move_l_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L Dn,(xxx).L");
}

static void test_move_l_dn_al_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(5)); /* src=D5 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0xCAFEF00Du;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xCAFEF00Du, "the effective address receives D5's own value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xCAFEF00Du
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "D5 (the source) is unchanged, every other D register is unchanged too");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, on EITHER side of this instruction");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, move_l_dn_al_opcode(1));
    cpu.pc = 0x000003FCu; /* opcode ends at 0x3FE; reading 4 bytes at pc+2 (0x3FE..0x401) exceeds 1024 */
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when pc+2..pc+5 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_l_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_l_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FEu); /* +4 = 1026 > 1024: out of range */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x12345678u;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word read SUCCEEDS but the effective-address write fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "address word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write32 checks bounds before "
          "writing any byte, so the failed write left no partial trace");
}

static void test_move_l_dn_al_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_dn_al_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "this Release's own destination-mode-111/register-001 store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_dn_al_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ai_opcode(1, 0)); /* R0026's own real MOVE.L D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x11223344u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x11223344u,
          "R0026's own MOVE.L Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0026's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_l_dn_al_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pi_opcode(1, 0)); /* R0030's own real MOVE.L D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x99887766u,
          "R0030's own MOVE.L Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[1] == 0x00000104u, "A1 is incremented by exactly 4 - postincrement's own real effect (R0030)");
}

static void test_move_l_dn_al_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_pd_opcode(1, 0)); /* R0034's own real MOVE.L D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000104u;
    cpu.d[0] = 0x55667788u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x55667788u,
          "R0034's own MOVE.L Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 4 - predecrement's own real effect (R0034)");
}

static void test_move_l_dn_al_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_di_opcode(1, 0)); /* R0038's own real MOVE.L D0,(8,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x33445566u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x33445566u,
          "R0038's own MOVE.L Dn,(d16,An) (destination mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0038's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_dn_al_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_ix_opcode(1, 0)); /* R0042's own real MOVE.L D0,(0,A1,D2.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, distinct from source D0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x778899AAu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x778899AAu,
          "R0042's own MOVE.L Dn,(d8,An,Xn) (destination mode 110) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0042's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_dn_al_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0;

    printf("test_move_l_dn_al_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_dn_aw_opcode(0)); /* R0046's own real MOVE.L D0,(xxx).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xABCDEF01u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABCDEF01u,
          "R0046's own MOVE.L Dn,(xxx).W (destination mode 111, register 000) still "
          "decodes to its own real effect, unaffected by this Release's own new "
          "mode-111/001 table row - the FIRST SIX-sibling non-collision proof on the "
          "WRITE side (plain indirect + postincrement + predecrement + displacement + "
          "indexed + absolute short, all coexisting alongside this Release's own new row)");
    CHECK(cpu.pc == 0x00000014u, "R0046's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.L Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical, including the stored memory content");
}

static void test_move_l_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_dn_al_opcode((unsigned)i); /* MOVE.L Di,$100.L, same address every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.L Dn,(xxx).L instructions (pc advancing by 6 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    {
        uint32_t stored = 0;
        am_memory_read32(&memory_a, 0x00000100u, &stored); /* same address every time */
        CHECK(stored == (uint32_t)(0x1000u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.B (xxx).L,Dn (R0051) ===================== */

static void test_move_b_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B $100.L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus FOUR bytes forming the 32-bit "
          "absolute address");
}

static void test_move_b_al_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x7Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x7Au, "D1's own low byte receives the byte at the effective address");
}

static void test_move_b_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCDDu;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC11u, "D1's own stale upper 24 bits are preserved, only the low byte changes");
}

static void test_move_b_al_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched byte");
}

static void test_move_b_al_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFF00u;
    am_memory_write8(&memory, 0x00000100u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched byte");
}

static void test_move_b_al_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_al_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_al_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (xxx).L,Dn");
}

static void test_move_b_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 0x42u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFu) == 0x42u, "D5's own low byte receives the fetched byte");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own stale upper bits are preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index register "
          "to read or write at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, move_b_al_opcode(1));
    cpu.pc = 0x000003FCu; /* opcode ends at 0x3FE; reading 4 bytes at pc+2 (0x3FE..0x401) exceeds 1024 */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when pc+2..pc+5 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* address 1024, one past the last valid byte (0..1023) */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_b_al_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/001 absolute-long byte fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_al_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_b_al_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0)); /* R0031's own real MOVE.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x66u,
          "R0031's own MOVE.B (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is incremented by exactly 1 - postincrement's own byte-size effect (R0031)");
}

static void test_move_b_al_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0)); /* R0035's own real MOVE.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x55u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x55u,
          "R0035's own MOVE.B -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 1 - predecrement's own byte-size effect (R0035)");
}

static void test_move_b_al_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0)); /* R0039's own real MOVE.B (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0x44u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x44u,
          "R0039's own MOVE.B (d16,An),Dn (source mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_al_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0)); /* R0043's own real MOVE.B (0,A0,D2.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0043's own MOVE.B (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0043's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_al_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_al_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1)); /* R0047's own real MOVE.B (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x22u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x22u,
          "R0047's own MOVE.B (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/001 "
          "table row - the FIRST SEVEN-sibling non-collision proof in this project (plain "
          "indirect + postincrement + predecrement + displacement + indexed + absolute "
          "short byte, all coexisting alongside this Release's own new row)");
    CHECK(cpu.pc == 0x00000014u, "R0047's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write8(&memory_a, 0x00000100u, 0x9Bu);
    am_memory_write8(&memory_b, 0x00000100u, 0x9Bu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_move_b_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0x2Au);
    am_memory_write8(&memory_b, 0x00000100u, 0x2Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_al_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.B (xxx).L,Dn instructions (pc advancing by 6 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0x2Au && (cpu_a.d[1] & 0xFFu) == 0x2Au && (cpu_a.d[2] & 0xFFu) == 0x2Au
              && (cpu_a.d[3] & 0xFFu) == 0x2Au,
          "each of the four instructions fetched the same value from the same fixed absolute address");
}

/* ===================== MOVE.W (xxx).L,Dn (R0051) ===================== */

static void test_move_w_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W $100.L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus FOUR bytes forming the 32-bit "
          "absolute address");
}

static void test_move_w_al_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x7A5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7A5Bu, "D1's own low word receives the word at the effective address");
}

static void test_move_w_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCDDu;
    am_memory_write16(&memory, 0x00000100u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB1122u, "D1's own stale upper 16 bits are preserved, only the low word changes");
}

static void test_move_w_al_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) fetched word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched word");
}

static void test_move_w_al_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched word");
}

static void test_move_w_al_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_al_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_al_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_al_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_al_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (xxx).L,Dn");
}

static void test_move_w_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 0x4242u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFFFu) == 0x4242u, "D5's own low word receives the fetched word");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own stale upper bits are preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index register "
          "to read or write at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, move_w_al_opcode(1));
    cpu.pc = 0x000003FCu; /* opcode ends at 0x3FE; reading 4 bytes at pc+2 (0x3FE..0x401) exceeds 1024 */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when pc+2..pc+5 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FFu); /* +2 = 1025 > 1024: out of range */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_w_al_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, unrelated size field) is rejected, "
          "not misdecoded as this Release's own mode-111/001 absolute-long word fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_al_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_w_al_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0)); /* R0031's own real MOVE.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x6666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x6666u,
          "R0031's own MOVE.W (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 - postincrement's own word-size effect (R0031)");
}

static void test_move_w_al_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0)); /* R0035's own real MOVE.W -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x5555u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x5555u,
          "R0035's own MOVE.W -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 - predecrement's own word-size effect (R0035)");
}

static void test_move_w_al_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0)); /* R0039's own real MOVE.W (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0x4444u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x4444u,
          "R0039's own MOVE.W (d16,An),Dn (source mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_al_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0)); /* R0043's own real MOVE.W (0,A0,D2.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x3333u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3333u,
          "R0043's own MOVE.W (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0043's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_al_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_al_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1)); /* R0047's own real MOVE.W (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x1234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x1234u,
          "R0047's own MOVE.W (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/001 "
          "table row - the FIRST SEVEN-sibling non-collision proof at word size against "
          "the byte/word-READ sibling set PLUS Absolute Short's own real rows");
    CHECK(cpu.pc == 0x00000014u, "R0047's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write16(&memory_a, 0x00000100u, 0x9BDFu);
    am_memory_write16(&memory_b, 0x00000100u, 0x9BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_move_w_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0x002Au);
    am_memory_write16(&memory_b, 0x00000100u, 0x002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_al_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.W (xxx).L,Dn instructions (pc advancing by 6 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0x002Au && (cpu_a.d[1] & 0xFFFFu) == 0x002Au
              && (cpu_a.d[2] & 0xFFFFu) == 0x002Au && (cpu_a.d[3] & 0xFFFFu) == 0x002Au,
          "each of the four instructions fetched the same value from the same fixed absolute address");
}

/* ===================== MOVE.B Dn,(xxx).L (R0052) ===================== */

static void test_move_b_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D1,$100.L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus FOUR bytes forming the 32-bit "
          "absolute address");
}

static void test_move_b_dn_al_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;
    am_memory_write8(&memory, 0x00000101u, 0x99u); /* neighboring byte: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0xABu, "D1's own low byte is stored at the address given directly by the two extension words");
    am_memory_read8(&memory, 0x00000101u, &stored);
    CHECK(stored == 0x99u, "the neighboring byte is left untouched - only one byte is written");
}

static void test_move_b_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u, "D1 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_b_dn_al_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_al_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) moved byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved byte");
}

static void test_move_b_dn_al_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_al_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFF00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved byte");
}

static void test_move_b_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000FFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B Dn,(xxx).L");
}

static void test_move_b_dn_al_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(5)); /* src=D5 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0x00000042u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x42u, "the effective address receives D5's own low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0x00000042u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "D5 (the source) is unchanged, every other D register is unchanged too");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, on EITHER side of this instruction");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, move_b_dn_al_opcode(1));
    cpu.pc = 0x000003FCu; /* opcode ends at 0x3FE; reading 4 bytes at pc+2 (0x3FE..0x401) exceeds 1024 */
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when pc+2..pc+5 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_b_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_b_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* address 1024, one past the last valid byte (0..1023) */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000ABu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word read SUCCEEDS but the effective-address write fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "address word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write8 checks bounds before "
          "writing, so the failed write left no partial trace");
}

static void test_move_b_dn_al_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_dn_al_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, not misdecoded as "
          "this Release's own destination-mode-111/register-001 byte store");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_dn_al_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.B D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000077u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x77u,
          "R0028's own MOVE.B Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0028's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_b_dn_al_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.B D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000066u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x66u,
          "R0032's own MOVE.B Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[1] == 0x00000101u, "A1 is incremented by exactly 1 - postincrement's own byte-size effect (R0032)");
}

static void test_move_b_dn_al_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.B D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000101u;
    cpu.d[0] = 0x00000055u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x55u,
          "R0036's own MOVE.B Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 1 - predecrement's own byte-size effect (R0036)");
}

static void test_move_b_dn_al_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_di_opcode(1, 0)); /* R0040's own real MOVE.B D0,(8,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00000044u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x44u,
          "R0040's own MOVE.B Dn,(d16,An) (destination mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0040's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_dn_al_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_ix_opcode(1, 0)); /* R0044's own real MOVE.B D0,(0,A1,D2.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, distinct from source D0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00000033u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x33u,
          "R0044's own MOVE.B Dn,(d8,An,Xn) (destination mode 110) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0044's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_dn_al_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t stored = 0;

    printf("test_move_b_dn_al_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_dn_aw_opcode(0)); /* R0048's own real MOVE.B D0,(xxx).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000022u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x22u,
          "R0048's own MOVE.B Dn,(xxx).W (destination mode 111, register 000) still "
          "decodes to its own real effect, unaffected by this Release's own new "
          "mode-111/001 table row - the FIRST SEVEN-sibling non-collision proof on the "
          "WRITE side (plain indirect + postincrement + predecrement + displacement + "
          "indexed + absolute short byte, all coexisting alongside this Release's own "
          "new row)");
    CHECK(cpu.pc == 0x00000014u, "R0048's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x0000009Bu;
    cpu_b.d[3] = 0x0000009Bu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.B Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical, including the stored memory content");
}

static void test_move_b_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x10u + i);
        cpu_b.d[i] = (uint32_t)(0x10u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_dn_al_opcode((unsigned)i); /* MOVE.B Di,$100.L, same address every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.B Dn,(xxx).L instructions (pc advancing by 6 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    {
        uint8_t stored = 0;
        am_memory_read8(&memory_a, 0x00000100u, &stored); /* same address every time */
        CHECK(stored == (uint8_t)(0x10u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.W Dn,(xxx).L (R0052) ===================== */

static void test_move_w_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D1,$100.L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus FOUR bytes forming the 32-bit "
          "absolute address");
}

static void test_move_w_dn_al_stores_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_stores_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;
    am_memory_write16(&memory, 0x00000102u, 0x9999u); /* neighboring word: must NOT be overwritten */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7A5Bu, "D1's own low word is stored at the address given directly by the two extension words");
    am_memory_read16(&memory, 0x00000102u, &stored);
    CHECK(stored == 0x9999u, "the neighboring word is left untouched - only one word is written");
}

static void test_move_w_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x99887766u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u, "D1 (the source) is unchanged - MOVE never modifies its own source");
}

static void test_move_w_dn_al_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_al_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) moved word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero moved word");
}

static void test_move_w_dn_al_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_al_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero moved word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero moved word");
}

static void test_move_w_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W Dn,(xxx).L");
}

static void test_move_w_dn_al_targets_correct_registers_and_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_targets_correct_registers_and_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(5)); /* src=D5 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0x00004242u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x4242u, "the effective address receives D5's own low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0x00004242u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "D5 (the source) is unchanged, every other D register is unchanged too");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, on EITHER side of this instruction");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, move_w_dn_al_opcode(1));
    cpu.pc = 0x000003FCu; /* opcode ends at 0x3FE; reading 4 bytes at pc+2 (0x3FE..0x401) exceeds 1024 */
    cpu.d[1] = 0x00007A5Bu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when pc+2..pc+5 is out of Memory's own range");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "Memory is completely unchanged too");
}

static void test_move_w_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_move_w_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FFu); /* +2 = 1025 > 1024: out of range */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007A5Bu;
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word read SUCCEEDS but the effective-address write fails");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "address word was already successfully read");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0,
          "Memory is completely unchanged too - am_memory_write16 checks bounds before "
          "writing, so the failed write left no partial trace");
}

static void test_move_w_dn_al_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ai_opcode(1, 0)); /* R0028's own real MOVE.W D0,(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00007777u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x7777u,
          "R0028's own MOVE.W Dn,(An) (destination mode 010) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000012u,
          "R0028's own instruction still advances pc by exactly 2 - no extension word");
}

static void test_move_w_dn_al_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pi_opcode(1, 0)); /* R0032's own real MOVE.W D0,(A1)+ */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00006666u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x6666u,
          "R0032's own MOVE.W Dn,(An)+ (destination mode 011) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[1] == 0x00000102u, "A1 is incremented by exactly 2 - postincrement's own word-size effect (R0032)");
}

static void test_move_w_dn_al_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_pd_opcode(1, 0)); /* R0036's own real MOVE.W D0,-(A1) */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000102u;
    cpu.d[0] = 0x00005555u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x5555u,
          "R0036's own MOVE.W Dn,-(An) (destination mode 100) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.a[1] == 0x00000100u, "A1 is decremented by exactly 2 - predecrement's own word-size effect (R0036)");
}

static void test_move_w_dn_al_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_di_opcode(1, 0)); /* R0040's own real MOVE.W D0,(8,A1) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0x00004444u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &stored);
    CHECK(stored == 0x4444u,
          "R0040's own MOVE.W Dn,(d16,An) (destination mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0040's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_dn_al_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_ix_opcode(1, 0)); /* R0044's own real MOVE.W D0,(0,A1,D2.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0)); /* index=D2, distinct from source D0 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x00000100u;
    cpu.d[2] = 0u;
    cpu.d[0] = 0x00003333u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x3333u,
          "R0044's own MOVE.W Dn,(d8,An,Xn) (destination mode 110) still decodes to its "
          "own real effect, unaffected by this Release's own new mode-111/001 table row");
    CHECK(cpu.pc == 0x00000014u, "R0044's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_dn_al_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t stored = 0;

    printf("test_move_w_dn_al_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_dn_aw_opcode(0)); /* R0048's own real MOVE.W D0,(xxx).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &stored);
    CHECK(stored == 0x1234u,
          "R0048's own MOVE.W Dn,(xxx).W (destination mode 111, register 000) still "
          "decodes to its own real effect, unaffected by this Release's own new "
          "mode-111/001 table row - the FIRST SEVEN-sibling non-collision proof at word "
          "size on the WRITE side");
    CHECK(cpu.pc == 0x00000014u, "R0048's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x00009BDFu;
    cpu_b.d[3] = 0x00009BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "two independently executed MOVE.W Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical, including the stored memory content");
}

static void test_move_w_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        cpu_a.d[i] = (uint32_t)(0x1000u + i);
        cpu_b.d[i] = (uint32_t)(0x1000u + i);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_dn_al_opcode((unsigned)i); /* MOVE.W Di,$100.L, same address every time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.data, memory_b.data, sizeof(memory_a.data)) == 0,
          "four repeated MOVE.W Dn,(xxx).L instructions (pc advancing by 6 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    {
        uint16_t stored = 0;
        am_memory_read16(&memory_a, 0x00000100u, &stored); /* same address every time */
        CHECK(stored == (uint16_t)(0x1000u + 3), /* D3 was written LAST, overwriting D0/D1/D2's own writes */
              "every repetition wrote to the SAME address, so only the LAST instruction's "
              "own value survives");
    }
}

/* ===================== MOVE.L (d16,PC),Dn (R0053) ===================== */

static void test_move_l_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000012u, 0x00000000u); /* base (pc+2) + 0 = pc+2 itself */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (0,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_move_l_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    /* *** THE KEY FACT: with a zero displacement, the effective address is EXACTLY pc+2 -
     * the SAME address as the extension word itself. Since the effective-address read (4
     * bytes at pc+2) necessarily OVERLAPS the extension-word read (2 bytes at pc+2), a
     * single 32-bit write at 0x12 simultaneously serves as BOTH: its own top 16 bits
     * (0x0000) are read as the displacement (confirming displacement=0), and the full
     * 32-bit value is then read again as the target - proving the effective address is
     * pc+2, not pc (0x10, the opcode's own address) and not pc+4 (0x14, the address after
     * the extension word), since only pc+2 self-overlaps this way. */
    am_memory_write32(&memory, 0x00000012u, 0x00001234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00001234u,
          "with a zero displacement, the effective address is EXACTLY pc+2 - the address "
          "of the extension word itself, verified against Musashi's own m68ki_get_ea_pcdi, "
          "not the opcode word's own address (pc) and not the address after the extension "
          "word (pc+4)");
}

static void test_move_l_pcdi_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0x11223344u); /* (pc+2=0x12) + 16 = 0x22 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u, "a positive displacement is added to the pc+2 base correctly");
}

static void test_move_l_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000022u, (uint16_t)(-16 & 0xFFFF)); /* displacement = -16 */
    cpu.pc = 0x00000020u;
    am_memory_write32(&memory, 0x00000012u, 0x55667788u); /* (pc+2=0x22) - 16 = 0x12 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u, "a negative (sign-extended) displacement is subtracted from the pc+2 base correctly");
}

static void test_move_l_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_pcdi_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_pcdi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_pcdi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pcdi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (d16,PC),Dn");
}

static void test_move_l_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000022u, 0xCAFEF00Du);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* (pc+2=0x12) + 0x3F0 = 0x402 > 1024 */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_l_pcdi_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/010 PC-relative-displacement fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_pcdi_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u,
          "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000012u, "R0025's own instruction still advances pc by exactly 2");
}

static void test_move_l_pcdi_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x99887766u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u,
          "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 - postincrement's own real effect (R0029)");
}

static void test_move_l_pcdi_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0)); /* R0033's own real MOVE.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x55667788u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u,
          "R0033's own MOVE.L -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 - predecrement's own real effect (R0033)");
}

static void test_move_l_pcdi_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0)); /* R0037's own real MOVE.L (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x33445566u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x33445566u,
          "R0037's own MOVE.L (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000014u, "R0037's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcdi_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0)); /* R0041's own real MOVE.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x778899AAu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x778899AAu,
          "R0041's own MOVE.L (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000014u, "R0041's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcdi_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1)); /* R0045's own real MOVE.L (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0xABCDEF01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xABCDEF01u,
          "R0045's own MOVE.L (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/010 "
          "table row");
    CHECK(cpu.pc == 0x00000014u, "R0045's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcdi_dn_does_not_misdecode_absolute_long_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcdi_dn_does_not_misdecode_absolute_long_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1)); /* R0049's own real MOVE.L (xxx).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x13579BDFu,
          "R0049's own MOVE.L (xxx).L,Dn (source mode 111, register 001) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/010 "
          "table row - the FIRST EIGHT-sibling non-collision proof in this project (plain "
          "indirect + postincrement + predecrement + displacement + indexed + absolute "
          "short + absolute long, all coexisting alongside this Release's own new row)");
    CHECK(cpu.pc == 0x00000016u, "R0049's own instruction still advances pc by exactly 6 (its own two extension words)");
}

static void test_move_l_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write32(&memory_a, 0x00000012u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000012u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (d16,PC),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_l_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    /* a single shared target, well away from the instruction stream at 0x200+ */
    am_memory_write32(&memory_a, 0x00000100u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000100u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_pcdi_opcode((unsigned)i);
        uint32_t base = 0x00000200u + (uint32_t)(i * 4) + 2u; /* pc+2 for this iteration's own opcode */
        int16_t disp = (int16_t)(0x00000100 - (int32_t)base); /* displacement that lands on the shared target */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, base, (uint16_t)disp);
        am_memory_write16(&memory_b, base, (uint16_t)disp);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.L (d16,PC),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au && cpu_a.d[2] == 0x0000002Au
              && cpu_a.d[3] == 0x0000002Au,
          "each of the four instructions used its own per-iteration displacement to reach "
          "the SAME shared target address (0x100), each correctly computed relative to its "
          "own pc+2 base");
}

/* ===================== MOVE.B (d16,PC),Dn (R0054) ===================== */

static void test_move_b_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16, target at a distinct address */
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0x00u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_move_b_pcdi_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* (pc+2=0x12) + 16 = 0x22 */
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0x7Au);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x7Au, "D1's own low byte receives the byte at the effective address");
}

static void test_move_b_pcdi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCDDu;
    am_memory_write8(&memory, 0x00000022u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC11u, "D1's own stale upper 24 bits are preserved, only the low byte changes");
}

static void test_move_b_pcdi_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched byte");
}

static void test_move_b_pcdi_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFF00u;
    am_memory_write8(&memory, 0x00000022u, 0x00u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched byte");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched byte");
}

static void test_move_b_pcdi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0xFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_b_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0x01u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_b_pcdi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_b_pcdi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0x01u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_b_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_b_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 0x01u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.B (d16,PC),Dn");
}

static void test_move_b_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000022u, 0x42u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFu) == 0x42u, "D5's own low byte receives the fetched byte");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own stale upper bits are preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_b_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* (pc+2=0x12) + 0x3F0 = 0x402 > 1024 */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_b_pcdi_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/010 PC-relative-displacement byte fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_b_pcdi_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ai_opcode(1, 0)); /* R0027's own real MOVE.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x77u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x77u,
          "R0027's own MOVE.B (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_b_pcdi_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pi_opcode(1, 0)); /* R0031's own real MOVE.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0x66u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x66u,
          "R0031's own MOVE.B (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is incremented by exactly 1 - postincrement's own byte-size effect (R0031)");
}

static void test_move_b_pcdi_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_pd_opcode(1, 0)); /* R0035's own real MOVE.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0x55u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x55u,
          "R0035's own MOVE.B -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 1 - predecrement's own byte-size effect (R0035)");
}

static void test_move_b_pcdi_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_di_opcode(1, 0)); /* R0039's own real MOVE.B (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0x44u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x44u,
          "R0039's own MOVE.B (d16,An),Dn (source mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_pcdi_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_ix_opcode(1, 0)); /* R0043's own real MOVE.B (0,A0,D2.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x33u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x33u,
          "R0043's own MOVE.B (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000014u, "R0043's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_pcdi_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_aw_opcode(1)); /* R0047's own real MOVE.B (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x22u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x22u,
          "R0047's own MOVE.B (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/010 "
          "table row");
    CHECK(cpu.pc == 0x00000014u, "R0047's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_b_pcdi_dn_does_not_misdecode_absolute_long_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_b_pcdi_dn_does_not_misdecode_absolute_long_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_b_al_opcode(1)); /* R0051's own real MOVE.B (xxx).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0x11u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x11u,
          "R0051's own MOVE.B (xxx).L,Dn (source mode 111, register 001) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/010 "
          "table row - the FIRST EIGHT-sibling non-collision proof against the byte/word-"
          "READ sibling set (plain indirect + postincrement + predecrement + displacement "
          "+ indexed + absolute short + absolute long, all coexisting alongside this "
          "Release's own new row)");
    CHECK(cpu.pc == 0x00000016u, "R0051's own instruction still advances pc by exactly 6 (its own two extension words)");
}

static void test_move_b_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_b_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_b_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_b_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write8(&memory_a, 0x00000022u, 0x9Bu);
    am_memory_write8(&memory_b, 0x00000022u, 0x9Bu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.B (d16,PC),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_b_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_b_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    /* a single shared target, well away from the instruction stream at 0x200+ */
    am_memory_write8(&memory_a, 0x00000100u, 0x2Au);
    am_memory_write8(&memory_b, 0x00000100u, 0x2Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_b_pcdi_opcode((unsigned)i);
        uint32_t base = 0x00000200u + (uint32_t)(i * 4) + 2u; /* pc+2 for this iteration's own opcode */
        int16_t disp = (int16_t)(0x00000100 - (int32_t)base); /* displacement that lands on the shared target */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, base, (uint16_t)disp);
        am_memory_write16(&memory_b, base, (uint16_t)disp);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.B (d16,PC),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 0x2Au && (cpu_a.d[1] & 0xFFu) == 0x2Au && (cpu_a.d[2] & 0xFFu) == 0x2Au
              && (cpu_a.d[3] & 0xFFu) == 0x2Au,
          "each of the four instructions used its own per-iteration displacement to reach "
          "the SAME shared target address (0x100), each correctly computed relative to its "
          "own pc+2 base");
}

/* ===================== MOVE.W (d16,PC),Dn (R0054) ===================== */

static void test_move_w_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0x0000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_move_w_pcdi_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0x7A5Bu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7A5Bu, "D1's own low word receives the word at the effective address");
}

static void test_move_w_pcdi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCCDDu;
    am_memory_write16(&memory, 0x00000022u, 0x1122u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB1122u, "D1's own stale upper 16 bits are preserved, only the low word changes");
}

static void test_move_w_pcdi_dn_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative (high-bit-set) fetched word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched word");
}

static void test_move_w_pcdi_dn_sets_z_for_zero_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_sets_z_for_zero_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFF0000u;
    am_memory_write16(&memory, 0x00000022u, 0x0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched word");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched word");
}

static void test_move_w_pcdi_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0xFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_w_pcdi_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_pcdi_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0x0001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_w_pcdi_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_w_pcdi_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0x0001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_w_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_w_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 0x0001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.W (d16,PC),Dn");
}

static void test_move_w_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000022u, 0x4242u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0xFFFFu) == 0x4242u, "D5's own low word receives the fetched word");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own stale upper bits are preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - this addressing mode has no base/index "
          "register to read or write at all, the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_w_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* (pc+2=0x12) + 0x3F0 = 0x402 > 1024 */
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_w_pcdi_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001, unrelated size field) is rejected, "
          "not misdecoded as this Release's own mode-111/010 PC-relative-displacement "
          "word fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_w_pcdi_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ai_opcode(1, 0)); /* R0027's own real MOVE.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x7777u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7777u,
          "R0027's own MOVE.W (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000012u, "R0027's own instruction still advances pc by exactly 2");
}

static void test_move_w_pcdi_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pi_opcode(1, 0)); /* R0031's own real MOVE.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x6666u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x6666u,
          "R0031's own MOVE.W (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 - postincrement's own word-size effect (R0031)");
}

static void test_move_w_pcdi_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_pd_opcode(1, 0)); /* R0035's own real MOVE.W -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0x5555u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x5555u,
          "R0035's own MOVE.W -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 - predecrement's own word-size effect (R0035)");
}

static void test_move_w_pcdi_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_di_opcode(1, 0)); /* R0039's own real MOVE.W (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000108u, 0x4444u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x4444u,
          "R0039's own MOVE.W (d16,An),Dn (source mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000014u, "R0039's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_pcdi_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_ix_opcode(1, 0)); /* R0043's own real MOVE.W (0,A0,D2.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x3333u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x3333u,
          "R0043's own MOVE.W (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/010 table row");
    CHECK(cpu.pc == 0x00000014u, "R0043's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_pcdi_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_aw_opcode(1)); /* R0047's own real MOVE.W (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x1234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x1234u,
          "R0047's own MOVE.W (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/010 "
          "table row");
    CHECK(cpu.pc == 0x00000014u, "R0047's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_w_pcdi_dn_does_not_misdecode_absolute_long_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_w_pcdi_dn_does_not_misdecode_absolute_long_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_w_al_opcode(1)); /* R0051's own real MOVE.W (xxx).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0x5678u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x5678u,
          "R0051's own MOVE.W (xxx).L,Dn (source mode 111, register 001) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/010 "
          "table row - the FIRST EIGHT-sibling non-collision proof at word size against "
          "the byte/word-READ sibling set");
    CHECK(cpu.pc == 0x00000016u, "R0051's own instruction still advances pc by exactly 6 (its own two extension words)");
}

static void test_move_w_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_w_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_w_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_w_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    am_memory_write16(&memory_a, 0x00000022u, 0x9BDFu);
    am_memory_write16(&memory_b, 0x00000022u, 0x9BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.W (d16,PC),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_w_pcdi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_w_pcdi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0x002Au);
    am_memory_write16(&memory_b, 0x00000100u, 0x002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_w_pcdi_opcode((unsigned)i);
        uint32_t base = 0x00000200u + (uint32_t)(i * 4) + 2u;
        int16_t disp = (int16_t)(0x00000100 - (int32_t)base);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, base, (uint16_t)disp);
        am_memory_write16(&memory_b, base, (uint16_t)disp);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.W (d16,PC),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 0x002Au && (cpu_a.d[1] & 0xFFFFu) == 0x002Au
              && (cpu_a.d[2] & 0xFFFFu) == 0x002Au && (cpu_a.d[3] & 0xFFFFu) == 0x002Au,
          "each of the four instructions used its own per-iteration displacement to reach "
          "the SAME shared target address (0x100), each correctly computed relative to its "
          "own pc+2 base");
}

/* ===================== MOVE.L (d8,PC,Xn),Dn (R0055) ===================== */

static void test_move_l_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000012u, 0x00000000u); /* base (pc+2) + 0 + 0 = pc+2 itself */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (0,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_move_l_pcix_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    /* *** THE KEY FACT, reapplying R0053's own self-overlap idiom: with a zero index and
     * zero displacement, the effective address is EXACTLY pc+2 - the SAME address as the
     * extension word itself. A single 32-bit write at 0x12 simultaneously serves as BOTH:
     * its own top 16 bits (0x0000, index_is_an=0/index_reg=0/size=L/disp=0) are read as the
     * extension word, and the full 32-bit value is then read again as the target - proving
     * the base is pc+2, not pc (0x10) and not pc+4 (0x14), matching R0053's own already-
     * verified pcdi base exactly. */
    am_memory_write32(&memory, 0x00000012u, 0x08001234u); /* ext word 0x0800 = index D0, L size, disp=0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x08001234u,
          "with zero index and zero displacement, the effective address is EXACTLY pc+2, "
          "reusing R0053's own already-verified base value unchanged");
}

static void test_move_l_pcix_dn_fetches_value_from_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_fetches_value_from_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* D1 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000008u; /* index value = 8 */
    am_memory_write32(&memory, 0x0000001Eu, 0x12345678u); /* (pc+2=0x12) + 8 + 4 = 0x1E */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x12345678u,
          "D2 receives the value at (pc+2) + D1(index) + disp8 - the three-term sum with "
          "pc+2 substituted for An as the base");
}

static void test_move_l_pcix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 0, 4)); /* D1 index, W size, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0001FFECu; /* low word 0xFFEC = -20; upper garbage 0x0001 must be DISCARDED at W size */
    am_memory_write32(&memory, 0x00000002u, 0xAAAAAAAAu); /* (pc+2=0x12) + (-20) + 4 = 0x02 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xAAAAAAAAu,
          "*** W-SIZED INDEX, reused from R0041 unchanged: only D1's own low 16 bits "
          "(0xFFEC = -20) are sign-extended and used - the upper 16 bits (0x0001) are "
          "correctly discarded, even with a program-counter base");
}

static void test_move_l_pcix_dn_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* SAME D1, but L size this time */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0001FFECu; /* same register value as the W-sized test above */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST, reused from R0041 unchanged: the SAME D1 "
          "(0x0001FFEC), with only the size bit flipped to L, uses the FULL 32-bit value "
          "instead of just the low word - the resulting effective address is far out of "
          "Memory's own 1024-byte range, so the read fails");
}

static void test_move_l_pcix_dn_uses_address_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_uses_address_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 1, 0, 4)); /* A1 index, W size, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x0001FFECu; /* low word 0xFFEC = -20; upper garbage discarded at W size */
    am_memory_write32(&memory, 0x00000002u, 0xBBBBBBBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xBBBBBBBBu,
          "an ADDRESS register can also serve as the index (index_is_an bit set), reused "
          "from R0041 unchanged - only A1's own low 16 bits are sign-extended and used at "
          "W size");
}

static void test_move_l_pcix_dn_uses_address_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_uses_address_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 1, 1, 4)); /* SAME A1, L size this time */
    cpu.pc = 0x00000010u;
    cpu.a[1] = 0x0001FFECu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the SAME A1 value at L size uses the full 32-bit value, landing far out of "
          "range - the address-register-index mirror of the data-register contrast above");
}

static void test_move_l_pcix_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 100)); /* D0=0, L, disp=+100 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000076u, 0x11111111u); /* (pc+2=0x12) + 0 + 100 = 0x76 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11111111u,
          "the maximum-range positive 8-bit displacement value (+100) is added correctly "
          "to the pc+2 base");
}

static void test_move_l_pcix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000202u, ix_extension_word(0, 0, 1, -100)); /* D0=0, L, disp=-100 */
    cpu.pc = 0x00000200u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x0000019Eu, 0x22222222u); /* (pc+2=0x202) + 0 - 100 = 0x19E */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x22222222u,
          "*** SIGN-EXTENSION OF THE 8-BIT DISPLACEMENT, reused from R0041 unchanged: a "
          "negative d8 (-100) is sign-extended before being added, even with a "
          "program-counter base");
}

static void test_move_l_pcix_dn_leaves_index_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_leaves_index_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0x00000004u;
    am_memory_write32(&memory, 0x00000018u, 0x00000001u); /* (pc+2=0x12) + 4 + 4 = 0x18 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000004u, "D2 (the index register) is completely unchanged - it is only READ");
}

static void test_move_l_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative fetched value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero fetched value");
}

static void test_move_l_pcix_dn_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0x00000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero fetched value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero fetched value");
}

static void test_move_l_pcix_dn_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0xFFFFFFFFu);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_move_l_pcix_dn_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pcix_dn_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0x00000001u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_l_pcix_dn_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_move_l_pcix_dn_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_l_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_l_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0x00000001u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L (d8,PC,Xn),Dn");
}

static void test_move_l_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0x00000004u; /* override poison for the index register - a small, controlled value */
    am_memory_write32(&memory, 0x0000001Au, 0xCAFEF00Du); /* (pc+2=0x12) + 4 + 4 = 0x1A */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xCAFEF00Du, "D5 receives the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to - unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged - there is no BASE register at all, only the "
          "index register (D3) is read, matching R0053's own base-register-free finding "
          "combined with R0041's own index-register role");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_l_pcix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    am_memory_write32(&memory, 0x00000016u, 0x5A5A5A5Au); /* (pc+2=0x12) + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x5A5A5A5Au,
          "*** A7-AS-INDEX, reused from R0041 unchanged even with a program-counter base: "
          "A7 used as the INDEX register still correctly aliases to usp in user mode - "
          "confirmed fresh for this genuinely new base/index combination, not assumed to "
          "transfer merely because R0041's own finding was for an An-base mechanism");
}

static void test_move_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    am_memory_write32(&memory, 0x0000001Au, 0x66778899u); /* (pc+2=0x12) + ssp(8) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x66778899u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_move_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, move_l_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is out of Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x70)); /* D0=0, L, disp=+0x70 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003A0u; /* (pc+2=0x12) + 0x3A0 + 0x70 = 0x422 > 1024 */

    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read SUCCEEDS but the effective-address read fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
}

static void test_move_l_pcix_dn_does_not_misdecode_an_direct_source_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_an_direct_source_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_L_AN_DIRECT_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a source-mode-001 (An direct) opcode is rejected, not misdecoded as this "
          "Release's own mode-111/011 PC-relative-indexed fetch");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_l_pcix_dn_does_not_misdecode_plain_indirect_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_plain_indirect_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ai_opcode(1, 0)); /* R0025's own real MOVE.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x11223344u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x11223344u,
          "R0025's own MOVE.L (An),Dn (source mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/011 table row");
    CHECK(cpu.pc == 0x00000012u, "R0025's own instruction still advances pc by exactly 2");
}

static void test_move_l_pcix_dn_does_not_misdecode_postincrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_postincrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pi_opcode(1, 0)); /* R0029's own real MOVE.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x99887766u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x99887766u,
          "R0029's own MOVE.L (An)+,Dn (source mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/011 table row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 - postincrement's own real effect (R0029)");
}

static void test_move_l_pcix_dn_does_not_misdecode_predecrement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_predecrement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pd_opcode(1, 0)); /* R0033's own real MOVE.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0x55667788u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x55667788u,
          "R0033's own MOVE.L -(An),Dn (source mode 100) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-111/011 table row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 - predecrement's own real effect (R0033)");
}

static void test_move_l_pcix_dn_does_not_misdecode_displacement_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_displacement_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_di_opcode(1, 0)); /* R0037's own real MOVE.L (d16,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0x33445566u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x33445566u,
          "R0037's own MOVE.L (d16,An),Dn (source mode 101) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/011 table row");
    CHECK(cpu.pc == 0x00000014u, "R0037's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcix_dn_does_not_misdecode_indexed_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_indexed_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_ix_opcode(1, 0)); /* R0041's own real MOVE.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x778899AAu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x778899AAu,
          "R0041's own MOVE.L (d8,An,Xn),Dn (source mode 110) still decodes to its own "
          "real effect, unaffected by this Release's own new mode-111/011 table row");
    CHECK(cpu.pc == 0x00000014u, "R0041's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcix_dn_does_not_misdecode_absolute_short_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_absolute_short_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_aw_opcode(1)); /* R0045's own real MOVE.L (xxx).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0xABCDEF01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xABCDEF01u,
          "R0045's own MOVE.L (xxx).W,Dn (source mode 111, register 000) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/011 "
          "table row");
    CHECK(cpu.pc == 0x00000014u, "R0045's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcix_dn_does_not_misdecode_absolute_long_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_absolute_long_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_al_opcode(1)); /* R0049's own real MOVE.L (xxx).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x13579BDFu,
          "R0049's own MOVE.L (xxx).L,Dn (source mode 111, register 001) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/011 "
          "table row");
    CHECK(cpu.pc == 0x00000016u, "R0049's own instruction still advances pc by exactly 6 (its own two extension words)");
}

static void test_move_l_pcix_dn_does_not_misdecode_pcdi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_pcix_dn_does_not_misdecode_pcdi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_l_pcdi_opcode(1)); /* R0053's own real MOVE.L (d16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000022u, 0xDEADC0DEu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xDEADC0DEu,
          "R0053's own MOVE.L (d16,PC),Dn (source mode 111, register 010) still decodes "
          "to its own real effect, unaffected by this Release's own new mode-111/011 "
          "table row - the project's FIRST NINE-sibling non-collision proof (plain "
          "indirect + postincrement + predecrement + displacement + indexed + absolute "
          "short + absolute long + PC-relative displacement, all coexisting alongside "
          "this Release's own new row)");
    CHECK(cpu.pc == 0x00000014u, "R0053's own instruction still advances pc by exactly 4 (its own extension word)");
}

static void test_move_l_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_l_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, move_l_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, move_l_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    am_memory_write32(&memory_a, 0x00000012u, 0x13579BDFu);
    am_memory_write32(&memory_b, 0x00000012u, 0x13579BDFu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L (d8,PC,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_l_pcix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_l_pcix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    /* a single shared target, well away from the instruction stream at 0x200+. Unlike
     * R0053's own repeated-N-times test, the varying per-iteration term is carried in the
     * INDEX register (D7, a full 32-bit value), not the 8-bit displacement field - the
     * required offset here (pc+2 is always well past 0x100) does not fit an int8_t, a fact
     * this test's own first draft got wrong and had to correct (disp8's own range is only
     * -128..127, unlike R0053's own 16-bit displacement). D7 is used as the index register
     * so it never collides with the destination register, which cycles 0..3. */
    am_memory_write32(&memory_a, 0x00000100u, 0x0000002Au);
    am_memory_write32(&memory_b, 0x00000100u, 0x0000002Au);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_l_pcix_opcode((unsigned)i);
        uint16_t ext = ix_extension_word(0, 7, 1, 0); /* index=D7, L size, disp=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4) + 2u, ext);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4) + 2u, ext);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;

    for (i = 0; i < 4; i++) {
        uint32_t ext_addr = 0x00000200u + (uint32_t)(i * 4) + 2u; /* pc+2 for this iteration's own opcode */
        uint32_t index_value = 0x00000100u - ext_addr; /* index value that lands on the shared target (disp=0) */
        cpu_a.d[7] = index_value;
        cpu_b.d[7] = index_value;
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "four repeated MOVE.L (d8,PC,Xn),Dn instructions (pc advancing by 4 each time) "
          "produce byte-for-byte identical results across two independent instances");
    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 0x0000002Au && cpu_a.d[1] == 0x0000002Au && cpu_a.d[2] == 0x0000002Au
              && cpu_a.d[3] == 0x0000002Au,
          "each of the four instructions used its own per-iteration index register value "
          "to reach the SAME shared target address (0x100), each correctly computed "
          "relative to its own pc+2 base");
}

int main(void)
{
    printf("=== Aminds CPU Move verification "
           "(R0008: MOVE.L Dn,Dn, R0009: MOVE.B/W Dn,Dn, R0025: MOVE.L (An),Dn, "
           "R0026: MOVE.L Dn,(An), R0027: MOVE.B/W (An),Dn, R0028: MOVE.B/W Dn,(An), "
           "R0029: MOVE.L (An)+,Dn, R0030: MOVE.L Dn,(An)+, "
           "R0031: MOVE.B/W (An)+,Dn, R0032: MOVE.B/W Dn,(An)+, "
           "R0033: MOVE.L -(An),Dn, R0034: MOVE.L Dn,-(An), "
           "R0035: MOVE.B/W -(An),Dn, R0036: MOVE.B/W Dn,-(An), "
           "R0037: MOVE.L (d16,An),Dn, R0038: MOVE.L Dn,(d16,An), "
           "R0039: MOVE.B/W (d16,An),Dn, R0040: MOVE.B/W Dn,(d16,An), "
           "R0041: MOVE.L (d8,An,Xn),Dn, R0042: MOVE.L Dn,(d8,An,Xn), "
           "R0043: MOVE.B/W (d8,An,Xn),Dn, R0044: MOVE.B/W Dn,(d8,An,Xn), "
           "R0045: MOVE.L (xxx).W,Dn, R0046: MOVE.L Dn,(xxx).W, "
           "R0047: MOVE.B/W (xxx).W,Dn, R0048: MOVE.B/W Dn,(xxx).W, "
           "R0049: MOVE.L (xxx).L,Dn, R0050: MOVE.L Dn,(xxx).L, "
           "R0051: MOVE.B/W (xxx).L,Dn, R0052: MOVE.B/W Dn,(xxx).L, "
           "R0053: MOVE.L (d16,PC),Dn, R0054: MOVE.B/W (d16,PC),Dn, "
           "R0055: MOVE.L (d8,PC,Xn),Dn) ===\n\n");

    /* MOVE.L (R0008) */
    test_move_returns_ok_and_advances_pc();
    test_move_copies_source_value_to_destination();
    test_move_leaves_source_register_unchanged();
    test_move_sets_n_for_negative_source_value();
    test_move_sets_z_for_zero_source_value();
    test_move_clears_v_and_c_unconditionally();
    test_move_leaves_x_unaffected_when_set();
    test_move_leaves_x_unaffected_when_clear();
    test_move_leaves_system_byte_unaffected();
    test_move_extracts_register_fields_without_mixing_low();
    test_move_extracts_register_fields_without_mixing_high();
    test_move_targets_correct_registers_only();
    test_move_same_register_source_and_destination_is_legal_no_op();
    test_move_does_not_misdecode_movea_destination_mode();
    test_move_is_deterministic_across_instances();
    test_move_repeated_n_times_is_reproducible();

    /* MOVE.B (R0009) */
    test_move_b_returns_ok_and_advances_pc();
    test_move_b_copies_low_byte_to_destination();
    test_move_b_leaves_source_register_unchanged();
    test_move_b_source_stale_upper_bits_do_not_leak();
    test_move_b_preserves_destination_upper_bits();
    test_move_b_n_reflects_byte_not_full_register();
    test_move_b_n_clear_despite_negative_looking_register();
    test_move_b_sets_z_for_zero_byte();
    test_move_b_clears_v_and_c_unconditionally();
    test_move_b_leaves_x_unaffected_when_set();
    test_move_b_leaves_x_unaffected_when_clear();
    test_move_b_leaves_system_byte_unaffected();
    test_move_b_extracts_register_fields_without_mixing_low();
    test_move_b_extracts_register_fields_without_mixing_high();
    test_move_b_targets_correct_registers_only();
    test_move_b_same_register_source_and_destination_is_legal_no_op();
    test_move_b_does_not_misdecode_reserved_destination_mode();
    test_move_b_is_deterministic_across_instances();
    test_move_b_repeated_n_times_is_reproducible();

    /* MOVE.W (R0009) */
    test_move_w_returns_ok_and_advances_pc();
    test_move_w_copies_low_word_to_destination();
    test_move_w_leaves_source_register_unchanged();
    test_move_w_source_stale_upper_bits_do_not_leak();
    test_move_w_preserves_destination_upper_bits();
    test_move_w_n_reflects_word_not_full_register();
    test_move_w_n_clear_despite_negative_looking_register();
    test_move_w_sets_z_for_zero_word();
    test_move_w_clears_v_and_c_unconditionally();
    test_move_w_leaves_x_unaffected_when_set();
    test_move_w_leaves_x_unaffected_when_clear();
    test_move_w_leaves_system_byte_unaffected();
    test_move_w_extracts_register_fields_without_mixing_low();
    test_move_w_extracts_register_fields_without_mixing_high();
    test_move_w_targets_correct_registers_only();
    test_move_w_same_register_source_and_destination_is_legal_no_op();
    test_move_w_does_not_misdecode_movea_destination_mode();
    test_move_w_is_deterministic_across_instances();
    test_move_w_repeated_n_times_is_reproducible();

    /* Cross-size (R0009) */
    test_move_size_field_discriminates_b_w_l();

    /* MOVE.L (An),Dn (R0025) */
    test_move_l_ai_returns_ok_and_advances_pc();
    test_move_l_ai_fetches_value_from_memory_at_address_register();
    test_move_l_ai_leaves_address_register_unchanged();
    test_move_l_ai_sets_n_for_negative_result();
    test_move_l_ai_sets_z_for_zero_result();
    test_move_l_ai_clears_v_and_c_unconditionally();
    test_move_l_ai_leaves_x_unaffected_when_set();
    test_move_l_ai_leaves_x_unaffected_when_clear();
    test_move_l_ai_leaves_system_byte_unaffected();
    test_move_l_ai_targets_correct_registers_only();
    test_move_l_ai_uses_usp_for_a7_in_user_mode();
    test_move_l_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_ai_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_ai_does_not_misdecode_an_direct_source_shape();
    test_move_l_ai_is_deterministic_across_instances();
    test_move_l_ai_repeated_n_times_is_reproducible();

    /* MOVE.L Dn,(An) (R0026) */
    test_move_l_dn_ai_returns_ok_and_advances_pc();
    test_move_l_dn_ai_stores_value_to_memory_at_address_register();
    test_move_l_dn_ai_leaves_source_register_unchanged();
    test_move_l_dn_ai_leaves_address_register_unchanged();
    test_move_l_dn_ai_sets_n_for_negative_value();
    test_move_l_dn_ai_sets_z_for_zero_value();
    test_move_l_dn_ai_clears_v_and_c_unconditionally();
    test_move_l_dn_ai_leaves_x_unaffected_when_set();
    test_move_l_dn_ai_leaves_x_unaffected_when_clear();
    test_move_l_dn_ai_leaves_system_byte_unaffected();
    test_move_l_dn_ai_targets_correct_registers_and_memory_only();
    test_move_l_dn_ai_uses_usp_for_a7_in_user_mode();
    test_move_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_ai_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode();
    test_move_l_dn_ai_is_deterministic_across_instances();
    test_move_l_dn_ai_repeated_n_times_is_reproducible();

    /* MOVE.B (An),Dn (R0027) */
    test_move_b_ai_dn_returns_ok_and_advances_pc();
    test_move_b_ai_dn_fetches_byte_from_memory_at_address_register();
    test_move_b_ai_dn_preserves_destination_upper_bits();
    test_move_b_ai_dn_leaves_address_register_unchanged();
    test_move_b_ai_dn_n_reflects_byte_not_full_register();
    test_move_b_ai_dn_sets_z_for_zero_byte();
    test_move_b_ai_dn_clears_v_and_c_unconditionally();
    test_move_b_ai_dn_leaves_x_unaffected_when_set();
    test_move_b_ai_dn_leaves_x_unaffected_when_clear();
    test_move_b_ai_dn_leaves_system_byte_unaffected();
    test_move_b_ai_dn_targets_correct_registers_only();
    test_move_b_ai_dn_uses_usp_for_a7_in_user_mode();
    test_move_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_b_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_ai_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_ai_dn_is_deterministic_across_instances();
    test_move_b_ai_dn_repeated_n_times_is_reproducible();

    /* MOVE.W (An),Dn (R0027) */
    test_move_w_ai_dn_returns_ok_and_advances_pc();
    test_move_w_ai_dn_fetches_word_from_memory_at_address_register();
    test_move_w_ai_dn_preserves_destination_upper_bits();
    test_move_w_ai_dn_leaves_address_register_unchanged();
    test_move_w_ai_dn_n_reflects_word_not_full_register();
    test_move_w_ai_dn_sets_z_for_zero_word();
    test_move_w_ai_dn_clears_v_and_c_unconditionally();
    test_move_w_ai_dn_leaves_x_unaffected_when_set();
    test_move_w_ai_dn_leaves_x_unaffected_when_clear();
    test_move_w_ai_dn_leaves_system_byte_unaffected();
    test_move_w_ai_dn_targets_correct_registers_only();
    test_move_w_ai_dn_uses_usp_for_a7_in_user_mode();
    test_move_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_ai_dn_does_not_misdecode_an_direct_source_shape();
    test_move_w_ai_dn_is_deterministic_across_instances();
    test_move_w_ai_dn_repeated_n_times_is_reproducible();

    /* MOVE.B Dn,(An) (R0028) */
    test_move_b_dn_ai_returns_ok_and_advances_pc();
    test_move_b_dn_ai_stores_byte_to_memory_at_address_register();
    test_move_b_dn_ai_leaves_source_register_unchanged();
    test_move_b_dn_ai_leaves_address_register_unchanged();
    test_move_b_dn_ai_sets_n_for_negative_value();
    test_move_b_dn_ai_sets_z_for_zero_value();
    test_move_b_dn_ai_clears_v_and_c_unconditionally();
    test_move_b_dn_ai_leaves_x_unaffected_when_set();
    test_move_b_dn_ai_leaves_x_unaffected_when_clear();
    test_move_b_dn_ai_leaves_system_byte_unaffected();
    test_move_b_dn_ai_targets_correct_registers_and_memory_only();
    test_move_b_dn_ai_uses_usp_for_a7_in_user_mode();
    test_move_b_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_move_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_ai_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode();
    test_move_b_dn_ai_is_deterministic_across_instances();
    test_move_b_dn_ai_repeated_n_times_is_reproducible();

    /* MOVE.W Dn,(An) (R0028) */
    test_move_w_dn_ai_returns_ok_and_advances_pc();
    test_move_w_dn_ai_stores_word_to_memory_at_address_register();
    test_move_w_dn_ai_leaves_source_register_unchanged();
    test_move_w_dn_ai_leaves_address_register_unchanged();
    test_move_w_dn_ai_sets_n_for_negative_value();
    test_move_w_dn_ai_sets_z_for_zero_value();
    test_move_w_dn_ai_clears_v_and_c_unconditionally();
    test_move_w_dn_ai_leaves_x_unaffected_when_set();
    test_move_w_dn_ai_leaves_x_unaffected_when_clear();
    test_move_w_dn_ai_leaves_system_byte_unaffected();
    test_move_w_dn_ai_targets_correct_registers_and_memory_only();
    test_move_w_dn_ai_uses_usp_for_a7_in_user_mode();
    test_move_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_ai_does_not_misdecode_movea_shaped_opcode();
    test_move_w_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode();
    test_move_w_dn_ai_is_deterministic_across_instances();
    test_move_w_dn_ai_repeated_n_times_is_reproducible();

    /* MOVE.L (An)+,Dn (R0029) */
    test_move_l_pi_dn_returns_ok_and_advances_pc();
    test_move_l_pi_dn_fetches_from_original_address_and_increments_by_four_after();
    test_move_l_pi_dn_sets_n_for_negative_result();
    test_move_l_pi_dn_sets_z_for_zero_result();
    test_move_l_pi_dn_clears_v_and_c_unconditionally();
    test_move_l_pi_dn_leaves_x_unaffected_when_set();
    test_move_l_pi_dn_leaves_x_unaffected_when_clear();
    test_move_l_pi_dn_leaves_system_byte_unaffected();
    test_move_l_pi_dn_targets_correct_registers_only();
    test_move_l_pi_dn_uses_usp_for_a7_in_user_mode();
    test_move_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_pi_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_pi_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_pi_dn_is_deterministic_across_instances();
    test_move_l_pi_dn_repeated_n_times_walks_through_memory();

    /* MOVE.L Dn,(An)+ (R0030) */
    test_move_l_dn_pi_returns_ok_and_advances_pc();
    test_move_l_dn_pi_stores_to_original_address_and_increments_by_four_after();
    test_move_l_dn_pi_leaves_source_register_unchanged();
    test_move_l_dn_pi_sets_n_for_negative_value();
    test_move_l_dn_pi_sets_z_for_zero_value();
    test_move_l_dn_pi_clears_v_and_c_unconditionally();
    test_move_l_dn_pi_leaves_x_unaffected_when_set();
    test_move_l_dn_pi_leaves_x_unaffected_when_clear();
    test_move_l_dn_pi_leaves_system_byte_unaffected();
    test_move_l_dn_pi_targets_correct_registers_and_memory_only();
    test_move_l_dn_pi_uses_usp_for_a7_in_user_mode();
    test_move_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_pi_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_pi_does_not_misdecode_plain_indirect_shape();
    test_move_l_dn_pi_is_deterministic_across_instances();
    test_move_l_dn_pi_repeated_n_times_walks_through_memory();

    /* MOVE.B (An)+,Dn (R0031) */
    test_move_b_pi_dn_returns_ok_and_advances_pc();
    test_move_b_pi_dn_fetches_from_original_address_and_increments_by_one_after();
    test_move_b_pi_dn_sets_n_for_negative_result();
    test_move_b_pi_dn_sets_z_for_zero_result();
    test_move_b_pi_dn_clears_v_and_c_unconditionally();
    test_move_b_pi_dn_leaves_x_unaffected_when_set();
    test_move_b_pi_dn_leaves_x_unaffected_when_clear();
    test_move_b_pi_dn_leaves_system_byte_unaffected();
    test_move_b_pi_dn_preserves_destination_upper_bits();
    test_move_b_pi_dn_targets_correct_registers_only();
    test_move_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_move_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_move_b_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_pi_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_pi_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_pi_dn_is_deterministic_across_instances();
    test_move_b_pi_dn_repeated_n_times_walks_through_memory();

    /* MOVE.W (An)+,Dn (R0031) */
    test_move_w_pi_dn_returns_ok_and_advances_pc();
    test_move_w_pi_dn_fetches_from_original_address_and_increments_by_two_after();
    test_move_w_pi_dn_sets_n_for_negative_result();
    test_move_w_pi_dn_sets_z_for_zero_result();
    test_move_w_pi_dn_clears_v_and_c_unconditionally();
    test_move_w_pi_dn_leaves_x_unaffected_when_set();
    test_move_w_pi_dn_leaves_x_unaffected_when_clear();
    test_move_w_pi_dn_leaves_system_byte_unaffected();
    test_move_w_pi_dn_preserves_destination_upper_bits();
    test_move_w_pi_dn_targets_correct_registers_only();
    test_move_w_pi_dn_uses_usp_for_a7_in_user_mode();
    test_move_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_pi_dn_does_not_misdecode_an_direct_source_shape();
    test_move_w_pi_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_pi_dn_is_deterministic_across_instances();
    test_move_w_pi_dn_repeated_n_times_walks_through_memory();

    /* MOVE.B Dn,(An)+ (R0032) */
    test_move_b_dn_pi_returns_ok_and_advances_pc();
    test_move_b_dn_pi_stores_to_original_address_and_increments_by_one_after();
    test_move_b_dn_pi_leaves_source_register_unchanged();
    test_move_b_dn_pi_sets_n_for_negative_value();
    test_move_b_dn_pi_sets_z_for_zero_value();
    test_move_b_dn_pi_clears_v_and_c_unconditionally();
    test_move_b_dn_pi_leaves_x_unaffected_when_set();
    test_move_b_dn_pi_leaves_x_unaffected_when_clear();
    test_move_b_dn_pi_leaves_system_byte_unaffected();
    test_move_b_dn_pi_targets_correct_registers_and_memory_only();
    test_move_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_move_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_move_b_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_pi_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_pi_does_not_misdecode_plain_indirect_shape();
    test_move_b_dn_pi_is_deterministic_across_instances();
    test_move_b_dn_pi_repeated_n_times_walks_through_memory();

    /* MOVE.W Dn,(An)+ (R0032) */
    test_move_w_dn_pi_returns_ok_and_advances_pc();
    test_move_w_dn_pi_stores_to_original_address_and_increments_by_two_after();
    test_move_w_dn_pi_leaves_source_register_unchanged();
    test_move_w_dn_pi_sets_n_for_negative_value();
    test_move_w_dn_pi_sets_z_for_zero_value();
    test_move_w_dn_pi_clears_v_and_c_unconditionally();
    test_move_w_dn_pi_leaves_x_unaffected_when_set();
    test_move_w_dn_pi_leaves_x_unaffected_when_clear();
    test_move_w_dn_pi_leaves_system_byte_unaffected();
    test_move_w_dn_pi_targets_correct_registers_and_memory_only();
    test_move_w_dn_pi_uses_usp_for_a7_in_user_mode();
    test_move_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_dn_pi_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_pi_does_not_misdecode_movea_shaped_opcode();
    test_move_w_dn_pi_does_not_misdecode_plain_indirect_shape();
    test_move_w_dn_pi_is_deterministic_across_instances();
    test_move_w_dn_pi_repeated_n_times_walks_through_memory();

    /* MOVE.L -(An),Dn (R0033) */
    test_move_l_pd_dn_returns_ok_and_advances_pc();
    test_move_l_pd_dn_fetches_from_new_decremented_address_not_original();
    test_move_l_pd_dn_sets_n_for_negative_result();
    test_move_l_pd_dn_sets_z_for_zero_result();
    test_move_l_pd_dn_clears_v_and_c_unconditionally();
    test_move_l_pd_dn_leaves_x_unaffected_when_set();
    test_move_l_pd_dn_leaves_x_unaffected_when_clear();
    test_move_l_pd_dn_leaves_system_byte_unaffected();
    test_move_l_pd_dn_targets_correct_registers_only();
    test_move_l_pd_dn_uses_usp_for_a7_in_user_mode();
    test_move_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_pd_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_pd_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_pd_dn_does_not_misdecode_postincrement_shape();
    test_move_l_pd_dn_is_deterministic_across_instances();
    test_move_l_pd_dn_repeated_n_times_walks_backward_through_memory();

    /* MOVE.L Dn,-(An) (R0034) */
    test_move_l_dn_pd_returns_ok_and_advances_pc();
    test_move_l_dn_pd_stores_to_new_decremented_address_not_original();
    test_move_l_dn_pd_leaves_source_register_unchanged();
    test_move_l_dn_pd_sets_n_for_negative_value();
    test_move_l_dn_pd_sets_z_for_zero_value();
    test_move_l_dn_pd_clears_v_and_c_unconditionally();
    test_move_l_dn_pd_leaves_x_unaffected_when_set();
    test_move_l_dn_pd_leaves_x_unaffected_when_clear();
    test_move_l_dn_pd_leaves_system_byte_unaffected();
    test_move_l_dn_pd_targets_correct_registers_and_memory_only();
    test_move_l_dn_pd_uses_usp_for_a7_in_user_mode();
    test_move_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_pd_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_pd_does_not_misdecode_plain_indirect_shape();
    test_move_l_dn_pd_does_not_misdecode_postincrement_shape();
    test_move_l_dn_pd_is_deterministic_across_instances();
    test_move_l_dn_pd_repeated_n_times_walks_backward_through_memory();

    /* MOVE.B -(An),Dn (R0035) */
    test_move_b_pd_dn_returns_ok_and_advances_pc();
    test_move_b_pd_dn_fetches_from_new_decremented_address_not_original();
    test_move_b_pd_dn_sets_n_for_negative_result();
    test_move_b_pd_dn_sets_z_for_zero_result();
    test_move_b_pd_dn_clears_v_and_c_unconditionally();
    test_move_b_pd_dn_leaves_x_unaffected_when_set();
    test_move_b_pd_dn_leaves_x_unaffected_when_clear();
    test_move_b_pd_dn_leaves_system_byte_unaffected();
    test_move_b_pd_dn_preserves_destination_upper_bits();
    test_move_b_pd_dn_targets_correct_registers_only();
    test_move_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_move_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_move_b_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_pd_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_pd_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_pd_dn_does_not_misdecode_postincrement_shape();
    test_move_b_pd_dn_is_deterministic_across_instances();
    test_move_b_pd_dn_repeated_n_times_walks_backward_through_memory();

    /* MOVE.W -(An),Dn (R0035) */
    test_move_w_pd_dn_returns_ok_and_advances_pc();
    test_move_w_pd_dn_fetches_from_new_decremented_address_not_original();
    test_move_w_pd_dn_sets_n_for_negative_result();
    test_move_w_pd_dn_sets_z_for_zero_result();
    test_move_w_pd_dn_clears_v_and_c_unconditionally();
    test_move_w_pd_dn_leaves_x_unaffected_when_set();
    test_move_w_pd_dn_leaves_x_unaffected_when_clear();
    test_move_w_pd_dn_leaves_system_byte_unaffected();
    test_move_w_pd_dn_preserves_destination_upper_bits();
    test_move_w_pd_dn_targets_correct_registers_only();
    test_move_w_pd_dn_uses_usp_for_a7_in_user_mode();
    test_move_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_pd_dn_does_not_misdecode_an_direct_source_shape();
    test_move_w_pd_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_pd_dn_does_not_misdecode_postincrement_shape();
    test_move_w_pd_dn_is_deterministic_across_instances();
    test_move_w_pd_dn_repeated_n_times_walks_backward_through_memory();

    /* MOVE.B Dn,-(An) (R0036) */
    test_move_b_dn_pd_returns_ok_and_advances_pc();
    test_move_b_dn_pd_stores_to_new_decremented_address_not_original();
    test_move_b_dn_pd_leaves_source_register_unchanged();
    test_move_b_dn_pd_sets_n_for_negative_value();
    test_move_b_dn_pd_sets_z_for_zero_value();
    test_move_b_dn_pd_clears_v_and_c_unconditionally();
    test_move_b_dn_pd_leaves_x_unaffected_when_set();
    test_move_b_dn_pd_leaves_x_unaffected_when_clear();
    test_move_b_dn_pd_leaves_system_byte_unaffected();
    test_move_b_dn_pd_targets_correct_registers_and_memory_only();
    test_move_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_move_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_move_b_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_pd_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_pd_does_not_misdecode_plain_indirect_shape();
    test_move_b_dn_pd_does_not_misdecode_postincrement_shape();
    test_move_b_dn_pd_is_deterministic_across_instances();
    test_move_b_dn_pd_repeated_n_times_walks_backward_through_memory();

    /* MOVE.W Dn,-(An) (R0036) */
    test_move_w_dn_pd_returns_ok_and_advances_pc();
    test_move_w_dn_pd_stores_to_new_decremented_address_not_original();
    test_move_w_dn_pd_leaves_source_register_unchanged();
    test_move_w_dn_pd_sets_n_for_negative_value();
    test_move_w_dn_pd_sets_z_for_zero_value();
    test_move_w_dn_pd_clears_v_and_c_unconditionally();
    test_move_w_dn_pd_leaves_x_unaffected_when_set();
    test_move_w_dn_pd_leaves_x_unaffected_when_clear();
    test_move_w_dn_pd_leaves_system_byte_unaffected();
    test_move_w_dn_pd_targets_correct_registers_and_memory_only();
    test_move_w_dn_pd_uses_usp_for_a7_in_user_mode();
    test_move_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_dn_pd_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_pd_does_not_misdecode_movea_shaped_opcode();
    test_move_w_dn_pd_does_not_misdecode_plain_indirect_shape();
    test_move_w_dn_pd_does_not_misdecode_postincrement_shape();
    test_move_w_dn_pd_is_deterministic_across_instances();
    test_move_w_dn_pd_repeated_n_times_walks_backward_through_memory();

    /* MOVE.L (d16,An),Dn (R0037) */
    test_move_l_di_dn_returns_ok_and_advances_pc();
    test_move_l_di_dn_fetches_value_from_effective_address();
    test_move_l_di_dn_adds_positive_displacement();
    test_move_l_di_dn_adds_negative_displacement();
    test_move_l_di_dn_zero_displacement_behaves_like_plain_indirect();
    test_move_l_di_dn_leaves_address_register_unchanged();
    test_move_l_di_dn_sets_n_for_negative_result();
    test_move_l_di_dn_sets_z_for_zero_result();
    test_move_l_di_dn_clears_v_and_c_unconditionally();
    test_move_l_di_dn_leaves_x_unaffected_when_set();
    test_move_l_di_dn_leaves_x_unaffected_when_clear();
    test_move_l_di_dn_leaves_system_byte_unaffected();
    test_move_l_di_dn_targets_correct_registers_only();
    test_move_l_di_dn_uses_usp_for_a7_in_user_mode();
    test_move_l_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_di_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_di_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_di_dn_does_not_misdecode_postincrement_shape();
    test_move_l_di_dn_does_not_misdecode_predecrement_shape();
    test_move_l_di_dn_is_deterministic_across_instances();
    test_move_l_di_dn_repeated_n_times_is_reproducible();

    /* MOVE.L Dn,(d16,An) (R0038) */
    test_move_l_dn_di_returns_ok_and_advances_pc();
    test_move_l_dn_di_stores_to_effective_address();
    test_move_l_dn_di_adds_positive_displacement();
    test_move_l_dn_di_adds_negative_displacement();
    test_move_l_dn_di_zero_displacement_behaves_like_plain_indirect_write();
    test_move_l_dn_di_leaves_source_register_unchanged();
    test_move_l_dn_di_leaves_address_register_unchanged();
    test_move_l_dn_di_sets_n_for_negative_value();
    test_move_l_dn_di_sets_z_for_zero_value();
    test_move_l_dn_di_clears_v_and_c_unconditionally();
    test_move_l_dn_di_leaves_x_unaffected_when_set();
    test_move_l_dn_di_leaves_x_unaffected_when_clear();
    test_move_l_dn_di_leaves_system_byte_unaffected();
    test_move_l_dn_di_targets_correct_registers_and_memory_only();
    test_move_l_dn_di_uses_usp_for_a7_in_user_mode();
    test_move_l_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_move_l_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_di_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_di_does_not_misdecode_plain_indirect_shape();
    test_move_l_dn_di_does_not_misdecode_postincrement_shape();
    test_move_l_dn_di_does_not_misdecode_predecrement_shape();
    test_move_l_dn_di_is_deterministic_across_instances();
    test_move_l_dn_di_repeated_n_times_is_reproducible();

    /* MOVE.B (d16,An),Dn (R0039) */
    test_move_b_di_dn_returns_ok_and_advances_pc();
    test_move_b_di_dn_fetches_value_from_effective_address();
    test_move_b_di_dn_preserves_destination_upper_bits();
    test_move_b_di_dn_adds_positive_displacement();
    test_move_b_di_dn_adds_negative_displacement();
    test_move_b_di_dn_zero_displacement_behaves_like_plain_indirect();
    test_move_b_di_dn_leaves_address_register_unchanged();
    test_move_b_di_dn_sets_n_for_negative_value();
    test_move_b_di_dn_sets_z_for_zero_value();
    test_move_b_di_dn_clears_v_and_c_unconditionally();
    test_move_b_di_dn_leaves_x_unaffected_when_set();
    test_move_b_di_dn_leaves_x_unaffected_when_clear();
    test_move_b_di_dn_leaves_system_byte_unaffected();
    test_move_b_di_dn_targets_correct_registers_only();
    test_move_b_di_dn_uses_usp_for_a7_in_user_mode();
    test_move_b_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_di_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_di_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_di_dn_does_not_misdecode_postincrement_shape();
    test_move_b_di_dn_does_not_misdecode_predecrement_shape();
    test_move_b_di_dn_is_deterministic_across_instances();
    test_move_b_di_dn_repeated_n_times_is_reproducible();

    /* MOVE.W (d16,An),Dn (R0039) */
    test_move_w_di_dn_returns_ok_and_advances_pc();
    test_move_w_di_dn_fetches_value_from_effective_address();
    test_move_w_di_dn_preserves_destination_upper_bits();
    test_move_w_di_dn_adds_positive_displacement();
    test_move_w_di_dn_adds_negative_displacement();
    test_move_w_di_dn_zero_displacement_behaves_like_plain_indirect();
    test_move_w_di_dn_leaves_address_register_unchanged();
    test_move_w_di_dn_sets_n_for_negative_value();
    test_move_w_di_dn_sets_z_for_zero_value();
    test_move_w_di_dn_clears_v_and_c_unconditionally();
    test_move_w_di_dn_leaves_x_unaffected_when_set();
    test_move_w_di_dn_leaves_x_unaffected_when_clear();
    test_move_w_di_dn_leaves_system_byte_unaffected();
    test_move_w_di_dn_targets_correct_registers_only();
    test_move_w_di_dn_uses_usp_for_a7_in_user_mode();
    test_move_w_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_di_dn_does_not_misdecode_movea_shaped_opcode();
    test_move_w_di_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_di_dn_does_not_misdecode_postincrement_shape();
    test_move_w_di_dn_does_not_misdecode_predecrement_shape();
    test_move_w_di_dn_is_deterministic_across_instances();
    test_move_w_di_dn_repeated_n_times_is_reproducible();

    /* MOVE.B Dn,(d16,An) (R0040) */
    test_move_b_dn_di_returns_ok_and_advances_pc();
    test_move_b_dn_di_stores_to_effective_address();
    test_move_b_dn_di_adds_positive_displacement();
    test_move_b_dn_di_adds_negative_displacement();
    test_move_b_dn_di_zero_displacement_behaves_like_plain_indirect_write();
    test_move_b_dn_di_leaves_source_register_unchanged();
    test_move_b_dn_di_leaves_address_register_unchanged();
    test_move_b_dn_di_sets_n_for_negative_value();
    test_move_b_dn_di_sets_z_for_zero_value();
    test_move_b_dn_di_clears_v_and_c_unconditionally();
    test_move_b_dn_di_leaves_x_unaffected_when_set();
    test_move_b_dn_di_leaves_x_unaffected_when_clear();
    test_move_b_dn_di_leaves_system_byte_unaffected();
    test_move_b_dn_di_targets_correct_registers_and_memory_only();
    test_move_b_dn_di_uses_usp_for_a7_in_user_mode();
    test_move_b_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_move_b_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_di_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_di_does_not_misdecode_plain_indirect_shape();
    test_move_b_dn_di_does_not_misdecode_postincrement_shape();
    test_move_b_dn_di_does_not_misdecode_predecrement_shape();
    test_move_b_dn_di_is_deterministic_across_instances();
    test_move_b_dn_di_repeated_n_times_is_reproducible();

    /* MOVE.W Dn,(d16,An) (R0040) */
    test_move_w_dn_di_returns_ok_and_advances_pc();
    test_move_w_dn_di_stores_to_effective_address();
    test_move_w_dn_di_adds_positive_displacement();
    test_move_w_dn_di_adds_negative_displacement();
    test_move_w_dn_di_zero_displacement_behaves_like_plain_indirect_write();
    test_move_w_dn_di_leaves_source_register_unchanged();
    test_move_w_dn_di_leaves_address_register_unchanged();
    test_move_w_dn_di_sets_n_for_negative_value();
    test_move_w_dn_di_sets_z_for_zero_value();
    test_move_w_dn_di_clears_v_and_c_unconditionally();
    test_move_w_dn_di_leaves_x_unaffected_when_set();
    test_move_w_dn_di_leaves_x_unaffected_when_clear();
    test_move_w_dn_di_leaves_system_byte_unaffected();
    test_move_w_dn_di_targets_correct_registers_and_memory_only();
    test_move_w_dn_di_uses_usp_for_a7_in_user_mode();
    test_move_w_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_move_w_dn_di_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_di_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_di_does_not_misdecode_movea_shaped_opcode();
    test_move_w_dn_di_does_not_misdecode_plain_indirect_shape();
    test_move_w_dn_di_does_not_misdecode_postincrement_shape();
    test_move_w_dn_di_does_not_misdecode_predecrement_shape();
    test_move_w_dn_di_is_deterministic_across_instances();
    test_move_w_dn_di_repeated_n_times_is_reproducible();

    /* MOVE.L (d8,An,Xn),Dn (R0041) */
    test_move_l_ix_dn_returns_ok_and_advances_pc();
    test_move_l_ix_dn_fetches_value_from_effective_address();
    test_move_l_ix_dn_uses_data_register_as_index_word_sized();
    test_move_l_ix_dn_uses_data_register_as_index_long_sized();
    test_move_l_ix_dn_uses_address_register_as_index_word_sized();
    test_move_l_ix_dn_uses_address_register_as_index_long_sized();
    test_move_l_ix_dn_adds_positive_displacement();
    test_move_l_ix_dn_adds_negative_displacement();
    test_move_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect();
    test_move_l_ix_dn_leaves_address_register_unchanged();
    test_move_l_ix_dn_leaves_index_register_unchanged();
    test_move_l_ix_dn_sets_n_for_negative_result();
    test_move_l_ix_dn_sets_z_for_zero_result();
    test_move_l_ix_dn_clears_v_and_c_unconditionally();
    test_move_l_ix_dn_leaves_x_unaffected_when_set();
    test_move_l_ix_dn_leaves_x_unaffected_when_clear();
    test_move_l_ix_dn_leaves_system_byte_unaffected();
    test_move_l_ix_dn_targets_correct_registers_only();
    test_move_l_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_move_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_move_l_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_move_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_ix_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_ix_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_ix_dn_does_not_misdecode_postincrement_shape();
    test_move_l_ix_dn_does_not_misdecode_predecrement_shape();
    test_move_l_ix_dn_does_not_misdecode_displacement_shape();
    test_move_l_ix_dn_is_deterministic_across_instances();
    test_move_l_ix_dn_repeated_n_times_is_reproducible();

    /* MOVE.L Dn,(d8,An,Xn) (R0042) */
    test_move_l_dn_ix_returns_ok_and_advances_pc();
    test_move_l_dn_ix_stores_to_effective_address();
    test_move_l_dn_ix_uses_data_register_as_index_word_sized();
    test_move_l_dn_ix_uses_data_register_as_index_long_sized();
    test_move_l_dn_ix_uses_address_register_as_index_word_sized();
    test_move_l_dn_ix_uses_address_register_as_index_long_sized();
    test_move_l_dn_ix_adds_positive_displacement();
    test_move_l_dn_ix_adds_negative_displacement();
    test_move_l_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write();
    test_move_l_dn_ix_leaves_source_register_unchanged();
    test_move_l_dn_ix_leaves_address_register_unchanged();
    test_move_l_dn_ix_leaves_index_register_unchanged();
    test_move_l_dn_ix_sets_n_for_negative_value();
    test_move_l_dn_ix_sets_z_for_zero_value();
    test_move_l_dn_ix_clears_v_and_c_unconditionally();
    test_move_l_dn_ix_leaves_x_unaffected_when_set();
    test_move_l_dn_ix_leaves_x_unaffected_when_clear();
    test_move_l_dn_ix_leaves_system_byte_unaffected();
    test_move_l_dn_ix_targets_correct_registers_and_memory_only();
    test_move_l_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_move_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_move_l_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_move_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_l_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_ix_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_ix_does_not_misdecode_plain_indirect_shape();
    test_move_l_dn_ix_does_not_misdecode_postincrement_shape();
    test_move_l_dn_ix_does_not_misdecode_predecrement_shape();
    test_move_l_dn_ix_does_not_misdecode_displacement_shape();
    test_move_l_dn_ix_is_deterministic_across_instances();
    test_move_l_dn_ix_repeated_n_times_is_reproducible();

    /* MOVE.B (d8,An,Xn),Dn (R0043) */
    test_move_b_ix_dn_returns_ok_and_advances_pc();
    test_move_b_ix_dn_fetches_value_from_effective_address();
    test_move_b_ix_dn_preserves_destination_upper_bits();
    test_move_b_ix_dn_uses_data_register_as_index_word_sized();
    test_move_b_ix_dn_uses_data_register_as_index_long_sized();
    test_move_b_ix_dn_uses_address_register_as_index_word_sized();
    test_move_b_ix_dn_uses_address_register_as_index_long_sized();
    test_move_b_ix_dn_adds_positive_displacement();
    test_move_b_ix_dn_adds_negative_displacement();
    test_move_b_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect();
    test_move_b_ix_dn_leaves_address_register_unchanged();
    test_move_b_ix_dn_leaves_index_register_unchanged();
    test_move_b_ix_dn_sets_n_for_negative_value();
    test_move_b_ix_dn_sets_z_for_zero_value();
    test_move_b_ix_dn_clears_v_and_c_unconditionally();
    test_move_b_ix_dn_leaves_x_unaffected_when_set();
    test_move_b_ix_dn_leaves_x_unaffected_when_clear();
    test_move_b_ix_dn_leaves_system_byte_unaffected();
    test_move_b_ix_dn_targets_correct_registers_only();
    test_move_b_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_move_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_move_b_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_move_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_ix_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_ix_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_ix_dn_does_not_misdecode_postincrement_shape();
    test_move_b_ix_dn_does_not_misdecode_predecrement_shape();
    test_move_b_ix_dn_does_not_misdecode_displacement_shape();
    test_move_b_ix_dn_is_deterministic_across_instances();
    test_move_b_ix_dn_repeated_n_times_is_reproducible();

    /* MOVE.W (d8,An,Xn),Dn (R0043) */
    test_move_w_ix_dn_returns_ok_and_advances_pc();
    test_move_w_ix_dn_fetches_value_from_effective_address();
    test_move_w_ix_dn_preserves_destination_upper_bits();
    test_move_w_ix_dn_uses_data_register_as_index_word_sized();
    test_move_w_ix_dn_uses_data_register_as_index_long_sized();
    test_move_w_ix_dn_uses_address_register_as_index_word_sized();
    test_move_w_ix_dn_uses_address_register_as_index_long_sized();
    test_move_w_ix_dn_adds_positive_displacement();
    test_move_w_ix_dn_adds_negative_displacement();
    test_move_w_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect();
    test_move_w_ix_dn_leaves_address_register_unchanged();
    test_move_w_ix_dn_leaves_index_register_unchanged();
    test_move_w_ix_dn_sets_n_for_negative_value();
    test_move_w_ix_dn_sets_z_for_zero_value();
    test_move_w_ix_dn_clears_v_and_c_unconditionally();
    test_move_w_ix_dn_leaves_x_unaffected_when_set();
    test_move_w_ix_dn_leaves_x_unaffected_when_clear();
    test_move_w_ix_dn_leaves_system_byte_unaffected();
    test_move_w_ix_dn_targets_correct_registers_only();
    test_move_w_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_move_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_move_w_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_move_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_ix_dn_does_not_misdecode_movea_shaped_opcode();
    test_move_w_ix_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_ix_dn_does_not_misdecode_postincrement_shape();
    test_move_w_ix_dn_does_not_misdecode_predecrement_shape();
    test_move_w_ix_dn_does_not_misdecode_displacement_shape();
    test_move_w_ix_dn_is_deterministic_across_instances();
    test_move_w_ix_dn_repeated_n_times_is_reproducible();

    /* MOVE.B Dn,(d8,An,Xn) (R0044) */
    test_move_b_dn_ix_returns_ok_and_advances_pc();
    test_move_b_dn_ix_stores_to_effective_address();
    test_move_b_dn_ix_uses_data_register_as_index_word_sized();
    test_move_b_dn_ix_uses_data_register_as_index_long_sized();
    test_move_b_dn_ix_uses_address_register_as_index_word_sized();
    test_move_b_dn_ix_uses_address_register_as_index_long_sized();
    test_move_b_dn_ix_adds_positive_displacement();
    test_move_b_dn_ix_adds_negative_displacement();
    test_move_b_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write();
    test_move_b_dn_ix_leaves_source_register_unchanged();
    test_move_b_dn_ix_leaves_address_register_unchanged();
    test_move_b_dn_ix_leaves_index_register_unchanged();
    test_move_b_dn_ix_sets_n_for_negative_value();
    test_move_b_dn_ix_sets_z_for_zero_value();
    test_move_b_dn_ix_clears_v_and_c_unconditionally();
    test_move_b_dn_ix_leaves_x_unaffected_when_set();
    test_move_b_dn_ix_leaves_x_unaffected_when_clear();
    test_move_b_dn_ix_leaves_system_byte_unaffected();
    test_move_b_dn_ix_targets_correct_registers_and_memory_only();
    test_move_b_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_move_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_move_b_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_move_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_b_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_ix_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_ix_does_not_misdecode_plain_indirect_shape();
    test_move_b_dn_ix_does_not_misdecode_postincrement_shape();
    test_move_b_dn_ix_does_not_misdecode_predecrement_shape();
    test_move_b_dn_ix_does_not_misdecode_displacement_shape();
    test_move_b_dn_ix_is_deterministic_across_instances();
    test_move_b_dn_ix_repeated_n_times_is_reproducible();

    /* MOVE.W Dn,(d8,An,Xn) (R0044) */
    test_move_w_dn_ix_returns_ok_and_advances_pc();
    test_move_w_dn_ix_stores_to_effective_address();
    test_move_w_dn_ix_uses_data_register_as_index_word_sized();
    test_move_w_dn_ix_uses_data_register_as_index_long_sized();
    test_move_w_dn_ix_uses_address_register_as_index_word_sized();
    test_move_w_dn_ix_uses_address_register_as_index_long_sized();
    test_move_w_dn_ix_adds_positive_displacement();
    test_move_w_dn_ix_adds_negative_displacement();
    test_move_w_dn_ix_zero_index_and_displacement_behaves_like_plain_indirect_write();
    test_move_w_dn_ix_leaves_source_register_unchanged();
    test_move_w_dn_ix_leaves_address_register_unchanged();
    test_move_w_dn_ix_leaves_index_register_unchanged();
    test_move_w_dn_ix_sets_n_for_negative_value();
    test_move_w_dn_ix_sets_z_for_zero_value();
    test_move_w_dn_ix_clears_v_and_c_unconditionally();
    test_move_w_dn_ix_leaves_x_unaffected_when_set();
    test_move_w_dn_ix_leaves_x_unaffected_when_clear();
    test_move_w_dn_ix_leaves_system_byte_unaffected();
    test_move_w_dn_ix_targets_correct_registers_and_memory_only();
    test_move_w_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_move_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_move_w_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_move_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_w_dn_ix_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_ix_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_ix_does_not_misdecode_movea_shaped_opcode();
    test_move_w_dn_ix_does_not_misdecode_plain_indirect_shape();
    test_move_w_dn_ix_does_not_misdecode_postincrement_shape();
    test_move_w_dn_ix_does_not_misdecode_predecrement_shape();
    test_move_w_dn_ix_does_not_misdecode_displacement_shape();
    test_move_w_dn_ix_is_deterministic_across_instances();
    test_move_w_dn_ix_repeated_n_times_is_reproducible();

    /* MOVE.L (xxx).W,Dn (R0045) */
    test_move_l_aw_dn_returns_ok_and_advances_pc();
    test_move_l_aw_dn_fetches_value_from_effective_address();
    test_move_l_aw_dn_sign_extends_high_addresses();
    test_move_l_aw_dn_zero_address();
    test_move_l_aw_dn_sets_n_for_negative_result();
    test_move_l_aw_dn_sets_z_for_zero_result();
    test_move_l_aw_dn_clears_v_and_c_unconditionally();
    test_move_l_aw_dn_leaves_x_unaffected_when_set();
    test_move_l_aw_dn_leaves_x_unaffected_when_clear();
    test_move_l_aw_dn_leaves_system_byte_unaffected();
    test_move_l_aw_dn_targets_correct_registers_only();
    test_move_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_aw_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_aw_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_aw_dn_does_not_misdecode_postincrement_shape();
    test_move_l_aw_dn_does_not_misdecode_predecrement_shape();
    test_move_l_aw_dn_does_not_misdecode_displacement_shape();
    test_move_l_aw_dn_does_not_misdecode_indexed_shape();
    test_move_l_aw_dn_is_deterministic_across_instances();
    test_move_l_aw_dn_repeated_n_times_is_reproducible();

    test_move_l_dn_aw_returns_ok_and_advances_pc();
    test_move_l_dn_aw_stores_to_effective_address();
    test_move_l_dn_aw_sign_extends_high_addresses();
    test_move_l_dn_aw_zero_address();
    test_move_l_dn_aw_leaves_source_register_unchanged();
    test_move_l_dn_aw_sets_n_for_negative_value();
    test_move_l_dn_aw_sets_z_for_zero_value();
    test_move_l_dn_aw_clears_v_and_c_unconditionally();
    test_move_l_dn_aw_leaves_x_unaffected_when_set();
    test_move_l_dn_aw_leaves_x_unaffected_when_clear();
    test_move_l_dn_aw_leaves_system_byte_unaffected();
    test_move_l_dn_aw_targets_correct_registers_and_memory_only();
    test_move_l_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_aw_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_aw_does_not_misdecode_plain_indirect_shape();
    test_move_l_dn_aw_does_not_misdecode_postincrement_shape();
    test_move_l_dn_aw_does_not_misdecode_predecrement_shape();
    test_move_l_dn_aw_does_not_misdecode_displacement_shape();
    test_move_l_dn_aw_does_not_misdecode_indexed_shape();
    test_move_l_dn_aw_is_deterministic_across_instances();
    test_move_l_dn_aw_repeated_n_times_is_reproducible();

    test_move_b_aw_dn_returns_ok_and_advances_pc();
    test_move_b_aw_dn_fetches_value_from_effective_address();
    test_move_b_aw_dn_preserves_destination_upper_bits();
    test_move_b_aw_dn_sign_extends_high_addresses();
    test_move_b_aw_dn_sets_n_for_negative_value();
    test_move_b_aw_dn_sets_z_for_zero_value();
    test_move_b_aw_dn_clears_v_and_c_unconditionally();
    test_move_b_aw_dn_leaves_x_unaffected_when_set();
    test_move_b_aw_dn_leaves_x_unaffected_when_clear();
    test_move_b_aw_dn_leaves_system_byte_unaffected();
    test_move_b_aw_dn_targets_correct_registers_only();
    test_move_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_aw_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_aw_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_aw_dn_does_not_misdecode_postincrement_shape();
    test_move_b_aw_dn_does_not_misdecode_predecrement_shape();
    test_move_b_aw_dn_does_not_misdecode_displacement_shape();
    test_move_b_aw_dn_does_not_misdecode_indexed_shape();
    test_move_b_aw_dn_is_deterministic_across_instances();
    test_move_b_aw_dn_repeated_n_times_is_reproducible();

    test_move_w_aw_dn_returns_ok_and_advances_pc();
    test_move_w_aw_dn_fetches_value_from_effective_address();
    test_move_w_aw_dn_preserves_destination_upper_bits();
    test_move_w_aw_dn_sign_extends_high_addresses();
    test_move_w_aw_dn_sets_n_for_negative_value();
    test_move_w_aw_dn_sets_z_for_zero_value();
    test_move_w_aw_dn_clears_v_and_c_unconditionally();
    test_move_w_aw_dn_leaves_x_unaffected_when_set();
    test_move_w_aw_dn_leaves_x_unaffected_when_clear();
    test_move_w_aw_dn_leaves_system_byte_unaffected();
    test_move_w_aw_dn_targets_correct_registers_only();
    test_move_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_aw_dn_does_not_misdecode_movea_shaped_opcode();
    test_move_w_aw_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_aw_dn_does_not_misdecode_postincrement_shape();
    test_move_w_aw_dn_does_not_misdecode_predecrement_shape();
    test_move_w_aw_dn_does_not_misdecode_displacement_shape();
    test_move_w_aw_dn_does_not_misdecode_indexed_shape();
    test_move_w_aw_dn_is_deterministic_across_instances();
    test_move_w_aw_dn_repeated_n_times_is_reproducible();

    test_move_b_dn_aw_returns_ok_and_advances_pc();
    test_move_b_dn_aw_stores_to_effective_address();
    test_move_b_dn_aw_sign_extends_high_addresses();
    test_move_b_dn_aw_leaves_source_register_unchanged();
    test_move_b_dn_aw_sets_n_for_negative_value();
    test_move_b_dn_aw_sets_z_for_zero_value();
    test_move_b_dn_aw_clears_v_and_c_unconditionally();
    test_move_b_dn_aw_leaves_x_unaffected_when_set();
    test_move_b_dn_aw_leaves_x_unaffected_when_clear();
    test_move_b_dn_aw_leaves_system_byte_unaffected();
    test_move_b_dn_aw_targets_correct_registers_and_memory_only();
    test_move_b_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_aw_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_aw_does_not_misdecode_plain_indirect_shape();
    test_move_b_dn_aw_does_not_misdecode_postincrement_shape();
    test_move_b_dn_aw_does_not_misdecode_predecrement_shape();
    test_move_b_dn_aw_does_not_misdecode_displacement_shape();
    test_move_b_dn_aw_does_not_misdecode_indexed_shape();
    test_move_b_dn_aw_is_deterministic_across_instances();
    test_move_b_dn_aw_repeated_n_times_is_reproducible();

    test_move_w_dn_aw_returns_ok_and_advances_pc();
    test_move_w_dn_aw_stores_to_effective_address();
    test_move_w_dn_aw_sign_extends_high_addresses();
    test_move_w_dn_aw_leaves_source_register_unchanged();
    test_move_w_dn_aw_sets_n_for_negative_value();
    test_move_w_dn_aw_sets_z_for_zero_value();
    test_move_w_dn_aw_clears_v_and_c_unconditionally();
    test_move_w_dn_aw_leaves_x_unaffected_when_set();
    test_move_w_dn_aw_leaves_x_unaffected_when_clear();
    test_move_w_dn_aw_leaves_system_byte_unaffected();
    test_move_w_dn_aw_targets_correct_registers_and_memory_only();
    test_move_w_dn_aw_extension_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_aw_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_aw_does_not_misdecode_plain_indirect_shape();
    test_move_w_dn_aw_does_not_misdecode_postincrement_shape();
    test_move_w_dn_aw_does_not_misdecode_predecrement_shape();
    test_move_w_dn_aw_does_not_misdecode_displacement_shape();
    test_move_w_dn_aw_does_not_misdecode_indexed_shape();
    test_move_w_dn_aw_is_deterministic_across_instances();
    test_move_w_dn_aw_repeated_n_times_is_reproducible();

    test_move_l_al_dn_returns_ok_and_advances_pc();
    test_move_l_al_dn_fetches_value_from_effective_address();
    test_move_l_al_dn_no_sign_extension_needed();
    test_move_l_al_dn_zero_address();
    test_move_l_al_dn_sets_n_for_negative_result();
    test_move_l_al_dn_sets_z_for_zero_result();
    test_move_l_al_dn_clears_v_and_c_unconditionally();
    test_move_l_al_dn_leaves_x_unaffected_when_set();
    test_move_l_al_dn_leaves_x_unaffected_when_clear();
    test_move_l_al_dn_leaves_system_byte_unaffected();
    test_move_l_al_dn_targets_correct_registers_only();
    test_move_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_al_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_al_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_al_dn_does_not_misdecode_postincrement_shape();
    test_move_l_al_dn_does_not_misdecode_predecrement_shape();
    test_move_l_al_dn_does_not_misdecode_displacement_shape();
    test_move_l_al_dn_does_not_misdecode_indexed_shape();
    test_move_l_al_dn_does_not_misdecode_absolute_short_shape();
    test_move_l_al_dn_is_deterministic_across_instances();
    test_move_l_al_dn_repeated_n_times_is_reproducible();

    test_move_l_dn_al_returns_ok_and_advances_pc();
    test_move_l_dn_al_stores_to_effective_address();
    test_move_l_dn_al_no_sign_extension_needed();
    test_move_l_dn_al_zero_address();
    test_move_l_dn_al_leaves_source_register_unchanged();
    test_move_l_dn_al_sets_n_for_negative_value();
    test_move_l_dn_al_sets_z_for_zero_value();
    test_move_l_dn_al_clears_v_and_c_unconditionally();
    test_move_l_dn_al_leaves_x_unaffected_when_set();
    test_move_l_dn_al_leaves_x_unaffected_when_clear();
    test_move_l_dn_al_leaves_system_byte_unaffected();
    test_move_l_dn_al_targets_correct_registers_and_memory_only();
    test_move_l_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_l_dn_al_does_not_misdecode_movea_shaped_opcode();
    test_move_l_dn_al_does_not_misdecode_plain_indirect_shape();
    test_move_l_dn_al_does_not_misdecode_postincrement_shape();
    test_move_l_dn_al_does_not_misdecode_predecrement_shape();
    test_move_l_dn_al_does_not_misdecode_displacement_shape();
    test_move_l_dn_al_does_not_misdecode_indexed_shape();
    test_move_l_dn_al_does_not_misdecode_absolute_short_shape();
    test_move_l_dn_al_is_deterministic_across_instances();
    test_move_l_dn_al_repeated_n_times_is_reproducible();

    test_move_b_al_dn_returns_ok_and_advances_pc();
    test_move_b_al_dn_fetches_value_from_effective_address();
    test_move_b_al_dn_preserves_destination_upper_bits();
    test_move_b_al_dn_sets_n_for_negative_value();
    test_move_b_al_dn_sets_z_for_zero_value();
    test_move_b_al_dn_clears_v_and_c_unconditionally();
    test_move_b_al_dn_leaves_x_unaffected_when_set();
    test_move_b_al_dn_leaves_x_unaffected_when_clear();
    test_move_b_al_dn_leaves_system_byte_unaffected();
    test_move_b_al_dn_targets_correct_registers_only();
    test_move_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_al_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_al_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_al_dn_does_not_misdecode_postincrement_shape();
    test_move_b_al_dn_does_not_misdecode_predecrement_shape();
    test_move_b_al_dn_does_not_misdecode_displacement_shape();
    test_move_b_al_dn_does_not_misdecode_indexed_shape();
    test_move_b_al_dn_does_not_misdecode_absolute_short_shape();
    test_move_b_al_dn_is_deterministic_across_instances();
    test_move_b_al_dn_repeated_n_times_is_reproducible();

    test_move_w_al_dn_returns_ok_and_advances_pc();
    test_move_w_al_dn_fetches_value_from_effective_address();
    test_move_w_al_dn_preserves_destination_upper_bits();
    test_move_w_al_dn_sets_n_for_negative_value();
    test_move_w_al_dn_sets_z_for_zero_value();
    test_move_w_al_dn_clears_v_and_c_unconditionally();
    test_move_w_al_dn_leaves_x_unaffected_when_set();
    test_move_w_al_dn_leaves_x_unaffected_when_clear();
    test_move_w_al_dn_leaves_system_byte_unaffected();
    test_move_w_al_dn_targets_correct_registers_only();
    test_move_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_al_dn_does_not_misdecode_movea_shaped_opcode();
    test_move_w_al_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_al_dn_does_not_misdecode_postincrement_shape();
    test_move_w_al_dn_does_not_misdecode_predecrement_shape();
    test_move_w_al_dn_does_not_misdecode_displacement_shape();
    test_move_w_al_dn_does_not_misdecode_indexed_shape();
    test_move_w_al_dn_does_not_misdecode_absolute_short_shape();
    test_move_w_al_dn_is_deterministic_across_instances();
    test_move_w_al_dn_repeated_n_times_is_reproducible();

    test_move_b_dn_al_returns_ok_and_advances_pc();
    test_move_b_dn_al_stores_to_effective_address();
    test_move_b_dn_al_leaves_source_register_unchanged();
    test_move_b_dn_al_sets_n_for_negative_value();
    test_move_b_dn_al_sets_z_for_zero_value();
    test_move_b_dn_al_clears_v_and_c_unconditionally();
    test_move_b_dn_al_leaves_x_unaffected_when_set();
    test_move_b_dn_al_leaves_x_unaffected_when_clear();
    test_move_b_dn_al_leaves_system_byte_unaffected();
    test_move_b_dn_al_targets_correct_registers_and_memory_only();
    test_move_b_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_b_dn_al_does_not_misdecode_movea_shaped_opcode();
    test_move_b_dn_al_does_not_misdecode_plain_indirect_shape();
    test_move_b_dn_al_does_not_misdecode_postincrement_shape();
    test_move_b_dn_al_does_not_misdecode_predecrement_shape();
    test_move_b_dn_al_does_not_misdecode_displacement_shape();
    test_move_b_dn_al_does_not_misdecode_indexed_shape();
    test_move_b_dn_al_does_not_misdecode_absolute_short_shape();
    test_move_b_dn_al_is_deterministic_across_instances();
    test_move_b_dn_al_repeated_n_times_is_reproducible();

    test_move_w_dn_al_returns_ok_and_advances_pc();
    test_move_w_dn_al_stores_to_effective_address();
    test_move_w_dn_al_leaves_source_register_unchanged();
    test_move_w_dn_al_sets_n_for_negative_value();
    test_move_w_dn_al_sets_z_for_zero_value();
    test_move_w_dn_al_clears_v_and_c_unconditionally();
    test_move_w_dn_al_leaves_x_unaffected_when_set();
    test_move_w_dn_al_leaves_x_unaffected_when_clear();
    test_move_w_dn_al_leaves_system_byte_unaffected();
    test_move_w_dn_al_targets_correct_registers_and_memory_only();
    test_move_w_dn_al_address_word_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_al_effective_address_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_move_w_dn_al_does_not_misdecode_plain_indirect_shape();
    test_move_w_dn_al_does_not_misdecode_postincrement_shape();
    test_move_w_dn_al_does_not_misdecode_predecrement_shape();
    test_move_w_dn_al_does_not_misdecode_displacement_shape();
    test_move_w_dn_al_does_not_misdecode_indexed_shape();
    test_move_w_dn_al_does_not_misdecode_absolute_short_shape();
    test_move_w_dn_al_is_deterministic_across_instances();
    test_move_w_dn_al_repeated_n_times_is_reproducible();

    test_move_l_pcdi_dn_returns_ok_and_advances_pc();
    test_move_l_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_move_l_pcdi_dn_adds_positive_displacement();
    test_move_l_pcdi_dn_adds_negative_displacement();
    test_move_l_pcdi_dn_sets_n_for_negative_result();
    test_move_l_pcdi_dn_sets_z_for_zero_result();
    test_move_l_pcdi_dn_clears_v_and_c_unconditionally();
    test_move_l_pcdi_dn_leaves_x_unaffected_when_set();
    test_move_l_pcdi_dn_leaves_x_unaffected_when_clear();
    test_move_l_pcdi_dn_leaves_system_byte_unaffected();
    test_move_l_pcdi_dn_targets_correct_registers_only();
    test_move_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_pcdi_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_pcdi_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_pcdi_dn_does_not_misdecode_postincrement_shape();
    test_move_l_pcdi_dn_does_not_misdecode_predecrement_shape();
    test_move_l_pcdi_dn_does_not_misdecode_displacement_shape();
    test_move_l_pcdi_dn_does_not_misdecode_indexed_shape();
    test_move_l_pcdi_dn_does_not_misdecode_absolute_short_shape();
    test_move_l_pcdi_dn_does_not_misdecode_absolute_long_shape();
    test_move_l_pcdi_dn_is_deterministic_across_instances();
    test_move_l_pcdi_dn_repeated_n_times_is_reproducible();

    test_move_b_pcdi_dn_returns_ok_and_advances_pc();
    test_move_b_pcdi_dn_fetches_value_from_effective_address();
    test_move_b_pcdi_dn_preserves_destination_upper_bits();
    test_move_b_pcdi_dn_sets_n_for_negative_value();
    test_move_b_pcdi_dn_sets_z_for_zero_value();
    test_move_b_pcdi_dn_clears_v_and_c_unconditionally();
    test_move_b_pcdi_dn_leaves_x_unaffected_when_set();
    test_move_b_pcdi_dn_leaves_x_unaffected_when_clear();
    test_move_b_pcdi_dn_leaves_system_byte_unaffected();
    test_move_b_pcdi_dn_targets_correct_registers_only();
    test_move_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_b_pcdi_dn_does_not_misdecode_an_direct_source_shape();
    test_move_b_pcdi_dn_does_not_misdecode_plain_indirect_shape();
    test_move_b_pcdi_dn_does_not_misdecode_postincrement_shape();
    test_move_b_pcdi_dn_does_not_misdecode_predecrement_shape();
    test_move_b_pcdi_dn_does_not_misdecode_displacement_shape();
    test_move_b_pcdi_dn_does_not_misdecode_indexed_shape();
    test_move_b_pcdi_dn_does_not_misdecode_absolute_short_shape();
    test_move_b_pcdi_dn_does_not_misdecode_absolute_long_shape();
    test_move_b_pcdi_dn_is_deterministic_across_instances();
    test_move_b_pcdi_dn_repeated_n_times_is_reproducible();

    test_move_w_pcdi_dn_returns_ok_and_advances_pc();
    test_move_w_pcdi_dn_fetches_value_from_effective_address();
    test_move_w_pcdi_dn_preserves_destination_upper_bits();
    test_move_w_pcdi_dn_sets_n_for_negative_value();
    test_move_w_pcdi_dn_sets_z_for_zero_value();
    test_move_w_pcdi_dn_clears_v_and_c_unconditionally();
    test_move_w_pcdi_dn_leaves_x_unaffected_when_set();
    test_move_w_pcdi_dn_leaves_x_unaffected_when_clear();
    test_move_w_pcdi_dn_leaves_system_byte_unaffected();
    test_move_w_pcdi_dn_targets_correct_registers_only();
    test_move_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_w_pcdi_dn_does_not_misdecode_movea_shaped_opcode();
    test_move_w_pcdi_dn_does_not_misdecode_plain_indirect_shape();
    test_move_w_pcdi_dn_does_not_misdecode_postincrement_shape();
    test_move_w_pcdi_dn_does_not_misdecode_predecrement_shape();
    test_move_w_pcdi_dn_does_not_misdecode_displacement_shape();
    test_move_w_pcdi_dn_does_not_misdecode_indexed_shape();
    test_move_w_pcdi_dn_does_not_misdecode_absolute_short_shape();
    test_move_w_pcdi_dn_does_not_misdecode_absolute_long_shape();
    test_move_w_pcdi_dn_is_deterministic_across_instances();
    test_move_w_pcdi_dn_repeated_n_times_is_reproducible();

    /* MOVE.L (d8,PC,Xn),Dn (R0055) */
    test_move_l_pcix_dn_returns_ok_and_advances_pc();
    test_move_l_pcix_dn_base_is_extension_word_address_not_opcode_address();
    test_move_l_pcix_dn_fetches_value_from_effective_address();
    test_move_l_pcix_dn_uses_data_register_as_index_word_sized();
    test_move_l_pcix_dn_uses_data_register_as_index_long_sized();
    test_move_l_pcix_dn_uses_address_register_as_index_word_sized();
    test_move_l_pcix_dn_uses_address_register_as_index_long_sized();
    test_move_l_pcix_dn_adds_positive_displacement();
    test_move_l_pcix_dn_adds_negative_displacement();
    test_move_l_pcix_dn_leaves_index_register_unchanged();
    test_move_l_pcix_dn_sets_n_for_negative_result();
    test_move_l_pcix_dn_sets_z_for_zero_result();
    test_move_l_pcix_dn_clears_v_and_c_unconditionally();
    test_move_l_pcix_dn_leaves_x_unaffected_when_set();
    test_move_l_pcix_dn_leaves_x_unaffected_when_clear();
    test_move_l_pcix_dn_leaves_system_byte_unaffected();
    test_move_l_pcix_dn_targets_correct_registers_only();
    test_move_l_pcix_dn_uses_usp_for_a7_index_in_user_mode();
    test_move_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_move_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_move_l_pcix_dn_does_not_misdecode_an_direct_source_shape();
    test_move_l_pcix_dn_does_not_misdecode_plain_indirect_shape();
    test_move_l_pcix_dn_does_not_misdecode_postincrement_shape();
    test_move_l_pcix_dn_does_not_misdecode_predecrement_shape();
    test_move_l_pcix_dn_does_not_misdecode_displacement_shape();
    test_move_l_pcix_dn_does_not_misdecode_indexed_shape();
    test_move_l_pcix_dn_does_not_misdecode_absolute_short_shape();
    test_move_l_pcix_dn_does_not_misdecode_absolute_long_shape();
    test_move_l_pcix_dn_does_not_misdecode_pcdi_shape();
    test_move_l_pcix_dn_is_deterministic_across_instances();
    test_move_l_pcix_dn_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
