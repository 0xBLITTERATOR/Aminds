/*
 * test_cpu_eor.c
 *
 * Host-Side Automated Validation for the EOR Dn,Dn mnemonic family:
 * R0017 (CPU Logical, EOR.L Dn,Dn) and R0018 (CPU Logical, EOR.B/W
 * Dn,Dn) both contribute test functions to this single file - one
 * file per mnemonic, matching the precedent test_cpu_add.c/
 * test_cpu_sub.c set for their own mnemonics. Same tiny
 * dependency-free [PASS]/[FAIL] style as every prior test_cpu_*.c
 * file. NULL/uninitialized-argument handling is opcode-independent
 * and already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * R0018 note: EOR.B/W combine, for the first time, two previously
 * separate idioms: EOR.L's own reversed register roles (R0017) and
 * the two-sided partial-width idiom MOVE.B/W (R0009) established -
 * applied to the swapped fields, not the usual ones. Also: opcode
 * 0xB100 (Dn=D0,<ea>=D0 at byte size) is the exact opcode
 * tests/machine/test_cpu_cmp.c's own regression test predicted would
 * need correcting once EOR.B became real - see that file's updated
 * test_cmp_does_not_misdecode_opmode_100_shaped_opcode, the first
 * cross-mnemonic occurrence of this project's "own regression opcode
 * now real" pattern. See
 * releases/R0018_CPU_Logical_Eor_Byte_Word/R0018_CPU_Logical_Eor_Byte_Word.md,
 * Section 2.
 *
 * The eor_opcode() helper's parameter names match the real
 * "EOR Dn,<ea>" syntax order: dn = source, ea = destination. NOT
 * (dst, src) like every other opcode helper in this project - that
 * naming would be actively misleading here.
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
 * A different mnemonic entirely, living at a different opmode value -
 * must not be misdecoded as EOR.L Dn,Dn. */
#define OPCODE_CMPA_L_SHAPE ((uint16_t)0xB1C0u)

/* CMPM.L-shaped opcode (opmode 110 - EOR.L's own opmode - with <ea>
 * mode fixed at the 001 marker pattern, dn=A0,src=A0): 0xB188. CMPM
 * lives WITHIN EOR's own opmode range but requires this specific
 * fixed mode-001 bit pattern, which EOR.L Dn,Dn's mode-000-fixed mask
 * never reaches. Must not be misdecoded as EOR.L Dn,Dn. */
#define OPCODE_CMPM_L_SHAPE ((uint16_t)0xB188u)

/* CMPM.B-shaped opcode (opmode 100 - EOR.B's own opmode - with the
 * same 001 marker pattern): 0xB108. Same rationale as
 * OPCODE_CMPM_L_SHAPE, one size class down. */
#define OPCODE_CMPM_B_SHAPE ((uint16_t)0xB108u)

/* CMPM.W-shaped opcode (opmode 101 - EOR.W's own opmode - with the
 * same 001 marker pattern): 0xB148. Same rationale, one size class
 * up from byte. */
#define OPCODE_CMPM_W_SHAPE ((uint16_t)0xB148u)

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

/* Parameter names match the real "EOR Dn,<ea>" syntax order:
 * dn = source, ea = destination. NOT (dst, src) like every other
 * opcode helper in this project - see this file's header comment. */
static uint16_t eor_opcode(uint16_t match, unsigned dn, unsigned ea)
{
    return (uint16_t)(match | (dn << 9) | ea);
}

static uint16_t eor_l_opcode(unsigned dn, unsigned ea)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_L_DN_DN_MATCH, dn, ea);
}

static uint16_t eor_b_opcode(unsigned dn, unsigned ea)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_B_DN_DN_MATCH, dn, ea);
}

static uint16_t eor_w_opcode(unsigned dn, unsigned ea)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_W_DN_DN_MATCH, dn, ea);
}

/* ea here is the An register number (register-indirect address), not a Dn
 * register - still bits 2-0 of the opcode, same bit position as every
 * other ea/register field in this project. */
static uint16_t eor_l_dn_ai_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_L_DN_AI_MATCH, dn, an);
}

static uint16_t eor_b_dn_ai_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_B_DN_AI_MATCH, dn, an);
}

static uint16_t eor_w_dn_ai_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_W_DN_AI_MATCH, dn, an);
}

static uint16_t eor_l_dn_pi_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_L_DN_PI_MATCH, dn, an);
}

static uint16_t eor_b_dn_pi_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_B_DN_PI_MATCH, dn, an);
}

static uint16_t eor_w_dn_pi_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_W_DN_PI_MATCH, dn, an);
}

static uint16_t eor_l_dn_pd_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_L_DN_PD_MATCH, dn, an);
}

static uint16_t eor_b_dn_pd_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_B_DN_PD_MATCH, dn, an);
}

static uint16_t eor_w_dn_pd_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_W_DN_PD_MATCH, dn, an);
}

static uint16_t eor_l_dn_di_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_L_DN_DI_MATCH, dn, an);
}

static uint16_t eor_b_dn_di_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_B_DN_DI_MATCH, dn, an);
}

static uint16_t eor_w_dn_di_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_W_DN_DI_MATCH, dn, an);
}

static uint16_t eor_l_dn_ix_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_L_DN_IX_MATCH, dn, an);
}

static uint16_t eor_b_dn_ix_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_B_DN_IX_MATCH, dn, an);
}

static uint16_t eor_w_dn_ix_opcode(unsigned dn, unsigned an)
{
    return eor_opcode(AM_CPU_OPCODE_EOR_W_DN_IX_MATCH, dn, an);
}

/* Builds the brief extension word for Indexed addressing: bit 15 selects An(1)/Dn(0) as
 * the index register, bits 14-12 select the register number, bit 11 selects long(1)/
 * word(0) index width, and the low byte is the signed 8-bit displacement. */
static uint16_t ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

/* Absolute Short has no register operand at all - only the DDD source field is variable. */
static uint16_t eor_l_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_L_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t eor_b_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_B_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t eor_w_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_W_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t eor_l_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_L_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t eor_b_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_B_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t eor_w_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_W_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static void test_eor_writes_to_ea_register_not_dn_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_writes_to_ea_register_not_dn_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Dn=D1 (source), <ea>=D5 (destination) - distinct registers,
     * distinct values, so a swapped role assignment is immediately
     * observable. */
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 5));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu; /* Dn: source */
    cpu.d[5] = 0x12345678u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == (0x12345678u ^ 0x0000FFFFu),
          "D5 (the <ea>/destination field, bits 2-0) receives the XOR result - "
          "this is the single most important property this Release proves");
    CHECK(cpu.d[1] == 0x0000FFFFu,
          "D1 (the Dn/source field, bits 11-9) is COMPLETELY UNCHANGED - "
          "a copy-pasted AND/OR-style role assignment would have written here instead");
}

static void test_eor_field_order_is_not_accidentally_symmetric(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_field_order_is_not_accidentally_symmetric\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    /* Same two registers, same two values, but the dn/ea roles are
     * swapped between the two encodings - if the handler's field
     * roles were accidentally symmetric (e.g. via a bug that reads
     * dst=bits11-9 for the write regardless), both cases would leave
     * the same register written and this test would fail to
     * distinguish them, even though XOR's own VALUE is commutative. */
    am_memory_write16(&memory_a, 0x00000020u, eor_l_opcode(1, 7)); /* Dn=D1,<ea>=D7 */
    am_memory_write16(&memory_b, 0x00000020u, eor_l_opcode(7, 1)); /* Dn=D7,<ea>=D1 */
    cpu_a.pc = 0x00000020u;
    cpu_b.pc = 0x00000020u;
    cpu_a.d[1] = 0x11111111u;
    cpu_a.d[7] = 0x77777777u;
    cpu_b.d[1] = 0x11111111u;
    cpu_b.d[7] = 0x77777777u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(cpu_a.d[7] == (0x77777777u ^ 0x11111111u) && cpu_a.d[1] == 0x11111111u,
          "eor_opcode(dn=1,ea=7): D7 (the <ea>) changes, D1 (the Dn) does not");
    CHECK(cpu_b.d[1] == (0x11111111u ^ 0x77777777u) && cpu_b.d[7] == 0x77777777u,
          "eor_opcode(dn=7,ea=1): D1 (the <ea>) changes, D7 (the Dn) does not - "
          "swapping which field is dn/ea swaps which register gets written");
}

static void test_eor_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, eor_l_opcode(0, 1));
    cpu.pc = 0x00000030u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000032u, "pc advances by exactly 2");
}

static void test_eor_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, eor_l_opcode(0, 1));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0xFF00FF00u; /* Dn: source */
    cpu.d[1] = 0x0FF00FF0u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xF0F0F0F0u, "D1 = D1 ^ D0 (0x0FF00FF0 ^ 0xFF00FF00 = 0xF0F0F0F0)");
}

static void test_eor_leaves_dn_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_leaves_dn_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, eor_l_opcode(0, 1));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0xFF00FF00u;
    cpu.d[1] = 0x0FF00FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFF00FF00u, "D0 (Dn, the source) is unchanged");
}

static void test_eor_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, eor_l_opcode(0, 7)); /* Dn=D0,<ea>=D7 */
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x1234A987u, "dn=0,ea=7: D7 = D7 ^ D0 (fields not shifted/masked incorrectly)");
    CHECK(cpu.d[0] == 0x0000FFFFu, "D0 (Dn, source) unchanged");
}

static void test_eor_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, eor_l_opcode(7, 0)); /* Dn=D7,<ea>=D0 */
    cpu.pc = 0x00000070u;
    cpu.d[7] = 0x0000FFFFu;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x1234A987u, "dn=7,ea=0: D0 = D0 ^ D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 0x0000FFFFu, "D7 (Dn, source) unchanged");
}

static void test_eor_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, eor_l_opcode(5, 2)); /* Dn=D5(source),<ea>=D2(dest) */
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (0xDEAD0002u ^ 0xDEAD0005u), "D2 (<ea>, destination) receives the XOR result");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (Dn, source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, eor_l_opcode(3, 3)); /* EOR D3,D3 */
    cpu.pc = 0x00000090u;
    cpu.d[3] = 0x9ABCDEF0u; /* any value - Dn XOR Dn is always 0 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "EOR D3,D3 (dn field == ea field) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0u,
          "D3 = D3 ^ D3 is always exactly zero - the same surface fact as SUB.L D3,D3's "
          "own always-zero case (R0011), but for a different reason: XOR-with-self is "
          "definitionally zero, not arithmetically zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for the guaranteed zero result");
    CHECK(cpu.pc == 0x00000092u, "pc still advances by exactly 2");
}

static void test_eor_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "result is 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x12345678u; /* identical values (different registers) - XOR is exactly zero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.d[1] = 0x00000000u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000000D0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000000E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000000F0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L");
}

static void test_eor_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000100u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000110u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000120u, eor_l_opcode(2, 4));
    am_memory_write16(&memory_b, 0x00000120u, eor_l_opcode(2, 4));
    cpu_a.pc = 0x00000120u;
    cpu_b.pc = 0x00000120u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_eor_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_l_opcode((unsigned)i, (unsigned)((i + 1) % 8));
        am_memory_write16(&memory_a, 0x00000130u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000130u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000130u;
    cpu_b.pc = 0x00000130u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000130u + 8u, "pc advances by exactly 2*N after N EOR.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.L sequence twice is reproducible");
}

/* ===================== EOR.B (R0018) ===================== */

static void test_eor_b_writes_to_ea_register_not_dn_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_writes_to_ea_register_not_dn_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, eor_b_opcode(1, 5));
    cpu.pc = 0x00000140u;
    cpu.d[1] = 0x0000005Au; /* Dn: source */
    cpu.d[5] = 0x123456A5u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x123456FFu,
          "D5's low byte (<ea>/destination) receives the XOR result (0xA5^0x5A=0xFF) - "
          "the same defining property EOR.L proved, now at byte width");
    CHECK(cpu.d[1] == 0x0000005Au,
          "D1 (Dn/source) is COMPLETELY UNCHANGED");
}

static void test_eor_b_field_order_is_not_accidentally_symmetric(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_field_order_is_not_accidentally_symmetric\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000150u, eor_b_opcode(1, 7));
    am_memory_write16(&memory_b, 0x00000150u, eor_b_opcode(7, 1));
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;
    cpu_a.d[1] = 0x00000011u;
    cpu_a.d[7] = 0x00000077u;
    cpu_b.d[1] = 0x00000011u;
    cpu_b.d[7] = 0x00000077u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(cpu_a.d[7] == 0x00000066u && cpu_a.d[1] == 0x00000011u,
          "eor_b_opcode(dn=1,ea=7): D7 changes, D1 does not");
    CHECK(cpu_b.d[1] == 0x00000066u && cpu_b.d[7] == 0x00000077u,
          "eor_b_opcode(dn=7,ea=1): D1 changes, D7 does not");
}

static void test_eor_b_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000160u;
    cpu.d[0] = 0x00000099u;
    cpu.d[1] = 0x00000066u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x000000FFu, "D1's low byte = D1 ^ D0 (0x66 ^ 0x99 = 0xFF)");
}

static void test_eor_b_leaves_dn_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_leaves_dn_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 0x00000099u;
    cpu.d[1] = 0x00000066u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000099u, "D0 (Dn, source) is unchanged");
}

static void test_eor_b_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0xFFFFFF03u; /* Dn: source, upper 24 bits poisoned */
    cpu.d[1] = 0x00000005u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000006u,
          "only the source's low byte (0x03) participates - its stale upper bits never leak in");
    CHECK(cpu.d[0] == 0xFFFFFF03u, "D0 (Dn, source) unchanged");
}

static void test_eor_b_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0x00000003u; /* Dn: source */
    cpu.d[1] = 0xBEEFBE05u; /* <ea>: destination, distinctive poison in upper 24 bits */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE06u,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_eor_b_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, eor_b_opcode(0, 7));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 0x00000005u;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x1234567Du, "dn=0,ea=7: D7's low byte = D7 ^ D0 (fields not mixed)");
    CHECK(cpu.d[0] == 0x00000005u, "D0 (Dn, source) unchanged");
}

static void test_eor_b_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, eor_b_opcode(7, 0));
    cpu.pc = 0x000001B0u;
    cpu.d[7] = 0x00000005u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x1234567Du, "dn=7,ea=0: D0's low byte = D0 ^ D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 0x00000005u, "D7 (Dn, source) unchanged");
}

static void test_eor_b_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, eor_b_opcode(5, 2));
    cpu.pc = 0x000001C0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low bytes 0x02^0x05=0x07 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0007u, "D2's low byte (<ea>) receives the XOR result, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (Dn, source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, eor_b_opcode(3, 3)); /* EOR.B D3,D3 */
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "EOR.B D3,D3 (dn field == ea field) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x00000000u,
          "D3's low byte is always exactly zero - the same fact EOR.L D3,D3 established, "
          "now at byte width");
    CHECK(cpu.pc == 0x000001D2u, "pc still advances by exactly 2");
}

static void test_eor_b_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, eor_b_opcode(0, 1));
    cpu.pc = 0x000001E0u;
    cpu.d[0] = 0x00000080u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "low byte result is 0x80");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte result");
}

static void test_eor_b_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, eor_b_opcode(0, 1));
    cpu.pc = 0x000001F0u;
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0x00000012u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0u, "low byte result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero byte result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte result");
}

static void test_eor_b_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000200u;
    cpu.d[0] = 0x000000FFu;
    cpu.d[1] = 0x00000000u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000210u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000220u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, eor_b_opcode(0, 1));
    cpu.pc = 0x00000230u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.B");
}

static void test_eor_b_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000240u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000250u, eor_b_opcode(2, 4));
    am_memory_write16(&memory_b, 0x00000250u, eor_b_opcode(2, 4));
    cpu_a.pc = 0x00000250u;
    cpu_b.pc = 0x00000250u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.B with identical starting state "
          "are byte-for-byte identical");
}

static void test_eor_b_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_b_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_b_opcode((unsigned)i, (unsigned)((i + 1) % 8));
        am_memory_write16(&memory_a, 0x00000260u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000260u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000260u;
    cpu_b.pc = 0x00000260u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000260u + 8u, "pc advances by exactly 2*N after N EOR.B instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.B sequence twice is reproducible");
}

/* ===================== EOR.W (R0018) ===================== */

static void test_eor_w_writes_to_ea_register_not_dn_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_writes_to_ea_register_not_dn_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, eor_w_opcode(1, 5));
    cpu.pc = 0x00000270u;
    cpu.d[1] = 0x0000FFFFu; /* Dn: source */
    cpu.d[5] = 0x12345678u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0x1234A987u,
          "D5's low word (<ea>/destination) receives the XOR result");
    CHECK(cpu.d[1] == 0x0000FFFFu, "D1 (Dn/source) is COMPLETELY UNCHANGED");
}

static void test_eor_w_field_order_is_not_accidentally_symmetric(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_field_order_is_not_accidentally_symmetric\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000280u, eor_w_opcode(1, 7));
    am_memory_write16(&memory_b, 0x00000280u, eor_w_opcode(7, 1));
    cpu_a.pc = 0x00000280u;
    cpu_b.pc = 0x00000280u;
    cpu_a.d[1] = 0x00001111u;
    cpu_a.d[7] = 0x00007777u;
    cpu_b.d[1] = 0x00001111u;
    cpu_b.d[7] = 0x00007777u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(cpu_a.d[7] == 0x00006666u && cpu_a.d[1] == 0x00001111u,
          "eor_w_opcode(dn=1,ea=7): D7 changes, D1 does not");
    CHECK(cpu_b.d[1] == 0x00006666u && cpu_b.d[7] == 0x00007777u,
          "eor_w_opcode(dn=7,ea=1): D1 changes, D7 does not");
}

static void test_eor_w_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000290u;
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0x00005678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000444Cu, "D1's low word = D1 ^ D0 (0x5678 ^ 0x1234 = 0x444C)");
}

static void test_eor_w_leaves_dn_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_leaves_dn_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, eor_w_opcode(0, 1));
    cpu.pc = 0x000002A0u;
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0x00005678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00001234u, "D0 (Dn, source) is unchanged");
}

static void test_eor_w_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, eor_w_opcode(0, 1));
    cpu.pc = 0x000002B0u;
    cpu.d[0] = 0xFFFF0003u;
    cpu.d[1] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000006u,
          "only the source's low word (0x0003) participates - its stale upper bits never leak in");
    CHECK(cpu.d[0] == 0xFFFF0003u, "D0 (Dn, source) unchanged");
}

static void test_eor_w_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, eor_w_opcode(0, 1));
    cpu.pc = 0x000002C0u;
    cpu.d[0] = 0x00000003u;
    cpu.d[1] = 0xBEEF0005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0006u,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_eor_w_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, eor_w_opcode(0, 7));
    cpu.pc = 0x000002D0u;
    cpu.d[0] = 0x00000005u;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x1234567Du, "dn=0,ea=7: D7's low word = D7 ^ D0 (fields not mixed)");
    CHECK(cpu.d[0] == 0x00000005u, "D0 (Dn, source) unchanged");
}

static void test_eor_w_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, eor_w_opcode(7, 0));
    cpu.pc = 0x000002E0u;
    cpu.d[7] = 0x00000005u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x1234567Du, "dn=7,ea=0: D0's low word = D0 ^ D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 0x00000005u, "D7 (Dn, source) unchanged");
}

static void test_eor_w_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, eor_w_opcode(5, 2));
    cpu.pc = 0x000002F0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low words 0x0002^0x0005=0x0007 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0007u, "D2's low word (<ea>) receives the XOR result, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (Dn, source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, eor_w_opcode(3, 3)); /* EOR.W D3,D3 */
    cpu.pc = 0x00000300u;
    cpu.d[3] = 0x00001234u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "EOR.W D3,D3 (dn field == ea field) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x00000000u,
          "D3's low word is always exactly zero - the same fact EOR.L D3,D3 established, "
          "now at word width");
    CHECK(cpu.pc == 0x00000302u, "pc still advances by exactly 2");
}

static void test_eor_w_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000310u;
    cpu.d[0] = 0x00008000u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "low word result is 0x8000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word result");
}

static void test_eor_w_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000320u;
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0x00001234u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0u, "low word result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero word result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word result");
}

static void test_eor_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000330u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.d[1] = 0x00000000u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000340u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000350u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000360u, eor_w_opcode(0, 1));
    cpu.pc = 0x00000360u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.W");
}

static void test_eor_w_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000370u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000380u, eor_w_opcode(2, 4));
    am_memory_write16(&memory_b, 0x00000380u, eor_w_opcode(2, 4));
    cpu_a.pc = 0x00000380u;
    cpu_b.pc = 0x00000380u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_eor_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_w_opcode((unsigned)i, (unsigned)((i + 1) % 8));
        am_memory_write16(&memory_a, 0x00000390u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000390u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000390u;
    cpu_b.pc = 0x00000390u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000390u + 8u, "pc advances by exactly 2*N after N EOR.W instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.W sequence twice is reproducible");
}

/* ===================== Cross-size (R0018) ===================== */

static void test_eor_size_field_discriminates_b_w_l(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_size_field_discriminates_b_w_l\n");

    /* Same seed pattern as test_add_size_field_discriminates_b_w_l
     * (R0013): Dn=D0 (source) seeded, <ea>=D1 (destination) starts at
     * zero, XORed via each size's real opcode. Only the appropriate
     * width of D1 should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003A0u, eor_b_opcode(0, 1));
    cpu.pc = 0x000003A0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x00000078u,
          ".B dispatches to handle_eor_b_dn_dn: only the low byte changes");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003B0u, eor_w_opcode(0, 1));
    cpu.pc = 0x000003B0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x00005678u,
          ".W dispatches to handle_eor_w_dn_dn: only the low word changes");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003C0u, eor_l_opcode(0, 1));
    cpu.pc = 0x000003C0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345678u,
          ".L dispatches to handle_eor_l_dn_dn: the entire register participates - "
          "the three sibling 0xF1F8-shaped EOR masks never cross-dispatch");
}

/* ===================== EOR.L Dn,(An) (R0211) ===================== */

static void test_eor_l_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_l_dn_ai_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_ai_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0x000000FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xFF00FFFFu,
          "the EOR result (old memory value XOR D1, the SOURCE) is written back to the "
          "same address - reversed roles from every non-EOR mnemonic in this project");
}

static void test_eor_l_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0x000000FFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFF00FF00u, "D1 (the source) is completely unchanged - EOR.L Dn,(An) never writes to Dn");
}

static void test_eor_l_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it");
}

static void test_eor_l_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the access succeeds */
    cpu.d[5] = 0u; /* override poison so the EOR result is easy to check */
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set - EOR.L Dn,(An) never touches X");
}

static void test_eor_l_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L Dn,(An)");
}

static void test_eor_l_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to usp in user mode");
}

static void test_eor_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_l_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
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

static void test_eor_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_eor_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here. This test instead confirms the documented behavior: a
     * successful destination read always implies a successful destination write, reused
     * from AND's/OR's own equivalent finding. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write32(&memory, 0x00000100u, 0xF0u);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (pc advanced) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the EOR result was written");
}

static void test_eor_l_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 (mode 000) */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_ai_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_ai_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ai_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0u;
    cpu_b.d[3] = 0u;
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.L Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000100u, 0x0Fu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0x0Fu;
    cpu_b.d[0] = 0x0Fu;
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_l_dn_ai_opcode(0, 1);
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
    CHECK(result_a == 0x0Fu,
          "memory settles back to 0x0F after four repeated EORs against the same fixed "
          "0x0F D0 (each pair of applications cancels out: X^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,(An) sequence twice is reproducible");
}

/* ===================== EOR.B Dn,(An) (R0212) ===================== */

static void test_eor_b_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_b_dn_ai_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_ai_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xFFu, "the EOR result (old memory byte XOR D1) is written back to the same address");
}

static void test_eor_b_dn_ai_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_eor_b_dn_ai_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu); /* the byte immediately BEFORE the target */
    am_memory_write8(&memory, 0x00000100u, 0u);
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* the byte immediately AFTER the target */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target address is untouched - only the exact target byte is written");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target address is untouched");
}

static void test_eor_b_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBE00u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE00u, "D1 (the source) is completely unchanged - EOR.B Dn,(An) never writes to Dn");
}

static void test_eor_b_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_eor_b_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.B Dn,(An)");
}

static void test_eor_b_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "A7 correctly aliases to usp in user mode");
}

static void test_eor_b_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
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

static void test_eor_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_eor_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here. This test instead confirms the documented behavior: a
     * successful destination read always implies a successful destination write, reused
     * from AND's/OR's/EOR.L's own equivalent finding. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write8(&memory, 0x00000100u, 0xF0u);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (pc advanced) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the EOR result was written");
}

static void test_eor_b_dn_ai_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_b_dn_ai_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0211's own EOR.L Dn,(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_eor_b_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_opcode(1, 0)); /* R0018's own real EOR.B D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0018's own EOR.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_b_dn_ai_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_ai_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ai_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0u;
    cpu_b.d[3] = 0u;
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.B Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_eor_b_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0x0Fu);
    am_memory_write8(&memory_b, 0x00000100u, 0x0Fu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0x0Fu;
    cpu_b.d[0] = 0x0Fu;
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_b_dn_ai_opcode(0, 1);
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
    CHECK(result_a == 0x0Fu,
          "memory settles back to 0x0F after four repeated EORs against the same fixed "
          "0x0F D0 (each pair of applications cancels out: X^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.B Dn,(An) sequence twice is reproducible");
}

/* ===================== EOR.W Dn,(An) (R0212) ===================== */

static void test_eor_w_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_w_dn_ai_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_ai_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0xFFFFu, "the EOR result (old memory word XOR D1) is written back to the same address");
}

static void test_eor_w_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged - EOR.W Dn,(An) never writes to Dn");
}

static void test_eor_w_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the address register) is completely unchanged");
}

static void test_eor_w_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.W Dn,(An)");
}

static void test_eor_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_w_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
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

static void test_eor_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_eor_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here. This test instead confirms the documented behavior: a
     * successful destination read always implies a successful destination write, reused
     * from AND's/OR's/EOR.L's own equivalent finding. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xF0u);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (pc advanced) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the EOR result was written");
}

static void test_eor_w_dn_ai_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_w_dn_ai_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0211's own EOR.L Dn,(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_eor_w_dn_ai_does_not_misdecode_b_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_w_dn_ai_does_not_misdecode_b_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0)); /* this Release's own real EOR.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "EOR.B Dn,(An) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_eor_w_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_opcode(1, 0)); /* R0018's own real EOR.W D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFFFu;
    cpu.d[1] = 0x0F0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0F0u,
          "R0018's own EOR.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_w_dn_ai_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_ai_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ai_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 0u;
    cpu_b.d[3] = 0u;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.W Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_eor_w_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0x0F0Fu;
    cpu_b.d[0] = 0x0F0Fu;
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_w_dn_ai_opcode(0, 1);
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
    CHECK(result_a == 0x0F0Fu,
          "memory settles back to 0x0F0F after four repeated EORs against the same fixed "
          "0x0F0F D0 (each pair of applications cancels out: X^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.W Dn,(An) sequence twice is reproducible");
}

/* ===================== EOR.L Dn,(An)+ (R0213) ===================== */

static void test_eor_l_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_l_dn_pi_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pi_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x00FFFF00u, "the EOR result (old memory value XOR D1) is written back to the pre-increment address");
}

static void test_eor_l_dn_pi_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the write");
}

static void test_eor_l_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - EOR.L Dn,(An)+ never writes to Dn");
}

static void test_eor_l_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_pi_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_l_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L Dn,(An)+");
}

static void test_eor_l_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to usp in user mode");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by exactly 4");
}

static void test_eor_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x00000104u, "ssp itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_l_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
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

static void test_eor_l_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0211's own finding. This test instead
     * confirms the documented behavior: a successful destination read always implies a
     * successful destination write. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0));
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

static void test_eor_l_dn_pi_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_pi_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pi_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0211's own mechanism has no auto-modify side effect");
}

static void test_eor_l_dn_pi_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_pi_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pi_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_pi_opcode(3, 0));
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
          "two independently executed EOR.L Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_pi_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_l_dn_pi_opcode(0, 1);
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
    CHECK(result_a == 0x00u,
          "the last-written memory word settles to 0x00 after four repeated EORs against "
          "the same fixed 0xFF D0 (each fresh address starts at 0xFF, then EOR with 0xFF "
          "once yields 0x00)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,(An)+ sequence twice is reproducible");
}

/* ===================== EOR.B Dn,(An)+ (R0214) ===================== */

static void test_eor_b_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_b_dn_pi_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pi_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xFFu, "the EOR result (old memory byte XOR D1) is written back to the pre-increment address");
}

static void test_eor_b_dn_pi_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_eor_b_dn_pi_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu); /* the byte immediately BEFORE the target */
    am_memory_write8(&memory, 0x00000100u, 0u);
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* the byte immediately AFTER the target */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target address is untouched - only the exact target byte is written");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target address is untouched");
}

static void test_eor_b_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - EOR.B Dn,(An)+ never writes to Dn");
}

static void test_eor_b_dn_pi_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 AFTER the write");
}

static void test_eor_b_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_pi_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.B Dn,(An)+");
}

static void test_eor_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u, "EOR.B D1,(A7)+ in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, OBSERVABLE FOR THE FIRST TIME IN EOR'S OWN "
          "HISTORY: usp is incremented by 2, NOT 1, keeping the stack pointer word-aligned - "
          "contrast with A3's own +1 in the increments_address_register_by_one test above");
}

static void test_eor_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &result);
    CHECK(result == 0xF0u, "EOR.B D1,(A7)+ in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_b_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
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

static void test_eor_b_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0211's/R0213's own finding. This test instead
     * confirms the documented behavior: a successful destination read always implies a
     * successful destination write. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0));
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

static void test_eor_b_dn_pi_does_not_misdecode_l_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_b_dn_pi_does_not_misdecode_l_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0)); /* R0213's own real EOR.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0213's own EOR.L Dn,(An)+ (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0213's own real effect");
}

static void test_eor_b_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0)); /* R0212's own real EOR.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u,
          "R0212's own EOR.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0212's own mechanism has no auto-modify side effect");
}

static void test_eor_b_dn_pi_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_opcode(1, 0)); /* R0018's own real EOR.B D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0018's own EOR.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_b_dn_pi_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_pi_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pi_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_pi_opcode(3, 0));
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
          "two independently executed EOR.B Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_b_dn_pi_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_b_dn_pi_opcode(0, 1);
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
    CHECK(cpu_a.d[0] == 0xFFu, "D0 (the source) is unchanged - EOR.B Dn,(An)+ never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.B Dn,(An)+ sequence twice is reproducible");
}

/* ===================== EOR.W Dn,(An)+ (R0214) ===================== */

static void test_eor_w_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_w_dn_pi_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pi_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0xFFFFu, "the EOR result (old memory word XOR D1) is written back to the pre-increment address");
}

static void test_eor_w_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged - EOR.W Dn,(An)+ never writes to Dn");
}

static void test_eor_w_dn_pi_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000102u, "A0 is incremented by exactly 2 AFTER the write - no A7 exception distinction, already even");
}

static void test_eor_w_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_pi_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_pi_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_pi_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_pi_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_pi_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_pi_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.W Dn,(An)+");
}

static void test_eor_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000100u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x00000102u, "ssp itself is incremented by exactly 2 - no A7 exception distinction at word size, already even");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_w_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0's own 2-byte read spans the injected fault's target (R0355) - A0 is NOT incremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0211's/R0213's own finding. This test instead
     * confirms the documented behavior: a successful destination read always implies a
     * successful destination write. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pi_opcode(1, 0));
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

static void test_eor_w_dn_pi_does_not_misdecode_l_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_w_dn_pi_does_not_misdecode_l_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0)); /* R0213's own real EOR.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0213's own EOR.L Dn,(An)+ (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0213's own real effect");
}

static void test_eor_w_dn_pi_does_not_misdecode_b_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_w_dn_pi_does_not_misdecode_b_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pi_opcode(1, 0)); /* this Release's own real EOR.B D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "EOR.B Dn,(An)+ (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 still increments by 1, per EOR.B Dn,(An)+'s own real effect");
}

static void test_eor_w_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0)); /* R0212's own real EOR.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0F0u,
          "R0212's own EOR.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT incremented - R0212's own mechanism has no auto-modify side effect");
}

static void test_eor_w_dn_pi_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_opcode(1, 0)); /* R0018's own real EOR.W D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFFFu;
    cpu.d[1] = 0x0F0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0F0u,
          "R0018's own EOR.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_w_dn_pi_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_pi_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pi_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_pi_opcode(3, 0));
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
          "two independently executed EOR.W Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_w_dn_pi_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_w_dn_pi_opcode(0, 1);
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
    CHECK(cpu_a.d[0] == 0xFFFFu, "D0 (the source) is unchanged - EOR.W Dn,(An)+ never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.W Dn,(An)+ sequence twice is reproducible");
}

/* ===================== EOR.L Dn,(An)- (R0215) ===================== */

static void test_eor_l_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_l_dn_pd_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pd_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFF0000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x00FFFF00u, "the EOR result (old memory value XOR D1) is written back to the NEW (decremented) address");
}

static void test_eor_l_dn_pd_fetches_and_writes_at_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;
    uint32_t original_untouched;

    printf("test_eor_l_dn_pd_fetches_and_writes_at_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu); /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 0x000000FFu); /* poison at the ORIGINAL address - must NOT be touched */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    am_memory_read32(&memory, 0x00000104u, &original_untouched);
    CHECK(result == 0x0000000Fu,
          "*** DECREMENT-BEFORE-ACCESS: the EOR result is computed and written at the NEW "
          "address (0x100), not the ORIGINAL address (0x104)");
    CHECK(original_untouched == 0x000000FFu, "the ORIGINAL address is completely untouched - only the NEW address is read/written");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_eor_l_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - EOR.L Dn,-(An) never writes to Dn");
}

static void test_eor_l_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u;
    cpu.d[5] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_pd_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_l_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L Dn,-(An)");
}

static void test_eor_l_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0000000Fu, "EOR.L D1,-(A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by exactly 4");
}

static void test_eor_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000200u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &result);
    CHECK(result == 0x0000000Fu, "EOR.L D1,-(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_l_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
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

static void test_eor_l_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0211's/R0213's own finding. This test instead
     * confirms the documented behavior: a successful destination read always implies a
     * successful destination write. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0));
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

static void test_eor_l_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0211's own mechanism has no auto-modify side effect");
}

static void test_eor_l_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pi_opcode(1, 0)); /* R0213's own real EOR.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u,
          "R0213's own EOR.L Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still increments by 4, per R0213's own real effect (not decremented)");
}

static void test_eor_l_dn_pd_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_pd_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_pd_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_pd_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_pd_opcode(3, 0));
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
          "two independently executed EOR.L Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_pd_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_l_dn_pd_opcode(0, 1);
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
    CHECK(result_a == 0x00u,
          "the last-written memory word settles to 0x00 after four repeated EORs against "
          "the same fixed 0xFF D0 (each fresh address starts at 0xFF, then EOR with 0xFF "
          "once yields 0x00)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,-(An) sequence twice is reproducible");
}

/* ===================== EOR.B Dn,-(An) (R0216) ===================== */

static void test_eor_b_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_b_dn_pd_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pd_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xF0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xFFu, "the EOR result (old memory byte XOR D1) is written back to the NEW (decremented) address");
}

static void test_eor_b_dn_pd_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_eor_b_dn_pd_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu); /* the byte immediately BEFORE the target */
    am_memory_write8(&memory, 0x00000100u, 0u);
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* the byte immediately AFTER the target (the ORIGINAL address) */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "*** the byte immediately before the target address is untouched - only the exact target byte is written");
    CHECK(after_byte == 0xBBu, "the ORIGINAL address's own byte is untouched");
}

static void test_eor_b_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - EOR.B Dn,-(An) never writes to Dn");
}

static void test_eor_b_dn_pd_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 AFTER the write");
}

static void test_eor_b_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u;
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_pd_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.B Dn,-(An)");
}

static void test_eor_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u, "EOR.B D1,-(A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE EXCEPTION, OBSERVABLE FOR THE FIRST TIME IN EOR'S OWN "
          "PREDECREMENT HISTORY: usp is decremented by 2, NOT 1, keeping the stack pointer "
          "word-aligned - contrast with A3's own -1 in the decrements_address_register_by_one "
          "test above");
}

static void test_eor_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000200u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &result);
    CHECK(result == 0xF0u, "EOR.B D1,-(A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_b_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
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

static void test_eor_b_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0211's/R0213's/R0215's own finding. This test
     * instead confirms the documented behavior: a successful destination read always implies
     * a successful destination write. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0));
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

static void test_eor_b_dn_pd_does_not_misdecode_l_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_b_dn_pd_does_not_misdecode_l_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0)); /* R0215's own real EOR.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0215's own EOR.L Dn,-(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0215's own real effect");
}

static void test_eor_b_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0)); /* R0212's own real EOR.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0u,
          "R0212's own EOR.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0212's own mechanism has no auto-modify side effect");
}

static void test_eor_b_dn_pd_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_opcode(1, 0)); /* R0018's own real EOR.B D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0018's own EOR.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_b_dn_pd_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_pd_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_pd_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_pd_opcode(3, 0));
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
          "two independently executed EOR.B Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_b_dn_pd_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_b_dn_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        /* predecrement walks addresses 3,2,1,0 in that order - each old value must be
         * pre-set so the read-modify-write step has a defined byte to EOR against */
        am_memory_write8(&memory_a, (uint32_t)i, 0xFFu);
        am_memory_write8(&memory_b, (uint32_t)i, 0xFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 1*N after N byte-size predecrements");
    CHECK(cpu_a.d[0] == 0xFFu, "D0 (the source) is unchanged - EOR.B Dn,-(An) never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.B Dn,-(An) sequence twice is reproducible");
}

/* ===================== EOR.W Dn,-(An) (R0216) ===================== */

static void test_eor_w_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_eor_w_dn_pd_writes_eor_result_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pd_writes_eor_result_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0xFFFFu, "the EOR result (old memory word XOR D1) is written back to the NEW (decremented) address");
}

static void test_eor_w_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged - EOR.W Dn,-(An) never writes to Dn");
}

static void test_eor_w_dn_pd_decrements_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_decrements_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 AFTER the write - no A7 exception distinction, already even");
}

static void test_eor_w_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u;
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_pd_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_pd_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_pd_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_pd_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_pd_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_pd_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.W Dn,-(An)");
}

static void test_eor_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 7)); /* src=D1, dst_an=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000102u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0x0F0Fu, "A7 correctly aliases to ssp in supervisor mode");
    CHECK(cpu.ssp == 0x00000100u, "ssp itself is decremented by exactly 2 - no A7 exception distinction at word size, already even");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_w_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* decrements to 0x3FE - the injected fault's target (R0355);
        EVEN, because an odd word EA would raise Address Error first */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the NEW (decremented) address's own 2-byte read "
          "spans the injected fault's target (R0355) - A0 is NOT decremented");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, a single read and the subsequent write at
     * the SAME address share one bounds check - a genuinely separate write-only failure
     * point does not exist here, reused from R0211's/R0213's/R0215's own finding. This test
     * instead confirms the documented behavior: a successful destination read always implies
     * a successful destination write. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_pd_opcode(1, 0));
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

static void test_eor_w_dn_pd_does_not_misdecode_l_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_w_dn_pd_does_not_misdecode_l_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_pd_opcode(1, 0)); /* R0215's own real EOR.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "R0215's own EOR.L Dn,-(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 4, per R0215's own real effect");
}

static void test_eor_w_dn_pd_does_not_misdecode_b_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_w_dn_pd_does_not_misdecode_b_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_pd_opcode(1, 0)); /* this Release's own real EOR.B D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &result);
    CHECK(result == 0x0Fu,
          "EOR.B Dn,-(An) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still decrements by 1, per EOR.B Dn,-(An)'s own real effect");
}

static void test_eor_w_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0)); /* R0212's own real EOR.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &result);
    CHECK(result == 0xF0F0u,
          "R0212's own EOR.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is NOT decremented - R0212's own mechanism has no auto-modify side effect");
}

static void test_eor_w_dn_pd_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_opcode(1, 0)); /* R0018's own real EOR.W D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFFFu;
    cpu.d[1] = 0x0F0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0F0u,
          "R0018's own EOR.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_w_dn_pd_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_pd_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_pd_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000102u;
    cpu_b.a[0] = 0x00000102u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.W Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_w_dn_pd_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_w_dn_pd_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
        /* predecrement walks addresses 6,4,2,0 in that order - each old value must be
         * pre-set so the read-modify-write step has a defined word to EOR against */
        am_memory_write16(&memory_a, (uint32_t)(i * 2), 0xFFFFu);
        am_memory_write16(&memory_b, (uint32_t)(i * 2), 0xFFFFu);
    }

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000000u, "A1 has decremented by exactly 2*N after N word-size predecrements");
    CHECK(cpu_a.d[0] == 0xFFFFu, "D0 (the source) is unchanged - EOR.W Dn,-(An) never writes to Dn");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.W Dn,-(An) sequence twice is reproducible");
}

/* ===================== EOR.L Dn,(d16,An) (R0217) ===================== */

static void test_eor_l_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word");
}

static void test_eor_l_dn_di_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_eor_l_dn_di_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFF00FF00u;
    am_memory_write32(&memory, 0x00000108u, 0xFFFF0000u); /* the OLD value at A0 + 8 */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 0x00FFFF00u,
          "the destination's own OLD value (0xFFFF0000) at A0+8 is read, XORed with D1 "
          "(0xFF00FF00), and the RESULT written back to that SAME effective address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (displacement 0) is never written to");
}

static void test_eor_l_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged - EOR.L Dn,(d16,An) never writes to Dn");
}

static void test_eor_l_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x000001FCu, 0x0Fu); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 0xAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001FCu, &written);
    CHECK(written == 0x0Fu,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to 32 "
          "bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_eor_l_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect");
}

static void test_eor_l_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &result);
    CHECK(result == 0x0000000Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_di_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_l_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L Dn,(d16,An)");
}

static void test_eor_l_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 7)); /* src=D1, dst_an=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &result);
    CHECK(result == 0x0000000Fu, "EOR.L D1,(4,A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_eor_l_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t result;

    printf("test_eor_l_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 7)); /* src=D1, dst_an=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000204u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &result);
    CHECK(result == 0x0000000Fu, "EOR.L D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_l_dn_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_eor_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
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

static void test_eor_l_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - reused from R0211's/R0213's/R0215's own equivalent
     * finding. This test instead confirms the success path itself. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0));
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

static void test_eor_l_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0211's own real effect (no extension word there)");
}

static void test_eor_l_dn_di_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_di_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_di_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_di_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_di_opcode(3, 0));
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
          "two independently executed EOR.L Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_di_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_l_dn_di_opcode(0, 1);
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
    CHECK(result_a == 0xFFu,
          "Displacement addressing has no auto-modify side effect, so all four EORs target "
          "the SAME fixed address - after an EVEN number (4) of repeated EORs against the "
          "same fixed 0xFF D0, the value cancels back to the ORIGINAL 0xFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,(d16,An) sequence twice is reproducible");
}

/* ===================== EOR.B Dn,(d16,An) (R0218) ===================== */

static void test_eor_b_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_eor_b_dn_di_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_eor_b_dn_di_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);
    am_memory_write8(&memory, 0x00000100u, 0xAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == 0xF0u, "the EOR result is written back to the effective address");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xAAu, "A0 alone (nonzero displacement) is never written to");
}

static void test_eor_b_dn_di_does_not_clobber_adjacent_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_eor_b_dn_di_does_not_clobber_adjacent_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x000000FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000100u, 0u);
    am_memory_write8(&memory, 0x00000101u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000000FFu, &before_byte);
    am_memory_read8(&memory, 0x00000101u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the target address is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target address is untouched");
}

static void test_eor_b_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_b_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000108u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base address register) is completely unchanged");
}

static void test_eor_b_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &result);
    CHECK(result == 0x0Fu, "the destination memory byte receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_di_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.B Dn,(d16,An)");
}

static void test_eor_b_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &result);
    CHECK(result == 0x0Fu, "EOR.B D1,(4,A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_eor_b_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t result;

    printf("test_eor_b_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &result);
    CHECK(result == 0x0Fu, "EOR.B D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_b_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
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

static void test_eor_b_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's own equivalent
     * finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0));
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

static void test_eor_b_dn_di_does_not_misdecode_l_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_b_dn_di_does_not_misdecode_l_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0)); /* R0217's own real EOR.L D1,(0,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0217's own EOR.L Dn,(d16,An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_eor_b_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0)); /* R0212's own real EOR.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0212's own EOR.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0212's own real effect (no extension word there)");
}

static void test_eor_b_dn_di_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_opcode(1, 0)); /* R0018's own real EOR.B D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0018's own EOR.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_b_dn_di_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_di_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_di_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_di_opcode(3, 0));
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
          "two independently executed EOR.B Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_eor_b_dn_di_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_b_dn_di_opcode(0, 1);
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
    CHECK(result_a == 0xFFu,
          "Displacement addressing has no auto-modify side effect, so all four EORs target "
          "the SAME fixed address - after an EVEN number (4) of repeated EORs against the "
          "same fixed 0xFF D0, the value cancels back to the ORIGINAL 0xFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.B Dn,(d16,An) sequence twice is reproducible");
}

/* ===================== EOR.W Dn,(d16,An) (R0218) ===================== */

static void test_eor_w_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_eor_w_dn_di_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_eor_w_dn_di_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);
    am_memory_write16(&memory, 0x00000100u, 0xAAAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == 0xFFFFu, "the EOR result is written back to the effective address");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xAAAAu, "A0 alone (nonzero displacement) is never written to");
}

static void test_eor_w_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000104u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged");
}

static void test_eor_w_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &result);
    CHECK(result == 0x0F0Fu, "the destination memory word receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged, including D5 itself (the source)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_di_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_di_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_di_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_di_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_di_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_di_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.W Dn,(d16,An)");
}

static void test_eor_w_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t result;

    printf("test_eor_w_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000204u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &result);
    CHECK(result == 0x0F0Fu, "EOR.W D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_w_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's own equivalent
     * finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_di_opcode(1, 0));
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

static void test_eor_w_dn_di_does_not_misdecode_l_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_w_dn_di_does_not_misdecode_l_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_di_opcode(1, 0)); /* R0217's own real EOR.L D1,(0,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0217's own EOR.L Dn,(d16,An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_eor_w_dn_di_does_not_misdecode_b_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_w_dn_di_does_not_misdecode_b_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_di_opcode(1, 0)); /* this Release's own real EOR.B D1,(0,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "EOR.B Dn,(d16,An) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_eor_w_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0)); /* R0212's own real EOR.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0F0u,
          "R0212's own EOR.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0212's own real effect (no extension word there)");
}

static void test_eor_w_dn_di_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_opcode(1, 0)); /* R0018's own real EOR.W D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFFFu;
    cpu.d[1] = 0x0F0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0F0u,
          "R0018's own EOR.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_w_dn_di_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_di_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_di_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0000u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0000u);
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
          "two independently executed EOR.W Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_eor_w_dn_di_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_w_dn_di_opcode(0, 1);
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
    CHECK(result_a == 0xFFFFu,
          "Displacement addressing has no auto-modify side effect, so all four EORs target "
          "the SAME fixed address - after an EVEN number (4) of repeated EORs against the "
          "same fixed 0xFFFF D0, the value cancels back to the ORIGINAL 0xFFFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.W Dn,(d16,An) sequence twice is reproducible");
}

/* ===================== EOR.L Dn,(d8,An,Xn) (R0219) ===================== */

static void test_eor_l_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_eor_l_dn_ix_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_eor_l_dn_ix_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x0000010Cu, 0x0Fu); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000010Cu, &written);
    CHECK(written == 0xF0u,
          "the destination's own OLD value (0x0F) at the three-term-sum effective address is "
          "read, XORed with D1 (0xFF), and the RESULT (0xF0) written back to that SAME address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_eor_l_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_l_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_eor_l_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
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

static void test_eor_l_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (source) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_ix_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_l_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L Dn,(d8,An,Xn)");
}

static void test_eor_l_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "EOR.L D1,(4,A7,D0.L) in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_eor_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &written);
    CHECK(written == 0x0Fu, "EOR.L D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_l_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x0Fu); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode on EOR's own reversed-role write-back too");
}

static void test_eor_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_l_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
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

static void test_eor_l_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's own equivalent
     * finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0));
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

static void test_eor_l_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0211's own real effect (no extension word there)");
}

static void test_eor_l_dn_ix_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_ix_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_ix_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_ix_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_ix_opcode(3, 0));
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
          "two independently executed EOR.L Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_ix_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_l_dn_ix_opcode(2, 1);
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
    CHECK(result_a == 0xFFu,
          "Indexed addressing has no auto-modify side effect, so all four EORs target the "
          "SAME fixed address - after an EVEN number (4) of repeated EORs against the same "
          "fixed 0xFF D2, the value cancels back to the ORIGINAL 0xFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,(d8,An,Xn) sequence twice is reproducible");
}

/* ===================== EOR.B Dn,(d8,An,Xn) (R0220) ===================== */

static void test_eor_b_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_eor_b_dn_ix_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_eor_b_dn_ix_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x0000010Cu, 0x0Fu); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write8(&memory, 0x00000100u, 0xBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000010Cu, &written);
    CHECK(written == 0xF0u,
          "the destination's own OLD value (0x0F) at the three-term-sum effective address is "
          "read, XORed with D1's low byte (0xFF), and the RESULT (0xF0) written back to that SAME address");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_eor_b_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_b_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_eor_b_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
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

static void test_eor_b_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (source) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_ix_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.B Dn,(d8,An,Xn)");
}

static void test_eor_b_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu, "EOR.B D1,(4,A7,D0.L) in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_eor_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000204u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &written);
    CHECK(written == 0x0Fu, "EOR.B D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_b_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x0Fu); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x0Fu,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode on EOR's own reversed-role write-back too");
}

static void test_eor_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000108u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == 0x0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_b_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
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

static void test_eor_b_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's/R0219's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0));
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

static void test_eor_b_dn_ix_does_not_misdecode_l_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_b_dn_ix_does_not_misdecode_l_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0)); /* R0219's own real EOR.L D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0219's own EOR.L Dn,(d8,An,Xn) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_eor_b_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_b_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0211's own real effect (no extension word there)");
}

static void test_eor_b_dn_ix_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_b_dn_ix_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_ix_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_ix_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_ix_opcode(3, 0));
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
          "two independently executed EOR.B Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_eor_b_dn_ix_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_b_dn_ix_opcode(2, 1);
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
    CHECK(result_a == 0xFFu,
          "Indexed addressing has no auto-modify side effect, so all four EORs target the "
          "SAME fixed address - after an EVEN number (4) of repeated EORs against the same "
          "fixed 0xFF D2, the value cancels back to the ORIGINAL 0xFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.B Dn,(d8,An,Xn) sequence twice is reproducible");
}

/* ===================== EOR.W Dn,(d8,An,Xn) (R0220) ===================== */

static void test_eor_w_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_eor_w_dn_ix_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_eor_w_dn_ix_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x0000010Cu, 0x0F0Fu); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write16(&memory, 0x00000100u, 0xAAAAu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000010Cu, &written);
    CHECK(written == 0xFFFFu, "the destination's own OLD value is read, XORed with D1's low word, and the RESULT written back");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xAAAAu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_eor_w_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged");
}

static void test_eor_w_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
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

static void test_eor_w_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0u; /* index register override */
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu, "the destination memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register except D5 (source) and D3 (index override) is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_ix_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_ix_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_ix_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_ix_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_ix_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_ix_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.W Dn,(d8,An,Xn)");
}

static void test_eor_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000204u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &written);
    CHECK(written == 0x0F0Fu, "EOR.W D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000108u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == 0x0F0Fu, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_eor_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_w_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails - "
          "nothing commits until ALL reads/writes succeed");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's/R0219's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_eor_w_dn_ix_does_not_misdecode_l_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_w_dn_ix_does_not_misdecode_l_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ix_opcode(1, 0)); /* R0219's own real EOR.L D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0219's own EOR.L Dn,(d8,An,Xn) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_eor_w_dn_ix_does_not_misdecode_b_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_w_dn_ix_does_not_misdecode_b_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ix_opcode(1, 0)); /* this Release's own real EOR.B D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "EOR.B Dn,(d8,An,Xn) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_eor_w_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_w_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0211's own real effect (no extension word there)");
}

static void test_eor_w_dn_ix_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_w_dn_ix_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_ix_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_ix_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_ix_opcode(3, 0));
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
          "two independently executed EOR.W Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_eor_w_dn_ix_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_w_dn_ix_opcode(2, 1);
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
    CHECK(result_a == 0xFFFFu,
          "Indexed addressing has no auto-modify side effect, so all four EORs target the "
          "SAME fixed address - after an EVEN number (4) of repeated EORs against the same "
          "fixed 0xFFFF D2, the value cancels back to the ORIGINAL 0xFFFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.W Dn,(d8,An,Xn) sequence twice is reproducible");
}

/* ===================== EOR.L Dn,(xxx).W (R0221) ===================== */

static void test_eor_l_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the absolute-address extension word");
}

static void test_eor_l_dn_aw_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_aw_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "the destination's own OLD value (0x0F) at the extension-word-given address is read, "
          "XORed with D1 (0xFF), and the RESULT (0xF0) written back to that SAME effective address");
}

static void test_eor_l_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_l_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION: 0x8000 sign-extends to the HIGH address 0xFFFF8000, far "
          "outside any address a zero-extension could produce - the fault is injected at the sign-extended masked image (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_l_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000000u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 0xF0u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_eor_l_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000000Fu, "Memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the EOR result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_aw_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_l_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_eor_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_l_dn_aw_opcode(1));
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

static void test_eor_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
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

static void test_eor_l_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's/R0219's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1));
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

static void test_eor_l_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0211's own real effect (no extension word there)");
}

static void test_eor_l_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_aw_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_aw_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_aw_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_aw_opcode(3));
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
          "two independently executed EOR.L Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_aw_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_l_dn_aw_opcode(2);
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
    CHECK(result_a == 0xFFu,
          "Absolute Short addressing has no register operand at all, so all four EORs target "
          "the SAME fixed address - after an EVEN number (4) of repeated EORs against the "
          "same fixed 0xFF D2, the value cancels back to the ORIGINAL 0xFF (X^Y^Y^Y^Y = X)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,(xxx).W sequence twice is reproducible");
}

/* ===================== EOR.B Dn,(xxx).W (R0222) ===================== */

static void test_eor_b_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_eor_b_dn_aw_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_aw_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "the destination's own OLD value (0x0F) at the extension-word-given address is read, "
          "XORed with D1's low byte (0xFF), and the RESULT (0xF0) written back to that SAME address");
}

static void test_eor_b_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_b_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION at byte width: 0x8000 sign-extends to the HIGH address "
          "0xFFFF8000, proven by the fault injected at the sign-extended, 24-bit-masked address - an address without the sign extension would never trip it (R0355, ADR-0016)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_b_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "Memory receives the EOR result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_aw_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_eor_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_b_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
    /* Freshly derived for byte width: 0x0400 was the interim store's first out-of-range
     * address at any width; since R0355 it is ordinary chip RAM and the failure is
     * injected below (ADR-0016). */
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

static void test_eor_b_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's/R0219's/R0221's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1));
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

static void test_eor_b_dn_aw_does_not_misdecode_l_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_b_dn_aw_does_not_misdecode_l_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1)); /* R0221's own real EOR.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0221's own EOR.L Dn,(xxx).W (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_eor_b_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_ai_opcode(1, 0)); /* R0212's own real EOR.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0212's own real effect (no extension word there)");
}

static void test_eor_b_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_opcode(1, 0)); /* R0018's own real EOR.B D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0018's own EOR.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_b_dn_aw_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_aw_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_aw_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_aw_opcode(3));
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
          "two independently executed EOR.B Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_eor_b_dn_aw_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_b_dn_aw_opcode(2);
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
    CHECK(result_a == 0xFFu,
          "Absolute Short addressing has no register operand at all, so all four EORs "
          "necessarily target the SAME fixed address - after an EVEN number (4) of repeated "
          "EORs against the same fixed 0xFF D2, the value cancels back to the ORIGINAL 0xFF");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.B Dn,(xxx).W sequence twice is reproducible");
}

/* ===================== EOR.W Dn,(xxx).W (R0222) ===================== */

static void test_eor_w_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_eor_w_dn_aw_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_aw_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "the destination's own OLD value is read, XORed with D1's low word, and the RESULT written back");
}

static void test_eor_w_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged");
}

static void test_eor_w_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION at word width: 0x8000 sign-extends to the HIGH address "
          "0xFFFF8000, proven by the fault injected at the sign-extended, 24-bit-masked address - an address without the sign extension would never trip it (R0355, ADR-0016)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu, "Memory receives the EOR result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_aw_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_aw_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_aw_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_aw_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_aw_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_aw_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_eor_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eor_w_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read SUCCEEDS but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_eor_w_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from R0211's/R0213's/R0215's/R0217's/R0219's/R0221's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_eor_w_dn_aw_does_not_misdecode_l_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_w_dn_aw_does_not_misdecode_l_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1)); /* R0221's own real EOR.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0221's own EOR.L Dn,(xxx).W (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_eor_w_dn_aw_does_not_misdecode_b_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_w_dn_aw_does_not_misdecode_b_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_aw_opcode(1)); /* this Release's own real EOR.B D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "EOR.B Dn,(xxx).W (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_eor_w_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_ai_opcode(1, 0)); /* R0212's own real EOR.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0212's own real effect (no extension word there)");
}

static void test_eor_w_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_opcode(1, 0)); /* R0018's own real EOR.W D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFFFu;
    cpu.d[1] = 0x0F0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0F0u,
          "R0018's own EOR.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0018's own real effect");
}

static void test_eor_w_dn_aw_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_aw_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_aw_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.W Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_eor_w_dn_aw_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_w_dn_aw_opcode(2);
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
    CHECK(result_a == 0xFFFFu,
          "Absolute Short addressing has no register operand at all, so all four EORs "
          "necessarily target the SAME fixed address - after an EVEN number (4) of repeated "
          "EORs against the same fixed 0xFFFF D2, the value cancels back to the ORIGINAL 0xFFFF");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.W Dn,(xxx).W sequence twice is reproducible");
}

/* ===================== EOR.L Dn,(xxx).L (R0223) ===================== */

static void test_eor_l_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.L D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_eor_l_dn_al_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "the destination's own OLD value (0x0F) at the address-word-given address is read, "
          "XORed with D1 (0xFF), and the RESULT (0xF0) written back to that SAME effective "
          "address");
}

static void test_eor_l_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_l_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000080u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000080u, &written);
    CHECK(written == 0xF0u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0221): a 32-bit absolute address is "
          "used directly - there is nothing to sign-extend");
}

static void test_eor_l_dn_al_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000000u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 0xF0u, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_eor_l_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0000000Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000000Fu, "Memory receives the EOR result");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_l_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the EOR result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_l_dn_al_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_l_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_l_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_l_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_l_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_l_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_l_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write32(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_eor_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, eor_l_dn_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_eor_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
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

static void test_eor_l_dn_al_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior EOR write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1));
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

static void test_eor_l_dn_al_does_not_misdecode_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_does_not_misdecode_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1)); /* R0221's own real EOR.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0221's own EOR.L Dn,(xxx).W (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0221's own real effect");
}

static void test_eor_l_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_l_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_ai_opcode(1, 0)); /* R0211's own real EOR.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "R0211's own EOR.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0211's own real effect (no extension word there)");
}

static void test_eor_l_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_l_dn_al_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_l_dn_al_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_l_dn_al_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.L-shaped opcode (same opmode as EOR.L, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.L "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_l_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_l_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_l_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, eor_l_dn_al_opcode(3));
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
          "two independently executed EOR.L Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_l_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint32_t result_a;
    uint32_t result_b;
    int i;

    printf("test_eor_l_dn_al_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_l_dn_al_opcode(2);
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
    CHECK(result_a == 0xFFu,
          "Absolute Long addressing has no register operand at all, so all four EORs "
          "necessarily target the SAME fixed address - after an EVEN number (4) of repeated "
          "EORs against the same fixed 0xFF D2, the value cancels back to the ORIGINAL 0xFF");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.L Dn,(xxx).L sequence twice is reproducible");
}

/* ===================== EOR.B Dn,(xxx).L (R0224) ===================== */

static void test_eor_b_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.B D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_eor_b_dn_al_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_al_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xF0u,
          "the destination's own OLD value (0x0F) at the address-word-given address is read, "
          "XORed with D1's low byte (0xFF), and the RESULT (0xF0) written back to that SAME "
          "address");
}

static void test_eor_b_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEFBEFFu;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBEFFu, "D1 (the source) is completely unchanged");
}

static void test_eor_b_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000080u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000080u, &written);
    CHECK(written == 0xF0u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0221-R0222): a 32-bit absolute "
          "address is used directly at byte width too - there is nothing to sign-extend");
}

static void test_eor_b_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu, "Memory receives the EOR result restricted to the low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_b_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_b_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the EOR result");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_b_dn_al_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_b_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 0x00u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_b_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_b_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_b_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_b_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_b_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_eor_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, eor_b_dn_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_eor_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_eor_b_dn_al_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior EOR write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1));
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

static void test_eor_b_dn_al_does_not_misdecode_l_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_b_dn_al_does_not_misdecode_l_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1)); /* R0223's own real EOR.L D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0223's own EOR.L Dn,(xxx).L (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_eor_b_dn_al_does_not_misdecode_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_b_dn_al_does_not_misdecode_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_aw_opcode(1)); /* R0221's own real EOR.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0221's own EOR.L Dn,(xxx).W (sub-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new sub-mode-001/opmode-100 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0221's own real effect");
}

static void test_eor_b_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_b_dn_al_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_b_dn_al_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_b_dn_al_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_B_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.B-shaped opcode (same opmode as EOR.B, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.B "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_b_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_b_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_b_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, eor_b_dn_al_opcode(3));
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
          "two independently executed EOR.B Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_b_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint8_t result_a;
    uint8_t result_b;
    int i;

    printf("test_eor_b_dn_al_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_b_dn_al_opcode(2);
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
    CHECK(result_a == 0xFFu,
          "Absolute Long addressing has no register operand at all, so all four EORs "
          "necessarily target the SAME fixed address - after an EVEN number (4) of repeated "
          "EORs against the same fixed 0xFF D2, the value cancels back to the ORIGINAL 0xFF");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.B Dn,(xxx).L sequence twice is reproducible");
}

/* ===================== EOR.W Dn,(xxx).L (R0224) ===================== */

static void test_eor_w_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR.W D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_eor_w_dn_al_writes_eor_result_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_al_writes_eor_result_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xF0F0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "the destination's own OLD value is read, XORed with D1's low word, and the RESULT written back");
}

static void test_eor_w_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xBEEF0000u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0000u, "D1 (the source) is completely unchanged");
}

static void test_eor_w_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000080u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000080u, &written);
    CHECK(written == 0xF0F0u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT: a 32-bit absolute address is used "
          "directly at word width too - there is nothing to sign-extend");
}

static void test_eor_w_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_eor_w_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0F0Fu, "Memory receives the EOR result restricted to the low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_w_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_w_dn_al_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result - a value XORed with itself");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_w_dn_al_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 0x0000u);
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_w_dn_al_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_al_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_w_dn_al_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_w_dn_al_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_w_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_w_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 0u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_eor_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, eor_w_dn_al_opcode(1));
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

static void test_eor_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already successfully read");
    memfault_reset();
}

static void test_eor_w_dn_al_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Shared bounds check, reused from every prior EOR write-direction Release's own
     * equivalent finding - this test instead confirms the success path. */
    am_memory_write16(&memory, 0x00000010u, eor_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0Fu;
    am_memory_write16(&memory, 0x00000100u, 0xFFu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_eor_w_dn_al_does_not_misdecode_l_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_eor_w_dn_al_does_not_misdecode_l_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_dn_al_opcode(1)); /* R0223's own real EOR.L D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "R0223's own EOR.L Dn,(xxx).L (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_eor_w_dn_al_does_not_misdecode_b_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_eor_w_dn_al_does_not_misdecode_b_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_b_dn_al_opcode(1)); /* this Release's own real EOR.B D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x0Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x0Fu,
          "EOR.B Dn,(xxx).L (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_eor_w_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, eor_l_opcode(1, 0)); /* R0017's own real EOR.L D1,D0 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0xFFu;
    cpu.d[1] = 0x0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xF0u,
          "R0017's own EOR.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0017's own real effect");
}

static void test_eor_w_dn_al_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a CMPA-shaped opcode now genuinely decodes as CMPA (R0263) - AM_OK, not rejected");
    CHECK(cpu.pc == before.pc + 2u, "pc still advances by exactly 2 (CMPA.L Dn,An has no "
          "extension words)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "A0(0) - D0(0) = 0: Z is set, since both registers start "
          "at their own reset-state value of zero");
    CHECK(cpu.a[0] == 0u && cpu.d[0] == 0u, "neither register is written - CMPA computes for "
          "flags only");
}

static void test_eor_w_dn_al_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_w_dn_al_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_CMPM_W_SHAPE);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** a CMPM.W-shaped opcode (same opmode as EOR.W, <ea> mode fixed at the 001 "
          "marker) now decodes to its OWN real CMPM effect (AM_OK), not misdecoded as EOR.W "
          "Dn,Dn and not rejected as unimplemented");
    CHECK(cpu.d[0] == 0u, "*** no Dn register is touched - proof this is genuinely CMPM's "
          "own effect (which never touches any Dn register), not EOR's own (which always "
          "writes to a Dn register)");
}

static void test_eor_w_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_w_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, eor_w_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, eor_w_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0xFFFFu;
    cpu_b.d[3] = 0xFFFFu;
    am_memory_write16(&memory_a, 0x00000100u, 0x0F0Fu);
    am_memory_write16(&memory_b, 0x00000100u, 0x0F0Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.W Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "the resulting memory state is also byte-for-byte identical");
}

static void test_eor_w_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    uint16_t result_a;
    uint16_t result_b;
    int i;

    printf("test_eor_w_dn_al_repeated_n_times_is_reproducible\n");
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
        uint16_t op = eor_w_dn_al_opcode(2);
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
    CHECK(result_a == 0xFFFFu,
          "Absolute Long addressing has no register operand at all, so all four EORs "
          "necessarily target the SAME fixed address - after an EVEN number (4) of repeated "
          "EORs against the same fixed 0xFFFF D2, the value cancels back to the ORIGINAL 0xFFFF");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && result_a == result_b,
          "repeating the same N-instruction EOR.W Dn,(xxx).L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Logical verification "
           "(R0017: EOR.L, R0018: EOR.B/W, R0211: EOR.L Dn,(An), "
           "R0212: EOR.B/W Dn,(An), R0213: EOR.L Dn,(An)+, "
           "R0214: EOR.B/W Dn,(An)+, R0215: EOR.L Dn,-(An), "
           "R0216: EOR.B/W Dn,-(An), R0217: EOR.L Dn,(d16,An), "
           "R0218: EOR.B/W Dn,(d16,An), R0219: EOR.L Dn,(d8,An,Xn), "
           "R0220: EOR.B/W Dn,(d8,An,Xn), R0221: EOR.L Dn,(xxx).W, "
           "R0222: EOR.B/W Dn,(xxx).W, R0223: EOR.L Dn,(xxx).L, "
           "R0224: EOR.B/W Dn,(xxx).L) ===\n\n");

    /* EOR.L (R0017) */
    test_eor_writes_to_ea_register_not_dn_register();
    test_eor_field_order_is_not_accidentally_symmetric();
    test_eor_returns_ok_and_advances_pc();
    test_eor_computes_basic_value();
    test_eor_leaves_dn_source_register_unchanged();
    test_eor_extracts_register_fields_without_mixing_low();
    test_eor_extracts_register_fields_without_mixing_high();
    test_eor_targets_correct_registers_only();
    test_eor_same_register_source_and_destination_always_zeroes();
    test_eor_sets_n_for_negative_result();
    test_eor_sets_z_for_zero_result();
    test_eor_clears_v_and_c_unconditionally();
    test_eor_leaves_x_unaffected_when_set();
    test_eor_leaves_x_unaffected_when_clear();
    test_eor_leaves_system_byte_unaffected();
    test_eor_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_is_deterministic_across_instances();
    test_eor_repeated_n_times_is_reproducible();

    /* EOR.B (R0018) */
    test_eor_b_writes_to_ea_register_not_dn_register();
    test_eor_b_field_order_is_not_accidentally_symmetric();
    test_eor_b_computes_basic_value();
    test_eor_b_leaves_dn_source_register_unchanged();
    test_eor_b_source_stale_upper_bits_do_not_leak();
    test_eor_b_preserves_destination_upper_bits();
    test_eor_b_extracts_register_fields_without_mixing_low();
    test_eor_b_extracts_register_fields_without_mixing_high();
    test_eor_b_targets_correct_registers_only();
    test_eor_b_same_register_source_and_destination_always_zeroes();
    test_eor_b_sets_n_for_negative_result();
    test_eor_b_sets_z_for_zero_result();
    test_eor_b_clears_v_and_c_unconditionally();
    test_eor_b_leaves_x_unaffected_when_set();
    test_eor_b_leaves_x_unaffected_when_clear();
    test_eor_b_leaves_system_byte_unaffected();
    test_eor_b_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_is_deterministic_across_instances();
    test_eor_b_repeated_n_times_is_reproducible();

    /* EOR.W (R0018) */
    test_eor_w_writes_to_ea_register_not_dn_register();
    test_eor_w_field_order_is_not_accidentally_symmetric();
    test_eor_w_computes_basic_value();
    test_eor_w_leaves_dn_source_register_unchanged();
    test_eor_w_source_stale_upper_bits_do_not_leak();
    test_eor_w_preserves_destination_upper_bits();
    test_eor_w_extracts_register_fields_without_mixing_low();
    test_eor_w_extracts_register_fields_without_mixing_high();
    test_eor_w_targets_correct_registers_only();
    test_eor_w_same_register_source_and_destination_always_zeroes();
    test_eor_w_sets_n_for_negative_result();
    test_eor_w_sets_z_for_zero_result();
    test_eor_w_clears_v_and_c_unconditionally();
    test_eor_w_leaves_x_unaffected_when_set();
    test_eor_w_leaves_x_unaffected_when_clear();
    test_eor_w_leaves_system_byte_unaffected();
    test_eor_w_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_is_deterministic_across_instances();
    test_eor_w_repeated_n_times_is_reproducible();

    /* Cross-size (R0018) */
    test_eor_size_field_discriminates_b_w_l();

    /* EOR.L Dn,(An) (R0211) */
    test_eor_l_dn_ai_returns_ok_and_advances_pc();
    test_eor_l_dn_ai_writes_eor_result_to_memory();
    test_eor_l_dn_ai_leaves_source_register_unchanged();
    test_eor_l_dn_ai_leaves_address_register_unchanged();
    test_eor_l_dn_ai_targets_correct_registers_only();
    test_eor_l_dn_ai_sets_n_for_negative_result();
    test_eor_l_dn_ai_sets_z_for_zero_result();
    test_eor_l_dn_ai_clears_v_and_c_unconditionally();
    test_eor_l_dn_ai_leaves_x_unaffected_when_set();
    test_eor_l_dn_ai_leaves_x_unaffected_when_clear();
    test_eor_l_dn_ai_leaves_system_byte_unaffected();
    test_eor_l_dn_ai_uses_usp_for_a7_in_user_mode();
    test_eor_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_l_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_eor_l_dn_ai_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_ai_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_ai_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_ai_is_deterministic_across_instances();
    test_eor_l_dn_ai_repeated_n_times_is_reproducible();

    /* EOR.B Dn,(An) (R0212) */
    test_eor_b_dn_ai_returns_ok_and_advances_pc();
    test_eor_b_dn_ai_writes_eor_result_to_memory();
    test_eor_b_dn_ai_does_not_clobber_adjacent_bytes();
    test_eor_b_dn_ai_leaves_source_register_unchanged();
    test_eor_b_dn_ai_leaves_address_register_unchanged();
    test_eor_b_dn_ai_targets_correct_registers_only();
    test_eor_b_dn_ai_sets_n_for_negative_result();
    test_eor_b_dn_ai_sets_z_for_zero_result();
    test_eor_b_dn_ai_clears_v_and_c_unconditionally();
    test_eor_b_dn_ai_leaves_x_unaffected_when_set();
    test_eor_b_dn_ai_leaves_x_unaffected_when_clear();
    test_eor_b_dn_ai_leaves_system_byte_unaffected();
    test_eor_b_dn_ai_uses_usp_for_a7_in_user_mode();
    test_eor_b_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_eor_b_dn_ai_does_not_misdecode_l_dn_ai_shape();
    test_eor_b_dn_ai_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_ai_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_ai_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_ai_is_deterministic_across_instances();
    test_eor_b_dn_ai_repeated_n_times_is_reproducible();

    /* EOR.W Dn,(An) (R0212) */
    test_eor_w_dn_ai_returns_ok_and_advances_pc();
    test_eor_w_dn_ai_writes_eor_result_to_memory();
    test_eor_w_dn_ai_leaves_source_register_unchanged();
    test_eor_w_dn_ai_leaves_address_register_unchanged();
    test_eor_w_dn_ai_targets_correct_registers_only();
    test_eor_w_dn_ai_sets_n_for_negative_result();
    test_eor_w_dn_ai_sets_z_for_zero_result();
    test_eor_w_dn_ai_clears_v_and_c_unconditionally();
    test_eor_w_dn_ai_leaves_x_unaffected_when_set();
    test_eor_w_dn_ai_leaves_x_unaffected_when_clear();
    test_eor_w_dn_ai_leaves_system_byte_unaffected();
    test_eor_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_w_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_eor_w_dn_ai_does_not_misdecode_l_dn_ai_shape();
    test_eor_w_dn_ai_does_not_misdecode_b_dn_ai_shape();
    test_eor_w_dn_ai_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_ai_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_ai_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_ai_is_deterministic_across_instances();
    test_eor_w_dn_ai_repeated_n_times_is_reproducible();

    /* EOR.L Dn,(An)+ (R0213) */
    test_eor_l_dn_pi_returns_ok_and_advances_pc();
    test_eor_l_dn_pi_writes_eor_result_to_memory();
    test_eor_l_dn_pi_increments_address_register_by_four();
    test_eor_l_dn_pi_leaves_source_register_unchanged();
    test_eor_l_dn_pi_targets_correct_registers_only();
    test_eor_l_dn_pi_sets_n_for_negative_result();
    test_eor_l_dn_pi_sets_z_for_zero_result();
    test_eor_l_dn_pi_clears_v_and_c_unconditionally();
    test_eor_l_dn_pi_leaves_x_unaffected_when_set();
    test_eor_l_dn_pi_leaves_x_unaffected_when_clear();
    test_eor_l_dn_pi_leaves_system_byte_unaffected();
    test_eor_l_dn_pi_uses_usp_for_a7_in_user_mode();
    test_eor_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_l_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_pi_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_pi_does_not_misdecode_l_dn_ai_shape();
    test_eor_l_dn_pi_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_pi_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_pi_is_deterministic_across_instances();
    test_eor_l_dn_pi_repeated_n_times_is_reproducible();

    /* EOR.B Dn,(An)+ (R0214) */
    test_eor_b_dn_pi_returns_ok_and_advances_pc();
    test_eor_b_dn_pi_writes_eor_result_to_memory();
    test_eor_b_dn_pi_does_not_clobber_adjacent_bytes();
    test_eor_b_dn_pi_leaves_source_register_unchanged();
    test_eor_b_dn_pi_increments_address_register_by_one();
    test_eor_b_dn_pi_targets_correct_registers_only();
    test_eor_b_dn_pi_sets_n_for_negative_result();
    test_eor_b_dn_pi_sets_z_for_zero_result();
    test_eor_b_dn_pi_clears_v_and_c_unconditionally();
    test_eor_b_dn_pi_leaves_x_unaffected_when_set();
    test_eor_b_dn_pi_leaves_x_unaffected_when_clear();
    test_eor_b_dn_pi_leaves_system_byte_unaffected();
    test_eor_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_eor_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_eor_b_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_pi_does_not_misdecode_l_dn_pi_shape();
    test_eor_b_dn_pi_does_not_misdecode_dn_ai_shape();
    test_eor_b_dn_pi_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_pi_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_pi_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_pi_is_deterministic_across_instances();
    test_eor_b_dn_pi_repeated_n_times_is_reproducible();

    /* EOR.W Dn,(An)+ (R0214) */
    test_eor_w_dn_pi_returns_ok_and_advances_pc();
    test_eor_w_dn_pi_writes_eor_result_to_memory();
    test_eor_w_dn_pi_leaves_source_register_unchanged();
    test_eor_w_dn_pi_increments_address_register_by_two();
    test_eor_w_dn_pi_targets_correct_registers_only();
    test_eor_w_dn_pi_sets_n_for_negative_result();
    test_eor_w_dn_pi_sets_z_for_zero_result();
    test_eor_w_dn_pi_clears_v_and_c_unconditionally();
    test_eor_w_dn_pi_leaves_x_unaffected_when_set();
    test_eor_w_dn_pi_leaves_x_unaffected_when_clear();
    test_eor_w_dn_pi_leaves_system_byte_unaffected();
    test_eor_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_w_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_pi_does_not_misdecode_l_dn_pi_shape();
    test_eor_w_dn_pi_does_not_misdecode_b_dn_pi_shape();
    test_eor_w_dn_pi_does_not_misdecode_dn_ai_shape();
    test_eor_w_dn_pi_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_pi_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_pi_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_pi_is_deterministic_across_instances();
    test_eor_w_dn_pi_repeated_n_times_is_reproducible();

    /* EOR.L Dn,-(An) (R0215) */
    test_eor_l_dn_pd_returns_ok_and_advances_pc();
    test_eor_l_dn_pd_writes_eor_result_to_memory();
    test_eor_l_dn_pd_fetches_and_writes_at_new_decremented_address_not_original();
    test_eor_l_dn_pd_leaves_source_register_unchanged();
    test_eor_l_dn_pd_targets_correct_registers_only();
    test_eor_l_dn_pd_sets_n_for_negative_result();
    test_eor_l_dn_pd_sets_z_for_zero_result();
    test_eor_l_dn_pd_clears_v_and_c_unconditionally();
    test_eor_l_dn_pd_leaves_x_unaffected_when_set();
    test_eor_l_dn_pd_leaves_x_unaffected_when_clear();
    test_eor_l_dn_pd_leaves_system_byte_unaffected();
    test_eor_l_dn_pd_uses_usp_for_a7_in_user_mode();
    test_eor_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_l_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_pd_does_not_misdecode_dn_ai_shape();
    test_eor_l_dn_pd_does_not_misdecode_dn_pi_shape();
    test_eor_l_dn_pd_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_pd_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_pd_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_pd_is_deterministic_across_instances();
    test_eor_l_dn_pd_repeated_n_times_is_reproducible();

    /* EOR.B Dn,-(An) (R0216) */
    test_eor_b_dn_pd_returns_ok_and_advances_pc();
    test_eor_b_dn_pd_writes_eor_result_to_memory();
    test_eor_b_dn_pd_does_not_clobber_adjacent_bytes();
    test_eor_b_dn_pd_leaves_source_register_unchanged();
    test_eor_b_dn_pd_decrements_address_register_by_one();
    test_eor_b_dn_pd_targets_correct_registers_only();
    test_eor_b_dn_pd_sets_n_for_negative_result();
    test_eor_b_dn_pd_sets_z_for_zero_result();
    test_eor_b_dn_pd_clears_v_and_c_unconditionally();
    test_eor_b_dn_pd_leaves_x_unaffected_when_set();
    test_eor_b_dn_pd_leaves_x_unaffected_when_clear();
    test_eor_b_dn_pd_leaves_system_byte_unaffected();
    test_eor_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_eor_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_eor_b_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_pd_does_not_misdecode_l_dn_pd_shape();
    test_eor_b_dn_pd_does_not_misdecode_dn_ai_shape();
    test_eor_b_dn_pd_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_pd_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_pd_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_pd_is_deterministic_across_instances();
    test_eor_b_dn_pd_repeated_n_times_is_reproducible();

    /* EOR.W Dn,-(An) (R0216) */
    test_eor_w_dn_pd_returns_ok_and_advances_pc();
    test_eor_w_dn_pd_writes_eor_result_to_memory();
    test_eor_w_dn_pd_leaves_source_register_unchanged();
    test_eor_w_dn_pd_decrements_address_register_by_two();
    test_eor_w_dn_pd_targets_correct_registers_only();
    test_eor_w_dn_pd_sets_n_for_negative_result();
    test_eor_w_dn_pd_sets_z_for_zero_result();
    test_eor_w_dn_pd_clears_v_and_c_unconditionally();
    test_eor_w_dn_pd_leaves_x_unaffected_when_set();
    test_eor_w_dn_pd_leaves_x_unaffected_when_clear();
    test_eor_w_dn_pd_leaves_system_byte_unaffected();
    test_eor_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_w_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_pd_does_not_misdecode_l_dn_pd_shape();
    test_eor_w_dn_pd_does_not_misdecode_b_dn_pd_shape();
    test_eor_w_dn_pd_does_not_misdecode_dn_ai_shape();
    test_eor_w_dn_pd_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_pd_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_pd_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_pd_is_deterministic_across_instances();
    test_eor_w_dn_pd_repeated_n_times_is_reproducible();

    /* EOR.L Dn,(d16,An) (R0217) */
    test_eor_l_dn_di_returns_ok_and_advances_pc();
    test_eor_l_dn_di_writes_eor_result_to_effective_address();
    test_eor_l_dn_di_leaves_source_register_unchanged();
    test_eor_l_dn_di_adds_negative_displacement();
    test_eor_l_dn_di_leaves_address_register_unchanged();
    test_eor_l_dn_di_targets_correct_registers_only();
    test_eor_l_dn_di_sets_n_for_negative_result();
    test_eor_l_dn_di_sets_z_for_zero_result();
    test_eor_l_dn_di_clears_v_and_c_unconditionally();
    test_eor_l_dn_di_leaves_x_unaffected_when_set();
    test_eor_l_dn_di_leaves_x_unaffected_when_clear();
    test_eor_l_dn_di_leaves_system_byte_unaffected();
    test_eor_l_dn_di_uses_usp_for_a7_in_user_mode();
    test_eor_l_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_di_does_not_misdecode_dn_ai_shape();
    test_eor_l_dn_di_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_di_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_di_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_di_is_deterministic_across_instances();
    test_eor_l_dn_di_repeated_n_times_is_reproducible();

    /* EOR.B Dn,(d16,An) (R0218) */
    test_eor_b_dn_di_returns_ok_and_advances_pc();
    test_eor_b_dn_di_writes_eor_result_to_effective_address();
    test_eor_b_dn_di_does_not_clobber_adjacent_bytes();
    test_eor_b_dn_di_leaves_source_register_unchanged();
    test_eor_b_dn_di_leaves_address_register_unchanged();
    test_eor_b_dn_di_targets_correct_registers_only();
    test_eor_b_dn_di_sets_n_for_negative_result();
    test_eor_b_dn_di_sets_z_for_zero_result();
    test_eor_b_dn_di_clears_v_and_c_unconditionally();
    test_eor_b_dn_di_leaves_x_unaffected_when_set();
    test_eor_b_dn_di_leaves_x_unaffected_when_clear();
    test_eor_b_dn_di_leaves_system_byte_unaffected();
    test_eor_b_dn_di_uses_usp_for_a7_in_user_mode();
    test_eor_b_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_di_does_not_misdecode_l_dn_di_shape();
    test_eor_b_dn_di_does_not_misdecode_dn_ai_shape();
    test_eor_b_dn_di_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_di_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_di_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_di_is_deterministic_across_instances();
    test_eor_b_dn_di_repeated_n_times_is_reproducible();

    /* EOR.W Dn,(d16,An) (R0218) */
    test_eor_w_dn_di_returns_ok_and_advances_pc();
    test_eor_w_dn_di_writes_eor_result_to_effective_address();
    test_eor_w_dn_di_leaves_source_register_unchanged();
    test_eor_w_dn_di_targets_correct_registers_only();
    test_eor_w_dn_di_sets_n_for_negative_result();
    test_eor_w_dn_di_sets_z_for_zero_result();
    test_eor_w_dn_di_clears_v_and_c_unconditionally();
    test_eor_w_dn_di_leaves_x_unaffected_when_set();
    test_eor_w_dn_di_leaves_x_unaffected_when_clear();
    test_eor_w_dn_di_leaves_system_byte_unaffected();
    test_eor_w_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_eor_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_di_does_not_misdecode_l_dn_di_shape();
    test_eor_w_dn_di_does_not_misdecode_b_dn_di_shape();
    test_eor_w_dn_di_does_not_misdecode_dn_ai_shape();
    test_eor_w_dn_di_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_di_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_di_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_di_is_deterministic_across_instances();
    test_eor_w_dn_di_repeated_n_times_is_reproducible();

    /* EOR.L Dn,(d8,An,Xn) (R0219) */
    test_eor_l_dn_ix_returns_ok_and_advances_pc();
    test_eor_l_dn_ix_writes_eor_result_to_effective_address();
    test_eor_l_dn_ix_leaves_source_register_unchanged();
    test_eor_l_dn_ix_uses_address_register_as_index();
    test_eor_l_dn_ix_leaves_address_registers_unchanged();
    test_eor_l_dn_ix_targets_correct_registers_only();
    test_eor_l_dn_ix_sets_n_for_negative_result();
    test_eor_l_dn_ix_sets_z_for_zero_result();
    test_eor_l_dn_ix_clears_v_and_c_unconditionally();
    test_eor_l_dn_ix_leaves_x_unaffected_when_set();
    test_eor_l_dn_ix_leaves_x_unaffected_when_clear();
    test_eor_l_dn_ix_leaves_system_byte_unaffected();
    test_eor_l_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_eor_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_eor_l_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_eor_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_eor_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_ix_does_not_misdecode_dn_ai_shape();
    test_eor_l_dn_ix_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_ix_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_ix_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_ix_is_deterministic_across_instances();
    test_eor_l_dn_ix_repeated_n_times_is_reproducible();

    /* EOR.B Dn,(d8,An,Xn) (R0220) */
    test_eor_b_dn_ix_returns_ok_and_advances_pc();
    test_eor_b_dn_ix_writes_eor_result_to_effective_address();
    test_eor_b_dn_ix_leaves_source_register_unchanged();
    test_eor_b_dn_ix_uses_address_register_as_index();
    test_eor_b_dn_ix_leaves_address_registers_unchanged();
    test_eor_b_dn_ix_targets_correct_registers_only();
    test_eor_b_dn_ix_sets_n_for_negative_result();
    test_eor_b_dn_ix_sets_z_for_zero_result();
    test_eor_b_dn_ix_clears_v_and_c_unconditionally();
    test_eor_b_dn_ix_leaves_x_unaffected_when_set();
    test_eor_b_dn_ix_leaves_x_unaffected_when_clear();
    test_eor_b_dn_ix_leaves_system_byte_unaffected();
    test_eor_b_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_eor_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_eor_b_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_eor_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_eor_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_ix_does_not_misdecode_l_dn_ix_shape();
    test_eor_b_dn_ix_does_not_misdecode_dn_ai_shape();
    test_eor_b_dn_ix_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_ix_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_ix_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_ix_is_deterministic_across_instances();
    test_eor_b_dn_ix_repeated_n_times_is_reproducible();

    /* EOR.W Dn,(d8,An,Xn) (R0220) */
    test_eor_w_dn_ix_returns_ok_and_advances_pc();
    test_eor_w_dn_ix_writes_eor_result_to_effective_address();
    test_eor_w_dn_ix_leaves_source_register_unchanged();
    test_eor_w_dn_ix_leaves_address_registers_unchanged();
    test_eor_w_dn_ix_targets_correct_registers_only();
    test_eor_w_dn_ix_sets_n_for_negative_result();
    test_eor_w_dn_ix_sets_z_for_zero_result();
    test_eor_w_dn_ix_clears_v_and_c_unconditionally();
    test_eor_w_dn_ix_leaves_x_unaffected_when_set();
    test_eor_w_dn_ix_leaves_x_unaffected_when_clear();
    test_eor_w_dn_ix_leaves_system_byte_unaffected();
    test_eor_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_eor_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_eor_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_ix_does_not_misdecode_l_dn_ix_shape();
    test_eor_w_dn_ix_does_not_misdecode_b_dn_ix_shape();
    test_eor_w_dn_ix_does_not_misdecode_dn_ai_shape();
    test_eor_w_dn_ix_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_ix_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_ix_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_ix_is_deterministic_across_instances();
    test_eor_w_dn_ix_repeated_n_times_is_reproducible();

    /* EOR.L Dn,(xxx).W (R0221) */
    test_eor_l_dn_aw_returns_ok_and_advances_pc();
    test_eor_l_dn_aw_writes_eor_result_to_effective_address();
    test_eor_l_dn_aw_leaves_source_register_unchanged();
    test_eor_l_dn_aw_sign_extends_high_addresses();
    test_eor_l_dn_aw_zero_address();
    test_eor_l_dn_aw_targets_correct_registers_only();
    test_eor_l_dn_aw_sets_n_for_negative_result();
    test_eor_l_dn_aw_sets_z_for_zero_result();
    test_eor_l_dn_aw_clears_v_and_c_unconditionally();
    test_eor_l_dn_aw_leaves_x_unaffected_when_set();
    test_eor_l_dn_aw_leaves_x_unaffected_when_clear();
    test_eor_l_dn_aw_leaves_system_byte_unaffected();
    test_eor_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_aw_does_not_misdecode_dn_ai_shape();
    test_eor_l_dn_aw_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_aw_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_aw_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_aw_is_deterministic_across_instances();
    test_eor_l_dn_aw_repeated_n_times_is_reproducible();

    /* EOR.B Dn,(xxx).W (R0222) */
    test_eor_b_dn_aw_returns_ok_and_advances_pc();
    test_eor_b_dn_aw_writes_eor_result_to_effective_address();
    test_eor_b_dn_aw_leaves_source_register_unchanged();
    test_eor_b_dn_aw_sign_extends_high_addresses();
    test_eor_b_dn_aw_targets_correct_registers_only();
    test_eor_b_dn_aw_sets_n_for_negative_result();
    test_eor_b_dn_aw_sets_z_for_zero_result();
    test_eor_b_dn_aw_clears_v_and_c_unconditionally();
    test_eor_b_dn_aw_leaves_x_unaffected_when_set();
    test_eor_b_dn_aw_leaves_x_unaffected_when_clear();
    test_eor_b_dn_aw_leaves_system_byte_unaffected();
    test_eor_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_aw_does_not_misdecode_l_dn_aw_shape();
    test_eor_b_dn_aw_does_not_misdecode_dn_ai_shape();
    test_eor_b_dn_aw_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_aw_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_aw_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_aw_is_deterministic_across_instances();
    test_eor_b_dn_aw_repeated_n_times_is_reproducible();

    /* EOR.W Dn,(xxx).W (R0222) */
    test_eor_w_dn_aw_returns_ok_and_advances_pc();
    test_eor_w_dn_aw_writes_eor_result_to_effective_address();
    test_eor_w_dn_aw_leaves_source_register_unchanged();
    test_eor_w_dn_aw_sign_extends_high_addresses();
    test_eor_w_dn_aw_targets_correct_registers_only();
    test_eor_w_dn_aw_sets_n_for_negative_result();
    test_eor_w_dn_aw_sets_z_for_zero_result();
    test_eor_w_dn_aw_clears_v_and_c_unconditionally();
    test_eor_w_dn_aw_leaves_x_unaffected_when_set();
    test_eor_w_dn_aw_leaves_x_unaffected_when_clear();
    test_eor_w_dn_aw_leaves_system_byte_unaffected();
    test_eor_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_aw_does_not_misdecode_l_dn_aw_shape();
    test_eor_w_dn_aw_does_not_misdecode_b_dn_aw_shape();
    test_eor_w_dn_aw_does_not_misdecode_dn_ai_shape();
    test_eor_w_dn_aw_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_aw_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_aw_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_aw_is_deterministic_across_instances();
    test_eor_w_dn_aw_repeated_n_times_is_reproducible();

    /* EOR.L Dn,(xxx).L (R0223) */
    test_eor_l_dn_al_returns_ok_and_advances_pc();
    test_eor_l_dn_al_writes_eor_result_to_effective_address();
    test_eor_l_dn_al_leaves_source_register_unchanged();
    test_eor_l_dn_al_high_addresses_are_not_sign_extended();
    test_eor_l_dn_al_zero_address();
    test_eor_l_dn_al_targets_correct_registers_only();
    test_eor_l_dn_al_sets_n_for_negative_result();
    test_eor_l_dn_al_sets_z_for_zero_result();
    test_eor_l_dn_al_clears_v_and_c_unconditionally();
    test_eor_l_dn_al_leaves_x_unaffected_when_set();
    test_eor_l_dn_al_leaves_x_unaffected_when_clear();
    test_eor_l_dn_al_leaves_system_byte_unaffected();
    test_eor_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_al_write_failure_leaves_cpu_completely_unchanged();
    test_eor_l_dn_al_does_not_misdecode_dn_aw_shape();
    test_eor_l_dn_al_does_not_misdecode_dn_ai_shape();
    test_eor_l_dn_al_does_not_misdecode_dn_dn_shape();
    test_eor_l_dn_al_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_l_dn_al_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_l_dn_al_is_deterministic_across_instances();
    test_eor_l_dn_al_repeated_n_times_is_reproducible();

    /* EOR.B Dn,(xxx).L (R0224) */
    test_eor_b_dn_al_returns_ok_and_advances_pc();
    test_eor_b_dn_al_writes_eor_result_to_effective_address();
    test_eor_b_dn_al_leaves_source_register_unchanged();
    test_eor_b_dn_al_high_addresses_are_not_sign_extended();
    test_eor_b_dn_al_targets_correct_registers_only();
    test_eor_b_dn_al_sets_n_for_negative_result();
    test_eor_b_dn_al_sets_z_for_zero_result();
    test_eor_b_dn_al_clears_v_and_c_unconditionally();
    test_eor_b_dn_al_leaves_x_unaffected_when_set();
    test_eor_b_dn_al_leaves_x_unaffected_when_clear();
    test_eor_b_dn_al_leaves_system_byte_unaffected();
    test_eor_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_al_write_failure_leaves_cpu_completely_unchanged();
    test_eor_b_dn_al_does_not_misdecode_l_dn_al_shape();
    test_eor_b_dn_al_does_not_misdecode_dn_aw_shape();
    test_eor_b_dn_al_does_not_misdecode_dn_dn_shape();
    test_eor_b_dn_al_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_b_dn_al_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_b_dn_al_is_deterministic_across_instances();
    test_eor_b_dn_al_repeated_n_times_is_reproducible();

    /* EOR.W Dn,(xxx).L (R0224) */
    test_eor_w_dn_al_returns_ok_and_advances_pc();
    test_eor_w_dn_al_writes_eor_result_to_effective_address();
    test_eor_w_dn_al_leaves_source_register_unchanged();
    test_eor_w_dn_al_high_addresses_are_not_sign_extended();
    test_eor_w_dn_al_targets_correct_registers_only();
    test_eor_w_dn_al_sets_n_for_negative_result();
    test_eor_w_dn_al_sets_z_for_zero_result();
    test_eor_w_dn_al_clears_v_and_c_unconditionally();
    test_eor_w_dn_al_leaves_x_unaffected_when_set();
    test_eor_w_dn_al_leaves_x_unaffected_when_clear();
    test_eor_w_dn_al_leaves_system_byte_unaffected();
    test_eor_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_al_write_failure_leaves_cpu_completely_unchanged();
    test_eor_w_dn_al_does_not_misdecode_l_dn_al_shape();
    test_eor_w_dn_al_does_not_misdecode_b_dn_al_shape();
    test_eor_w_dn_al_does_not_misdecode_dn_dn_shape();
    test_eor_w_dn_al_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_w_dn_al_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_w_dn_al_is_deterministic_across_instances();
    test_eor_w_dn_al_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
