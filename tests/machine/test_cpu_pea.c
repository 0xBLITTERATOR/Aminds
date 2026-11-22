/*
 * test_cpu_pea.c
 *
 * Host-Side Automated Validation for the PEA mnemonic: R0242 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * PEA computes the exact same seven "control" addressing submodes as
 * LEA (R0241), but PUSHES the result onto the current stack (A7)
 * instead of storing it into an arbitrary An - reusing handle_bsr's
 * own R0022 push discipline (decrement by 4 before the write, commit
 * the new A7 only after a successful write).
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

static uint16_t pea_ai_opcode(unsigned an_src)
{
    return (uint16_t)(AM_CPU_OPCODE_PEA_AI_MATCH | an_src);
}

static uint16_t pea_di_opcode(unsigned an_src)
{
    return (uint16_t)(AM_CPU_OPCODE_PEA_DI_MATCH | an_src);
}

static uint16_t pea_ix_opcode(unsigned an_src)
{
    return (uint16_t)(AM_CPU_OPCODE_PEA_IX_MATCH | an_src);
}

static uint16_t pea_aw_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_PEA_AW_MATCH;
}

static uint16_t pea_al_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_PEA_AL_MATCH;
}

static uint16_t pea_pcdi_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_PEA_PCDI_MATCH;
}

static uint16_t pea_pcix_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_PEA_PCIX_MATCH;
}

static uint16_t pea_ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

/* ===================== PEA (An) (Address Register Indirect) ===================== */

static void test_pea_ai_returns_ok_and_advances_pc_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_ai_returns_ok_and_advances_pc_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, pea_ai_opcode(0u));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - Address Register Indirect has no extension words");
}

static void test_pea_ai_pushes_address_and_decrements_a7(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_ai_pushes_address_and_decrements_a7\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, pea_ai_opcode(0u));
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000204u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000204u, "A0's own value (0x204) is pushed at the NEW (decremented) stack address");
    CHECK(cpu.usp == 0x000002FCu, "usp decrements by exactly 4, the same discipline BSR's own push uses");
}

static void test_pea_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, pea_ai_opcode(0u));
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000208u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000208u, "A0 (the source) is completely unchanged - PEA never auto-modifies the source");
}

static void test_pea_ai_leaves_ccr_completely_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t sr_flags_before;

    printf("test_pea_ai_leaves_ccr_completely_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, pea_ai_opcode(0u));
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x0000020Cu;
    cpu.usp = 0x00000300u;
    cpu.sr = (uint16_t)(0x001Fu); /* every CCR flag set (X N Z V C), user mode */
    sr_flags_before = (uint16_t)(cpu.sr & 0x001Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x001Fu) == sr_flags_before,
          "*** every CCR flag is bit-for-bit UNCHANGED - PEA touches NO flag at all, matching LEA's own finding");
}

static void test_pea_ai_uses_ssp_when_source_and_destination_are_both_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_ai_uses_ssp_when_source_and_destination_are_both_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, pea_ai_opcode(7u)); /* PEA (A7) */
    cpu.pc = 0x00000050u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000310u;
    cpu.usp = 0xDEADBEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000030Cu, &pushed);
    CHECK(pushed == 0x00000310u,
          "*** PEA (A7): ssp's own OLD value (0x310) is read as the SOURCE, then ssp is "
          "independently decremented by 4 as the DESTINATION stack pointer");
    CHECK(cpu.ssp == 0x0000030Cu, "ssp itself ends up decremented by exactly 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_pea_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_pea_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000060u, pea_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000060u, pea_ai_opcode(0u));
    cpu_a.pc = 0x00000060u;
    cpu_b.pc = 0x00000060u;
    cpu_a.a[0] = 0x00000214u;
    cpu_b.a[0] = 0x00000214u;
    cpu_a.sr = 0u;
    cpu_b.sr = 0u;
    cpu_a.usp = 0x00000300u;
    cpu_b.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed PEA (An) with identical starting state are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

/* ===================== PEA (d16,An) (Displacement) ===================== */

static void test_pea_di_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_di_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, pea_di_opcode(0u));
    am_memory_write16(&memory, 0x00000072u, 0x0004u);
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (4,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000074u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_pea_di_pushes_correct_displaced_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_di_pushes_correct_displaced_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, pea_di_opcode(0u));
    am_memory_write16(&memory, 0x00000082u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000080u;
    cpu.a[0] = 0x00000210u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x0000020Cu, "*** SIGN-EXTENSION: A0 + (-4) = 0x20C is pushed, correctly SUBTRACTING");
}

static void test_pea_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_pea_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, pea_di_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000200u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the displacement extension-word READ fails, before any push is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged, usp included");
    memfault_reset();
}

static void test_pea_di_push_failure_leaves_a7_and_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_pea_di_push_failure_leaves_a7_and_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, pea_di_opcode(0u));
    am_memory_write16(&memory, 0x00000092u, 0x0000u);
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = 0u;
    cpu.usp = 0x00000002u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the push ITSELF fails (injected at the new stack address - R0355) - a genuinely new PEA-only "
          "failure class LEA never has, since LEA never writes through Memory at all");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - usp is NOT decremented on a failed push");
    memfault_reset();
}

static void test_pea_di_does_not_misdecode_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_di_does_not_misdecode_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, pea_ai_opcode(0u)); /* R0242's own real AI shape */
    cpu.pc = 0x000000A0u;
    cpu.a[0] = 0x00000220u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x000000A2u,
          "the AI-shaped opcode still decodes through its OWN handler, not DI's - pc only advances by 2");
}

/* ===================== PEA (d8,An,Xn) (Indexed) ===================== */

static void test_pea_ix_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_ix_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, pea_ix_opcode(0u));
    am_memory_write16(&memory, 0x000000B2u, pea_ix_extension_word(0u, 2u, 1u, 4));
    cpu.pc = 0x000000B0u;
    cpu.a[0] = 0x00000200u;
    cpu.d[2] = 0x00000008u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000000B4u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_pea_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, pea_ix_opcode(0u));
    am_memory_write16(&memory, 0x000000C2u, pea_ix_extension_word(1u, 3u, 1u, 0)); /* A3 index */
    cpu.pc = 0x000000C0u;
    cpu.a[0] = 0x00000224u;
    cpu.a[3] = 0x00000004u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000228u, "*** ADDRESS REGISTER AS INDEX: A0 + A3(4) + 0 = 0x228 is pushed");
}

static void test_pea_ix_does_not_misdecode_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_ix_does_not_misdecode_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, pea_di_opcode(0u)); /* R0242's own real DI shape */
    am_memory_write16(&memory, 0x000000D2u, 0x0008u);
    cpu.pc = 0x000000D0u;
    cpu.a[0] = 0x00000230u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x000000D4u, "the DI-shaped opcode still decodes through its OWN handler, not IX's");
}

/* ===================== PEA (xxx).W (Absolute Short) ===================== */

static void test_pea_aw_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_aw_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, pea_aw_opcode());
    am_memory_write16(&memory, 0x000000E2u, 0x0100u);
    cpu.pc = 0x000000E0u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA ($100).W returns AM_OK");
    CHECK(cpu.pc == 0x000000E4u, "pc advances by exactly 4 - opcode word plus one 16-bit absolute address");
}

static void test_pea_aw_pushes_correct_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_aw_pushes_correct_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, pea_aw_opcode());
    am_memory_write16(&memory, 0x000000F2u, 0x0120u);
    cpu.pc = 0x000000F0u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000120u, "the absolute short address (0x120) is pushed directly");
}

static void test_pea_aw_does_not_misdecode_al_or_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_aw_does_not_misdecode_al_or_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_memory_write16(&memory, 0x00000100u, pea_al_opcode()); /* R0242's own real AL shape */
    am_memory_write32(&memory, 0x00000102u, 0x00000130u);
    cpu.pc = 0x00000100u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x00000106u, "the AL-shaped opcode still decodes through its OWN handler (pc += 6), not AW's");

    am_memory_write16(&memory, 0x00000110u, pea_ix_opcode(0u)); /* R0242's own real IX shape */
    am_memory_write16(&memory, 0x00000112u, pea_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000234u;
    cpu.d[0] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x00000114u, "the IX-shaped opcode still decodes through its OWN handler, not AW's");
}

/* ===================== PEA (xxx).L (Absolute Long) ===================== */

static void test_pea_al_returns_ok_and_advances_pc_by_six(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_al_returns_ok_and_advances_pc_by_six\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, pea_al_opcode());
    am_memory_write32(&memory, 0x00000122u, 0x00000100u);
    cpu.pc = 0x00000120u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA ($100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000126u,
          "pc advances by exactly 6 - a NEW value, opcode word + FOUR bytes of absolute address");
}

static void test_pea_al_pushes_correct_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_al_pushes_correct_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, pea_al_opcode());
    am_memory_write32(&memory, 0x00000132u, 0x00000140u);
    cpu.pc = 0x00000130u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000140u, "the full 32-bit absolute long address is pushed directly");
}

static void test_pea_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_pea_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, pea_al_opcode());
    cpu.pc = 0x000003FCu; /* only 4 bytes remain (0x3FE-0x401): the 32-bit address read overruns */
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the 32-bit absolute-address read fails, before any push is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

/* ===================== PEA (d16,PC) (PC-relative Displacement) ===================== */

static void test_pea_pcdi_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_pcdi_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, pea_pcdi_opcode());
    am_memory_write16(&memory, 0x00000142u, 0x0010u);
    cpu.pc = 0x00000140u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (16,PC) returns AM_OK");
    CHECK(cpu.pc == 0x00000144u, "pc advances by exactly 4 - opcode word plus displacement extension word");
}

static void test_pea_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, pea_pcdi_opcode());
    am_memory_write16(&memory, 0x00000152u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000150u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000162u,
          "*** PC-RELATIVE BASE: the base is the address of the EXTENSION WORD ITSELF (0x152), "
          "not the opcode address (0x150) - 0x152 + 16 = 0x162");
}

static void test_pea_pcdi_does_not_misdecode_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_pcdi_does_not_misdecode_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, pea_al_opcode()); /* R0242's own real AL shape */
    am_memory_write32(&memory, 0x00000162u, 0x00000170u);
    cpu.pc = 0x00000160u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000166u, "the AL-shaped opcode still decodes through its OWN handler, not PCDI's");
}

/* ===================== PEA (d8,PC,Xn) (PC-relative Indexed) ===================== */

static void test_pea_pcix_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_pea_pcix_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, pea_pcix_opcode());
    am_memory_write16(&memory, 0x00000172u, pea_ix_extension_word(0u, 0u, 1u, 0));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 0u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (0,PC,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_pea_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_pea_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, pea_pcix_opcode());
    am_memory_write16(&memory, 0x00000182u, pea_ix_extension_word(0u, 2u, 1u, 8));
    cpu.pc = 0x00000180u;
    cpu.d[2] = 0x00000004u;
    cpu.sr = 0u;
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x0000018Eu,
          "*** PC-RELATIVE BASE: 0x182 (extension-word address) + D2(4) + 8 = 0x18E, not "
          "relative to the opcode address (0x180)");
}

static void test_pea_pcix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_pea_pcix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000190u, pea_pcix_opcode());
    am_memory_write16(&memory_a, 0x00000192u, pea_ix_extension_word(1u, 4u, 1u, 4));
    am_memory_write16(&memory_b, 0x00000190u, pea_pcix_opcode());
    am_memory_write16(&memory_b, 0x00000192u, pea_ix_extension_word(1u, 4u, 1u, 4));
    cpu_a.pc = 0x00000190u;
    cpu_b.pc = 0x00000190u;
    cpu_a.a[4] = 0x00000004u;
    cpu_b.a[4] = 0x00000004u;
    cpu_a.sr = 0u;
    cpu_b.sr = 0u;
    cpu_a.usp = 0x00000300u;
    cpu_b.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed PEA (d8,PC,Xn) with identical starting state are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "resulting memory is byte-for-byte identical too");
}

int main(void)
{
    printf("=== Aminds CPU Program Control verification "
           "(R0242: PEA <ea> - Address Register Indirect, Displacement, Indexed, "
           "Absolute Short, Absolute Long, PC-relative Displacement, PC-relative Indexed) "
           "===\n\n");

    test_pea_ai_returns_ok_and_advances_pc_by_two();
    test_pea_ai_pushes_address_and_decrements_a7();
    test_pea_ai_leaves_source_register_unchanged();
    test_pea_ai_leaves_ccr_completely_untouched();
    test_pea_ai_uses_ssp_when_source_and_destination_are_both_a7_in_supervisor_mode();
    test_pea_ai_is_deterministic_across_instances();

    test_pea_di_returns_ok_and_advances_pc_by_four();
    test_pea_di_pushes_correct_displaced_address();
    test_pea_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_pea_di_push_failure_leaves_a7_and_cpu_completely_unchanged();
    test_pea_di_does_not_misdecode_ai_shape();

    test_pea_ix_returns_ok_and_advances_pc_by_four();
    test_pea_ix_uses_address_register_as_index();
    test_pea_ix_does_not_misdecode_di_shape();

    test_pea_aw_returns_ok_and_advances_pc_by_four();
    test_pea_aw_pushes_correct_absolute_address();
    test_pea_aw_does_not_misdecode_al_or_ix_shape();

    test_pea_al_returns_ok_and_advances_pc_by_six();
    test_pea_al_pushes_correct_absolute_address();
    test_pea_al_address_word_read_failure_leaves_cpu_completely_unchanged();

    test_pea_pcdi_returns_ok_and_advances_pc_by_four();
    test_pea_pcdi_uses_extension_word_address_as_base();
    test_pea_pcdi_does_not_misdecode_al_shape();

    test_pea_pcix_returns_ok_and_advances_pc_by_four();
    test_pea_pcix_uses_extension_word_address_as_base();
    test_pea_pcix_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
