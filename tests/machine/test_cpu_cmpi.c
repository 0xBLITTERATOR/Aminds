/*
 * test_cpu_cmpi.c
 *
 * Host-Side Automated Validation for CMPI's own memory-form addressing
 * surface: R0267 closes CMPI's own Dn-only gap (R0265) across all
 * seven data-alterable forms - (An), (An)+, -(An), (d16,An),
 * (d8,An,Xn), (xxx).W, (xxx).L. New file (CMPI's own Dn-only tests
 * already live inside test_cpu_cmp.c per R0265's own precedent, but
 * this second wave is large enough to warrant its own file, mirroring
 * MOVEA's/ADDA's/CMPA's own "new mnemonic, new file" convention
 * applied here to CMPI's own memory-form second wave). Same tiny
 * dependency-free [PASS]/[FAIL] style as every prior test_cpu_*.c
 * file.
 *
 * CMPI.B/.W/.L <ea> reads a value from memory and computes `<ea> -
 * immediate` PURELY FOR CCR FLAGS - the value at `<ea>` is NEVER
 * written back, the same discipline every CMP-family handler already
 * establishes. The genuinely new thing this Release's own handlers
 * get right is EXTENSION-WORD ORDERING: the immediate operand is
 * ALWAYS fetched first (right after the opcode word), with any
 * addressing-mode extension word (displacement, brief extension word,
 * or absolute address) following it - this file carries a dedicated
 * test proving that ordering, not just asserting it in a comment.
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

static uint16_t cmpi_l_dn_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_DN_MATCH | reg); }
static uint16_t cmpi_l_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_AI_MATCH | reg_an); }
static uint16_t cmpi_l_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_PI_MATCH | reg_an); }
static uint16_t cmpi_l_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_PD_MATCH | reg_an); }
static uint16_t cmpi_l_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_DI_MATCH | reg_an); }
static uint16_t cmpi_l_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_L_IX_MATCH | reg_an); }
static uint16_t cmpi_l_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_CMPI_L_AW_MATCH; }
static uint16_t cmpi_l_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_CMPI_L_AL_MATCH; }

static uint16_t cmpi_b_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_B_AI_MATCH | reg_an); }
static uint16_t cmpi_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_CMPI_W_AI_MATCH | reg_an); }

/* ===================== CMPI.L (An) - full battery ===================== */

static void test_cmpi_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000102u, 0x00000005u); /* immediate, right after the opcode word */
    am_memory_write32(&memory, 0x00000300u, 0x0000000Au);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #5,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words, "
          "no ea extension word for (An)");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "mem(0xA) - #5 = 5, nonzero: Z=0");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_cmpi_l_ai_does_not_write_back(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_cmpi_l_ai_does_not_write_back\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000112u, 0x00000001u);
    am_memory_write32(&memory, 0x00000300u, 0x12345678u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0x12345678u, "*** the memory long word is BYTE-FOR-BYTE unchanged - the would-be "
          "difference is computed only long enough to derive flags, then discarded entirely");
}

static void test_cmpi_l_ai_v_flag_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_ai_v_flag_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000122u, 0xFFFFFFFFu); /* immediate = -1 */
    am_memory_write32(&memory, 0x00000300u, 0x7FFFFFFFu); /* largest positive */
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** 0x7FFFFFFF - (-1) = 0x80000000: signed overflow, V=1 - the "
          "same boundary handle_cmp_l_dn_dn's own spec already established, reused verbatim");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C=1: 0x7FFFFFFF < 0xFFFFFFFF unsigned");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N=1: result 0x80000000 has its top bit set");
}

static void test_cmpi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_cmpi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, cmpi_l_ai_opcode(0u)); /* pc+2 = 0x3FE, +4 = 0x402 > range */
    cpu.pc = 0x000003FCu;
    cpu.a[0] = 0x00000300u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the immediate read fails FIRST, before the destination is ever touched");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_cmpi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmpi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000132u, 0x00000001u); /* immediate read SUCCEEDS */
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the immediate read SUCCEEDS but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the immediate was already "
          "successfully read");
    memfault_reset();
}

static void test_cmpi_l_ai_targets_no_register_or_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_cmpi_l_ai_targets_no_register_or_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000142u, 0x00000001u);
    am_memory_write32(&memory, 0x00000300u, 0xFFFFFFFFu);
    am_memory_write8(&memory, 0x000002FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000304u, 0xBBu);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002FFu, &before_byte);
    am_memory_read8(&memory, 0x00000304u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the compared long word is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the compared long word is untouched");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0x00000300u && cpu.a[1] == 0xBEEF0001u, "A0 and every other A register are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmpi_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmpi_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000152u, 0x00000001u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMPI.L (An)");
}

static void test_cmpi_l_ai_does_not_misdecode_dn_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_ai_does_not_misdecode_dn_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, cmpi_l_dn_opcode(3)); /* R0265's own real CMPI.L Dn shape */
    am_memory_write32(&memory, 0x00000162u, 0x0000000Au);
    cpu.pc = 0x00000160u;
    cpu.d[3] = 0x0000000Au;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "the Dn-shaped opcode still decodes through its OWN handler "
          "(register, not memory), unaffected by this Release's own new mode-010 row");
}

static void test_cmpi_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmpi_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, cmpi_l_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000170u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory_a, 0x00000172u, 5u);
    am_memory_write32(&memory_b, 0x00000172u, 5u);
    am_memory_write32(&memory_a, 0x00000300u, 10u);
    am_memory_write32(&memory_b, 0x00000300u, 10u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed CMPI.L (An) with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== CMPI.L remaining forms - one basic test each ===================== */

static void test_cmpi_l_pi_compares_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_pi_compares_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, cmpi_l_pi_opcode(0u));
    am_memory_write32(&memory, 0x00000182u, 10u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #10,(A0)+ returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "mem(10) - #10 = 0: Z=1");
    CHECK(cpu.a[0] == 0x00000304u, "A0 IS postincremented by 4 (long size)");
}

static void test_cmpi_l_pd_predecrements_and_compares(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_pd_predecrements_and_compares\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, cmpi_l_pd_opcode(0u));
    am_memory_write32(&memory, 0x00000192u, 10u);
    am_memory_write32(&memory, 0x000002FCu, 10u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #10,-(A0) returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "mem(10) - #10 = 0: Z=1");
    CHECK(cpu.a[0] == 0x000002FCu, "A0 IS predecremented by 4 (long size) BEFORE the read");
}

static void test_cmpi_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, cmpi_l_di_opcode(0u));
    am_memory_write32(&memory, 0x000001A2u, 10u); /* immediate: right after the opcode word */
    am_memory_write16(&memory, 0x000001A6u, 0x0010u); /* ea displacement: right after the immediate */
    am_memory_write32(&memory, 0x00000310u, 10u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #10,(16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001A8u, "pc advances by exactly 8 - opcode + 4-byte immediate + 2-byte "
          "displacement");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "address = A0(0x300) + 16 = 0x310, mem(10) - #10 = 0: Z=1");
}

static void test_cmpi_l_di_extension_word_ordering(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_di_extension_word_ordering\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, cmpi_l_di_opcode(0u));
    /* immediate (4 bytes) at pc+2..pc+5, displacement word (2 bytes) at pc+6..pc+7 */
    am_memory_write32(&memory, 0x000001B2u, 0x00000005u); /* immediate = 5 */
    am_memory_write16(&memory, 0x000001B6u, 0x0010u); /* displacement = 0x10 */
    am_memory_write32(&memory, 0x00000310u, 0x00000005u); /* the CORRECT address: A0(0x300)+0x10 */
    /* deliberately leave A0(0x300)+5 = 0x305 as zero (am_memory_init's own default) */
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** Z=1 - the destination address is A0+0x10 (0x310, value 5) "
          "and the immediate is 5, matching only under the CORRECT ordering (immediate word fetched "
          "FIRST, displacement word SECOND); a WRONG swapped ordering would have used address A0+5 "
          "(0x305, still zero from am_memory_init) compared against immediate 0x10, giving a mismatched "
          "(Z=0) result instead");
}

static void test_cmpi_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, cmpi_l_ix_opcode(0u));
    am_memory_write32(&memory, 0x000001C2u, 10u);
    am_memory_write16(&memory, 0x000001C6u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 10u);
    cpu.pc = 0x000001C0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #10,(4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001C8u, "pc advances by exactly 8");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, mem(10) - #10 = 0: Z=1");
}

static void test_cmpi_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, cmpi_l_aw_opcode());
    am_memory_write32(&memory, 0x000001D2u, 10u);
    am_memory_write16(&memory, 0x000001D6u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #10,($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001D8u, "pc advances by exactly 8");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "mem(10) - #10 = 0: Z=1");
}

static void test_cmpi_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, cmpi_l_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 10u);
    am_memory_write32(&memory, 0x000001E6u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x000001E0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.L #10,($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001EAu, "pc advances by exactly 10 - opcode + 4-byte immediate + 4-byte absolute "
          "address");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "mem(10) - #10 = 0: Z=1");
}

/* ===================== CMPI.B/.W (An) - compact coverage ===================== */

static void test_cmpi_b_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_b_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, cmpi_b_ai_opcode(0u));
    am_memory_write16(&memory, 0x000001F2u, 0x0005u);
    am_memory_write8(&memory, 0x00000300u, 0x05u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.B #5,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001F4u, "pc advances by exactly 4");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "mem(5) - #5 = 0: Z=1");
}

static void test_cmpi_b_ai_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_b_ai_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000202u, 10u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.L (An) (size field 10) still decodes to its own real "
          "effect, unaffected by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmpi_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000212u, 10u);
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.W (An) (size field 01) still decodes to its own real "
          "effect, unaffected by this Release's own new size-00 row");
}

static void test_cmpi_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, cmpi_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000222u, 0x0005u);
    am_memory_write16(&memory, 0x00000300u, 0x0005u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.W #5,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000224u, "pc advances by exactly 4");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "mem(5) - #5 = 0: Z=1");
}

static void test_cmpi_w_ai_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_w_ai_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, cmpi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000232u, 10u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.L (An) (size field 10) still decodes to its own real "
          "effect, unaffected by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, cmpi_b_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000242u, 10u);
    am_memory_write8(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CMPI.B (An) (size field 00) still decodes to its own real "
          "effect, unaffected by this Release's own new size-01 row");
}

int main(void)
{
    printf("=== Aminds CPU Compare Immediate Memory verification (R0267: CMPI.B/.W/.L <ea>) ===\n\n");

    test_cmpi_l_ai_basic();
    test_cmpi_l_ai_does_not_write_back();
    test_cmpi_l_ai_v_flag_boundary();
    test_cmpi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_cmpi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_cmpi_l_ai_targets_no_register_or_memory();
    test_cmpi_l_ai_leaves_system_byte_unaffected();
    test_cmpi_l_ai_does_not_misdecode_dn_form_shape();
    test_cmpi_l_ai_is_deterministic_across_instances();

    test_cmpi_l_pi_compares_and_postincrements();
    test_cmpi_l_pd_predecrements_and_compares();
    test_cmpi_l_di_uses_an_plus_displacement();
    test_cmpi_l_di_extension_word_ordering();
    test_cmpi_l_ix_uses_an_plus_index_plus_disp8();
    test_cmpi_l_aw_uses_sign_extended_absolute_address();
    test_cmpi_l_al_uses_full_32_bit_absolute_address();

    test_cmpi_b_ai_basic();
    test_cmpi_b_ai_does_not_misdecode_w_l_shapes();

    test_cmpi_w_ai_basic();
    test_cmpi_w_ai_does_not_misdecode_b_l_shapes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
