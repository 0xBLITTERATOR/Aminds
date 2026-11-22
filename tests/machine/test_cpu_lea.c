/*
 * test_cpu_lea.c
 *
 * Host-Side Automated Validation for the LEA mnemonic: R0241 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set (test_cpu_add.c, test_cpu_eor.c,
 * test_cpu_addq.c, ...). Same tiny dependency-free [PASS]/[FAIL]
 * style as every prior test_cpu_*.c file.
 *
 * LEA computes an effective address and stores it directly into An -
 * it NEVER touches Memory except to read its own extension words, and
 * NEVER touches the CCR at all (not even N/Z). Covers all seven valid
 * "control" addressing submodes: Address Register Indirect (AI),
 * Displacement (DI), Indexed (IX), Absolute Short (AW), Absolute Long
 * (AL), PC-relative Displacement (PCDI), PC-relative Indexed (PCIX).
 *
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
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

static uint16_t lea_ai_opcode(unsigned an_dst, unsigned an_src)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_AI_MATCH | (an_dst << 9) | an_src);
}

static uint16_t lea_di_opcode(unsigned an_dst, unsigned an_src)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_DI_MATCH | (an_dst << 9) | an_src);
}

static uint16_t lea_ix_opcode(unsigned an_dst, unsigned an_src)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_IX_MATCH | (an_dst << 9) | an_src);
}

static uint16_t lea_aw_opcode(unsigned an_dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_AW_MATCH | (an_dst << 9));
}

static uint16_t lea_al_opcode(unsigned an_dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_AL_MATCH | (an_dst << 9));
}

static uint16_t lea_pcdi_opcode(unsigned an_dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_PCDI_MATCH | (an_dst << 9));
}

static uint16_t lea_pcix_opcode(unsigned an_dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LEA_PCIX_MATCH | (an_dst << 9));
}

static uint16_t lea_ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

/* ===================== LEA (An),An (Address Register Indirect) ===================== */

static void test_lea_ai_returns_ok_and_advances_pc_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ai_returns_ok_and_advances_pc_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, lea_ai_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA (A0),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - Address Register Indirect has no extension words");
}

static void test_lea_ai_loads_source_address_into_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ai_loads_source_address_into_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, lea_ai_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000234u;
    cpu.a[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000234u, "A1 receives A0's own value directly, unmodified");
}

static void test_lea_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, lea_ai_opcode(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000238u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000238u, "A0 (the source) is completely unchanged - LEA never auto-modifies");
}

static void test_lea_ai_leaves_ccr_completely_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t sr_before;

    printf("test_lea_ai_leaves_ccr_completely_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, lea_ai_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x0000023Cu;
    cpu.sr = 0xFFFFu; /* every flag set, including the entire system byte */
    sr_before = cpu.sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == sr_before,
          "*** SR is bit-for-bit UNCHANGED: LEA touches NO flag at all, not even N/Z - "
          "the first instruction in this project's own history with zero CCR effect");
}

static void test_lea_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, lea_ai_opcode(3u, 2u));
    cpu.pc = 0x00000050u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000240u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000240u, "A3 (the destination) receives A2's own value");
    CHECK(cpu.a[2] == 0x00000240u, "A2 (the source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[4] == 0xBEEF0004u
              && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_lea_ai_uses_usp_for_a7_source_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ai_uses_usp_for_a7_source_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, lea_ai_opcode(0u, 7u));
    cpu.pc = 0x00000060u;
    cpu.sr = 0u;
    cpu.usp = 0x00000244u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000244u, "A7-as-source correctly aliases to usp in user mode");
    CHECK(cpu.usp == 0x00000244u, "usp itself is unchanged (LEA never writes back to the source)");
}

static void test_lea_ai_writes_to_ssp_for_a7_destination_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ai_writes_to_ssp_for_a7_destination_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, lea_ai_opcode(7u, 0u));
    cpu.pc = 0x00000070u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x00000248u;
    cpu.usp = 0xDEADBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.ssp == 0x00000248u, "A7-as-destination correctly writes to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_lea_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lea_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000080u, lea_ai_opcode(1u, 0u));
    am_memory_write16(&memory_b, 0x00000080u, lea_ai_opcode(1u, 0u));
    cpu_a.pc = 0x00000080u;
    cpu_b.pc = 0x00000080u;
    cpu_a.a[0] = 0x0000024Cu;
    cpu_b.a[0] = 0x0000024Cu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LEA (An),An with identical starting state are byte-for-byte identical");
}

/* ===================== LEA (d16,An),An (Displacement) ===================== */

static void test_lea_di_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_di_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, lea_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000092u, 0x0004u);
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA (4,A0),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000094u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_lea_di_computes_address_with_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_di_computes_address_with_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, lea_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000000A2u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x000000A0u;
    cpu.a[0] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x000001FCu,
          "*** SIGN-EXTENSION: A0 + (-4) = 0x1FC, the negative displacement correctly SUBTRACTS");
    CHECK(cpu.a[0] == 0x00000200u, "A0 (the base) is completely unchanged");
}

static void test_lea_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_lea_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, lea_di_opcode(1u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000200u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the displacement extension-word READ fails, the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_lea_di_does_not_misdecode_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_di_does_not_misdecode_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, lea_ai_opcode(1u, 0u)); /* R0241's own real AI shape */
    cpu.pc = 0x000000B0u;
    cpu.a[0] = 0x00000250u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000250u,
          "the AI-shaped opcode still decodes through its OWN handler, not DI's - pc only advances by 2, "
          "no extension word consumed");
    CHECK(cpu.pc == 0x000000B2u, "pc advanced by exactly 2, confirming the AI (not DI) handler ran");
}

/* ===================== LEA (d8,An,Xn),An (Indexed) ===================== */

static void test_lea_ix_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ix_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, lea_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x000000C2u, lea_ix_extension_word(0u, 2u, 1u, 4));
    cpu.pc = 0x000000C0u;
    cpu.a[0] = 0x00000200u;
    cpu.d[2] = 0x00000008u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA (4,A0,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000000C4u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_lea_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, lea_ix_opcode(2u, 0u));
    am_memory_write16(&memory, 0x000000D2u, lea_ix_extension_word(1u, 3u, 1u, 0)); /* A3 index */
    cpu.pc = 0x000000D0u;
    cpu.a[0] = 0x00000254u;
    cpu.a[3] = 0x00000004u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x00000258u,
          "*** ADDRESS REGISTER AS INDEX: A0 + A3(4) + 0 = 0x258, A3 correctly used as the index");
}

static void test_lea_ix_does_not_misdecode_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_ix_does_not_misdecode_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, lea_di_opcode(1u, 0u)); /* R0241's own real DI shape */
    am_memory_write16(&memory, 0x000000E2u, 0x0008u);
    cpu.pc = 0x000000E0u;
    cpu.a[0] = 0x00000260u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000268u, "the DI-shaped opcode still decodes through its OWN handler, not IX's");
}

/* ===================== LEA (xxx).W,An (Absolute Short) ===================== */

static void test_lea_aw_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_aw_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, lea_aw_opcode(0u));
    am_memory_write16(&memory, 0x000000F2u, 0x0100u);
    cpu.pc = 0x000000F0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA ($100).W,A0 returns AM_OK");
    CHECK(cpu.pc == 0x000000F4u, "pc advances by exactly 4 - opcode word plus one 16-bit absolute address");
}

static void test_lea_aw_computes_correct_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_aw_computes_correct_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, lea_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000102u, 0x0120u);
    cpu.pc = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000120u, "A1 receives the absolute short address (0x120) directly");
}

static void test_lea_aw_does_not_misdecode_al_or_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_aw_does_not_misdecode_al_or_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000110u, lea_al_opcode(1u)); /* R0241's own real AL shape */
    am_memory_write32(&memory, 0x00000112u, 0x00000130u);
    cpu.pc = 0x00000110u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00000130u && cpu.pc == 0x00000116u,
          "the AL-shaped opcode still decodes through its OWN handler (pc += 6), not AW's");

    am_memory_write16(&memory, 0x00000120u, lea_ix_opcode(2u, 0u)); /* R0241's own real IX shape */
    am_memory_write16(&memory, 0x00000122u, lea_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000134u;
    cpu.d[0] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[2] == 0x00000134u, "the IX-shaped opcode still decodes through its OWN handler, not AW's");
}

/* ===================== LEA (xxx).L,An (Absolute Long) ===================== */

static void test_lea_al_returns_ok_and_advances_pc_by_six(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_al_returns_ok_and_advances_pc_by_six\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, lea_al_opcode(0u));
    am_memory_write32(&memory, 0x00000142u, 0x00000100u);
    cpu.pc = 0x00000140u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA ($100).L,A0 returns AM_OK");
    CHECK(cpu.pc == 0x00000146u,
          "pc advances by exactly 6 - a NEW value, opcode word + FOUR bytes of absolute address");
}

static void test_lea_al_computes_correct_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_al_computes_correct_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, lea_al_opcode(1u));
    am_memory_write32(&memory, 0x00000152u, 0x00000140u);
    cpu.pc = 0x00000150u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000140u, "A1 receives the full 32-bit absolute long address directly");
}

static void test_lea_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_lea_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, lea_al_opcode(0u));
    cpu.pc = 0x000003FCu; /* only 4 bytes remain (0x3FE-0x401): the 32-bit address read overruns */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the 32-bit absolute-address read fails, the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

/* ===================== LEA (d16,PC),An (PC-relative Displacement) ===================== */

static void test_lea_pcdi_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_pcdi_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, lea_pcdi_opcode(0u));
    am_memory_write16(&memory, 0x00000162u, 0x0010u);
    cpu.pc = 0x00000160u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA (16,PC),A0 returns AM_OK");
    CHECK(cpu.pc == 0x00000164u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_lea_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, lea_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000172u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000170u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000182u,
          "*** PC-RELATIVE BASE: the base is the address of the EXTENSION WORD ITSELF (0x172), "
          "not the opcode address (0x170) - 0x172 + 16 = 0x182");
}

static void test_lea_pcdi_does_not_misdecode_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_pcdi_does_not_misdecode_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, lea_al_opcode(0u)); /* R0241's own real AL shape */
    am_memory_write32(&memory, 0x00000182u, 0x00000190u);
    cpu.pc = 0x00000180u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000190u, "the AL-shaped opcode still decodes through its OWN handler, not PCDI's");
}

/* ===================== LEA (d8,PC,Xn),An (PC-relative Indexed) ===================== */

static void test_lea_pcix_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_pcix_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, lea_pcix_opcode(0u));
    am_memory_write16(&memory, 0x00000192u, lea_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LEA (0,PC,D0.L),A0 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_lea_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lea_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, lea_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001A2u, lea_ix_extension_word(0u, 2u, 1u, 8));
    cpu.pc = 0x000001A0u;
    cpu.d[2] = 0x00000004u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x000001AEu,
          "*** PC-RELATIVE BASE: 0x1A2 (extension-word address) + D2(4) + 8 = 0x1AE, not "
          "relative to the opcode address (0x1A0)");
}

static void test_lea_pcix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lea_pcix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001B0u, lea_pcix_opcode(3u));
    am_memory_write16(&memory_a, 0x000001B2u, lea_ix_extension_word(1u, 4u, 1u, 4));
    am_memory_write16(&memory_b, 0x000001B0u, lea_pcix_opcode(3u));
    am_memory_write16(&memory_b, 0x000001B2u, lea_ix_extension_word(1u, 4u, 1u, 4));
    cpu_a.pc = 0x000001B0u;
    cpu_b.pc = 0x000001B0u;
    cpu_a.a[4] = 0x00000004u;
    cpu_b.a[4] = 0x00000004u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LEA (d8,PC,Xn),An with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Program Control verification "
           "(R0241: LEA <ea>,An - Address Register Indirect, Displacement, Indexed, "
           "Absolute Short, Absolute Long, PC-relative Displacement, PC-relative Indexed) "
           "===\n\n");

    test_lea_ai_returns_ok_and_advances_pc_by_two();
    test_lea_ai_loads_source_address_into_destination();
    test_lea_ai_leaves_source_register_unchanged();
    test_lea_ai_leaves_ccr_completely_untouched();
    test_lea_ai_targets_correct_registers_only();
    test_lea_ai_uses_usp_for_a7_source_in_user_mode();
    test_lea_ai_writes_to_ssp_for_a7_destination_in_supervisor_mode();
    test_lea_ai_is_deterministic_across_instances();

    test_lea_di_returns_ok_and_advances_pc_by_four();
    test_lea_di_computes_address_with_negative_displacement();
    test_lea_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_lea_di_does_not_misdecode_ai_shape();

    test_lea_ix_returns_ok_and_advances_pc_by_four();
    test_lea_ix_uses_address_register_as_index();
    test_lea_ix_does_not_misdecode_di_shape();

    test_lea_aw_returns_ok_and_advances_pc_by_four();
    test_lea_aw_computes_correct_absolute_address();
    test_lea_aw_does_not_misdecode_al_or_ix_shape();

    test_lea_al_returns_ok_and_advances_pc_by_six();
    test_lea_al_computes_correct_absolute_address();
    test_lea_al_address_word_read_failure_leaves_cpu_completely_unchanged();

    test_lea_pcdi_returns_ok_and_advances_pc_by_four();
    test_lea_pcdi_uses_extension_word_address_as_base();
    test_lea_pcdi_does_not_misdecode_al_shape();

    test_lea_pcix_returns_ok_and_advances_pc_by_four();
    test_lea_pcix_uses_extension_word_address_as_base();
    test_lea_pcix_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }

    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
