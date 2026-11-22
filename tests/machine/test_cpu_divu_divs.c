/*
 * test_cpu_divu_divs.c
 *
 * Host-Side Automated Validation for R0304 (CPU DIVU.W Dy,Dx / DIVS.W
 * Dy,Dx) and R0305 (the remaining ten `<ea>` source forms per
 * mnemonic). Same tiny dependency-free [PASS]/[FAIL] style as
 * test_cpu_mulu_muls.c, combining that file's own bundled-pair
 * structure with test_cpu_chk.c's own trap-test setup technique (a
 * valid vector table entry plus enough ssp room for the exception
 * frame push).
 *
 * The FIRST instruction family in this codebase's own history with
 * TWO independent failure paths for the same operation: divide-by-
 * zero TRAPS (vector 5, Zero Divide - architecturally cannot
 * proceed), while quotient overflow ABORTS WITHOUT TRAPPING (Dx left
 * completely unchanged, only V set) - genuinely different outcomes,
 * not two names for the same thing.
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

static uint16_t divu_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | (dx << 9) | dy); }
static uint16_t divs_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_MATCH | (dx << 9) | dy); }

static uint16_t divu_w_ai_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_AI_MATCH   | (dx << 9) | an); }
static uint16_t divu_w_pi_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_PI_MATCH   | (dx << 9) | an); }
static uint16_t divu_w_pd_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_PD_MATCH   | (dx << 9) | an); }
static uint16_t divu_w_di_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_DI_MATCH   | (dx << 9) | an); }
static uint16_t divu_w_ix_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_IX_MATCH   | (dx << 9) | an); }
static uint16_t divu_w_aw_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_AW_MATCH   | (dx << 9)); }
static uint16_t divu_w_al_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_AL_MATCH   | (dx << 9)); }
static uint16_t divu_w_pcdi_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_PCDI_MATCH | (dx << 9)); }
static uint16_t divu_w_pcix_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_PCIX_MATCH | (dx << 9)); }
static uint16_t divu_w_imm_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_DIVU_W_IMM_MATCH  | (dx << 9)); }

static uint16_t divs_w_ai_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_AI_MATCH   | (dx << 9) | an); }
static uint16_t divs_w_pi_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_PI_MATCH   | (dx << 9) | an); }
static uint16_t divs_w_pd_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_PD_MATCH   | (dx << 9) | an); }
static uint16_t divs_w_di_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_DI_MATCH   | (dx << 9) | an); }
static uint16_t divs_w_ix_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_IX_MATCH   | (dx << 9) | an); }
static uint16_t divs_w_aw_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_AW_MATCH   | (dx << 9)); }
static uint16_t divs_w_al_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_AL_MATCH   | (dx << 9)); }
static uint16_t divs_w_pcdi_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_PCDI_MATCH | (dx << 9)); }
static uint16_t divs_w_pcix_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_PCIX_MATCH | (dx << 9)); }
static uint16_t divs_w_imm_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_DIVS_W_IMM_MATCH  | (dx << 9)); }

/* ---------------------------------------------------------------- */
/* DIVU.W Dy,Dx                                                      */
/* ---------------------------------------------------------------- */

static void test_divu_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 100u;
    cpu.d[2] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W D2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14 (0x000E) in the low word, remainder 2 (0x0002) in the high word");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_divu_treats_divisor_as_unsigned(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_treats_divisor_as_unsigned\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 10u;
    cpu.d[2] = 0xFFFFu; /* interpreted as 65535 unsigned, NOT -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x000A0000u, "*** 10 / 65535 (0xFFFF unsigned) == quotient 0, remainder 10 - DIVU never treats the divisor as negative");
}

static void test_divu_zero_divisor_traps_to_vector_5(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_zero_divisor_traps_to_vector_5\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, divu_w_opcode(1u, 2u));
    am_memory_write32(&memory, 5u * 4u, 0x00000360u); /* vector 5: Zero Divide handler address */
    cpu.pc = 0x00000200u;
    cpu.d[1] = 100u;
    cpu.d[2] = 0u; /* divisor is zero */
    cpu.ssp = 0x00000380u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000360u, "*** pc is loaded from vector 5's own (Zero Divide) handler address");
    CHECK(cpu.d[1] == 100u, "D1 (the dividend) is completely unchanged - the trap fires before any register write");
}

static void test_divu_quotient_overflow_leaves_dx_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_quotient_overflow_leaves_dx_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0xFFFF0000u; /* dividend so large that quotient/1 cannot fit in 16 bits */
    cpu.d[2] = 1u;
    cpu.sr = AM_CPU_SR_N; /* poisoned: must NOT be touched by the overflow path */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W D2,D1 (overflow) still returns AM_OK - overflow aborts, it does not trap");
    CHECK(cpu.d[1] == 0xFFFF0000u, "*** D1 is COMPLETELY UNCHANGED on quotient overflow - a genuine value no-op, unlike the trap path");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the true quotient does not fit in 16 bits");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "*** N is left completely UNTOUCHED on overflow (still reflects the poisoned pre-existing value) - no data value exists to reflect");
    CHECK(cpu.pc == 0x00000032u, "pc still advances by exactly 2 even on overflow");
}

static void test_divu_max_valid_quotient_does_not_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_max_valid_quotient_does_not_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0x0000FFFFu; /* dividend 65535 */
    cpu.d[2] = 1u; /* divisor 1: quotient == 65535, exactly the widest legal unsigned quotient */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** quotient == 0xFFFF is the widest quotient that still fits - V stays clear at this exact boundary");
    CHECK(cpu.d[1] == 0x0000FFFFu, "quotient 0xFFFF, remainder 0");
}

static void test_divu_sets_n_from_quotient_bit_15_not_register_bit_31(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_sets_n_from_quotient_bit_15_not_register_bit_31\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 0x00008000u; /* dividend 32768 */
    cpu.d[2] = 1u; /* quotient == 0x8000: bit 15 of the QUOTIENT is set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00008000u, "quotient 0x8000 (bit 15 set), remainder 0 - the packed register's own bit 31 is 0 (remainder occupies the high word)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "*** N is set from the quotient's OWN bit 15, not the packed 32-bit register's own bit 31");
}

static void test_divu_zero_quotient_sets_z(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_zero_quotient_sets_z\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 3u;
    cpu.d[2] = 10u; /* 3 / 10 == 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0u, "quotient is 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
}

static void test_divu_c_always_cleared(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_c_always_cleared\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 10u;
    cpu.d[2] = 3u;
    cpu.sr = AM_CPU_SR_C;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared on a successful division");
}

static void test_divu_x_never_affected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_divu_x_never_affected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, divu_w_opcode(1u, 2u));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 10u;
    cpu.d[2] = 3u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set - DIVU never touches it");
}

static void test_divu_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, divu_w_opcode(3u, 1u));
    cpu.pc = 0x00000090u;
    poison_registers(&cpu);
    cpu.d[1] = 3u; /* source: low word only */
    cpu.d[3] = 10u; /* destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x00010003u, "D3 (destination) becomes 10/3: quotient 3, remainder 1");
    CHECK(cpu.d[1] == 3u, "D1 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[2] == 0xDEAD0002u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u, "A0 is unchanged");
}

static void test_divu_does_not_misdecode_or_or_divs(void)
{
    printf("test_divu_does_not_misdecode_or_or_divs\n");
    CHECK((AM_CPU_OPCODE_OR_L_DN_DN_MATCH & AM_CPU_OPCODE_DIVU_W_MASK) != AM_CPU_OPCODE_DIVU_W_MATCH,
          "OR.L Dn,Dn's own opcode does not collide with DIVU.W");
    CHECK(AM_CPU_OPCODE_DIVU_W_MATCH != AM_CPU_OPCODE_DIVS_W_MATCH,
          "DIVU.W's own opcode is distinct from DIVS.W's own");
}

/* ---------------------------------------------------------------- */
/* DIVU.W - the remaining ten `<ea>` source addressing forms (R0305) */
/* ---------------------------------------------------------------- */

static void test_divu_ai_reads_word_from_memory_and_divides(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_ai_reads_word_from_memory_and_divides\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, divu_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 7u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (A0),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_divu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_divu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, divu_w_ai_opcode(1u, 0u));
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_divu_ai_zero_divisor_from_memory_still_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_ai_zero_divisor_from_memory_still_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, divu_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 0u); /* divisor read from memory is zero */
    am_memory_write32(&memory, 5u * 4u, 0x00000360u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;
    cpu.ssp = 0x00000380u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000360u, "*** pc is loaded from vector 5's own handler address, even for a memory-sourced divisor");
}

static void test_divu_pi_postincrements_and_divides(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_pi_postincrements_and_divides\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, divu_w_pi_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 7u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.a[0] == 0x00000302u, "A0 postincremented by 2 (word width)");
    CHECK(cpu.pc == 0x00000232u, "pc advances by exactly 2 - Postincrement has no extension word");
}

static void test_divu_pd_predecrements_and_divides(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_pd_predecrements_and_divides\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, divu_w_pd_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 7u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000302u;
    cpu.d[1] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.a[0] == 0x00000300u, "A0 predecremented by 2 (word width) before the access");
    CHECK(cpu.pc == 0x00000242u, "pc advances by exactly 2 - Predecrement has no extension word");
}

static void test_divu_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, divu_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000252u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 7u);
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (d16,A0),D1 returns AM_OK: A0+16 holds the divisor word");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000254u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_divu_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_divu_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000260u, divu_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000262u, ext_word);
    am_memory_write16(&memory, 0x00000314u, 7u);
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (d8,A0,D2),D1 returns AM_OK: A0+D2+4 == 0x314 holds the divisor word");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000264u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_divu_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, divu_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000272u, 0x0320u);
    am_memory_write16(&memory, 0x00000320u, 7u);
    cpu.pc = 0x00000270u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (xxx).W,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000274u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_divu_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, divu_w_al_opcode(1u));
    am_memory_write32(&memory, 0x00000282u, 0x00000330u);
    am_memory_write16(&memory, 0x00000330u, 7u);
    cpu.pc = 0x00000280u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (xxx).L,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000286u, "pc advances by 6: opcode word + four address bytes");
}

static void test_divu_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, divu_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000292u, 0x0010u); /* base = pc+2 = 0x292; +16 = 0x2A2 */
    am_memory_write16(&memory, 0x000002A2u, 7u);
    cpu.pc = 0x00000290u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (d16,PC),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000294u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_divu_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_divu_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000002B0u, divu_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000002B2u, ext_word); /* base = pc+2 = 0x2B2; +D2+4 */
    am_memory_write16(&memory, 0x000002C6u, 7u); /* 0x2B2 + 0x10 + 4 == 0x2C6 */
    cpu.pc = 0x000002B0u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W (d8,PC,D2),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x000002B4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_divu_imm_reads_the_divisor_directly_from_the_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divu_imm_reads_the_divisor_directly_from_the_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, divu_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000002C2u, 7u);
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W #7,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x000002C4u, "pc advances by 4: opcode word + one immediate extension word");
}

static void test_divu_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_divu_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x000000A0u, divu_w_opcode(1u, 2u));
    am_memory_write16(&memory2, 0x000000A0u, divu_w_opcode(1u, 2u));
    cpu1.pc = cpu2.pc = 0x000000A0u;
    cpu1.d[1] = cpu2.d[1] = 100u;
    cpu1.d[2] = cpu2.d[2] = 7u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* DIVS.W Dy,Dx                                                      */
/* ---------------------------------------------------------------- */

static void test_divs_basic_positive_operands(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_basic_positive_operands\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 100u;
    cpu.d[2] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W D2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2, same as DIVU for positive operands");
}

static void test_divs_treats_divisor_as_signed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_treats_divisor_as_signed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 100u;
    cpu.d[2] = 0xFFF9u; /* -7 signed */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0002FFF2u, "*** 100 / -7 == quotient -14 (0xFFF2), remainder 2 (dividend's own sign) - DIVS DOES treat the divisor as negative, unlike DIVU");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the quotient is negative");
}

static void test_divs_two_negative_operands_produce_a_positive_quotient(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_two_negative_operands_produce_a_positive_quotient\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = (uint32_t)(int32_t)(-100);
    cpu.d[2] = 0xFFF9u; /* -7 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFE000Eu, "-100 / -7 == quotient 14 (0x000E), remainder -2 (0xFFFE, dividend's own sign)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear: the quotient is positive");
}

static void test_divs_zero_divisor_traps_to_vector_5(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_zero_divisor_traps_to_vector_5\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, divs_w_opcode(1u, 2u));
    am_memory_write32(&memory, 5u * 4u, 0x00000360u);
    cpu.pc = 0x00000210u;
    cpu.d[1] = 100u;
    cpu.d[2] = 0u;
    cpu.ssp = 0x00000380u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000360u, "pc is loaded from vector 5's own handler address");
    CHECK(cpu.d[1] == 100u, "D1 (the dividend) is completely unchanged");
}

static void test_divs_quotient_overflow_leaves_dx_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_quotient_overflow_leaves_dx_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 1000000u; /* dividend so large that quotient/1 cannot fit in a signed 16-bit range */
    cpu.d[2] = 1u;
    cpu.sr = AM_CPU_SR_Z; /* poisoned: must NOT be touched by the overflow path */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W D2,D1 (overflow) still returns AM_OK - overflow aborts, it does not trap");
    CHECK(cpu.d[1] == 1000000u, "*** D1 is COMPLETELY UNCHANGED on quotient overflow");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the true quotient does not fit in a signed 16-bit range");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** Z is left completely UNTOUCHED on overflow (still reflects the poisoned pre-existing value)");
}

static void test_divs_most_negative_dividend_by_minus_one_is_a_guaranteed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_most_negative_dividend_by_minus_one_is_a_guaranteed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 0x80000000u; /* the 32-bit dividend's own most-negative value */
    cpu.d[2] = 0xFFFFu; /* -1 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** INT32_MIN / -1 is detected via a bit-pattern comparison and treated as overflow WITHOUT invoking C-level undefined behavior");
    CHECK(cpu.d[1] == 0x80000000u, "D1 is completely unchanged");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
}

static void test_divs_max_valid_quotient_does_not_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_max_valid_quotient_does_not_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x00000110u;
    cpu.d[1] = 32767u; /* dividend: the widest legal positive signed 16-bit quotient */
    cpu.d[2] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** quotient == 32767 is the widest positive quotient that still fits - V stays clear at this exact boundary");
    CHECK((cpu.d[1] & 0x0000FFFFu) == 32767u, "quotient 32767");
}

static void test_divs_min_valid_quotient_does_not_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_min_valid_quotient_does_not_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x00000120u;
    cpu.d[1] = (uint32_t)(int32_t)(-32768); /* dividend: the widest legal negative signed 16-bit quotient */
    cpu.d[2] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** quotient == -32768 is the widest negative quotient that still fits - V stays clear at this exact boundary");
    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "quotient -32768 (0x8000)");
}

static void test_divs_x_never_affected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_divs_x_never_affected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, divs_w_opcode(1u, 2u));
    cpu.pc = 0x00000130u;
    cpu.d[1] = 10u;
    cpu.d[2] = 3u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set - DIVS never touches it");
}

/* ---------------------------------------------------------------- */
/* DIVS.W - the remaining ten `<ea>` source addressing forms (R0305) */
/* ---------------------------------------------------------------- */

static void test_divs_ai_reads_word_from_memory_and_treats_it_as_signed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_ai_reads_word_from_memory_and_treats_it_as_signed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, divs_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 0xFFF9u); /* -7 signed */
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (A0),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002FFF2u, "*** 100 / -7 (read from memory) == quotient -14 (0xFFF2), remainder 2 - DIVS.W (A0),D1 DOES treat the memory word as negative");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_divs_pi_postincrements_and_divides(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_pi_postincrements_and_divides\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, divs_w_pi_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 7u);
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.a[0] == 0x00000302u, "A0 postincremented by 2 (word width)");
    CHECK(cpu.pc == 0x00000212u, "pc advances by exactly 2 - Postincrement has no extension word");
}

static void test_divs_pd_predecrements_and_divides(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_pd_predecrements_and_divides\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, divs_w_pd_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 7u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000302u;
    cpu.d[1] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.a[0] == 0x00000300u, "A0 predecremented by 2 (word width) before the access");
    CHECK(cpu.pc == 0x00000222u, "pc advances by exactly 2 - Predecrement has no extension word");
}

static void test_divs_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, divs_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000232u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 7u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (d16,A0),D1 returns AM_OK: A0+16 holds the divisor word");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000234u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_divs_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_divs_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000240u, divs_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000242u, ext_word);
    am_memory_write16(&memory, 0x00000314u, 7u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (d8,A0,D2),D1 returns AM_OK: A0+D2+4 == 0x314 holds the divisor word");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000244u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_divs_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, divs_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000252u, 0x0320u);
    am_memory_write16(&memory, 0x00000320u, 7u);
    cpu.pc = 0x00000250u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (xxx).W,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000254u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_divs_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, divs_w_al_opcode(1u));
    am_memory_write32(&memory, 0x00000262u, 0x00000330u);
    am_memory_write16(&memory, 0x00000330u, 7u);
    cpu.pc = 0x00000260u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (xxx).L,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000266u, "pc advances by 6: opcode word + four address bytes");
}

static void test_divs_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, divs_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000292u, 0x0010u); /* base = pc+2 = 0x292; +16 = 0x2A2 */
    am_memory_write16(&memory, 0x000002A2u, 7u);
    cpu.pc = 0x00000290u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (d16,PC),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x00000294u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_divs_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_divs_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000002B0u, divs_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000002B2u, ext_word); /* base = pc+2 = 0x2B2; +D2+4 */
    am_memory_write16(&memory, 0x000002C6u, 7u); /* 0x2B2 + 0x10 + 4 == 0x2C6 */
    cpu.pc = 0x000002B0u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W (d8,PC,D2),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002000Eu, "100 / 7 == quotient 14, remainder 2");
    CHECK(cpu.pc == 0x000002B4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_divs_imm_reads_the_divisor_directly_from_the_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_divs_imm_reads_the_divisor_directly_from_the_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, divs_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000002C2u, 0xFFF9u); /* -7 signed */
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVS.W #-7,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0x0002FFF2u, "100 / -7 == quotient -14 (0xFFF2), remainder 2");
    CHECK(cpu.pc == 0x000002C4u, "pc advances by 4: opcode word + one immediate extension word");
}

/* ---------------------------------------------------------------- */
/* Misdecode regression across all twenty new memory-form rows       */
/* ---------------------------------------------------------------- */

static void test_divu_divs_memory_forms_do_not_misdecode_each_other_or_or(void)
{
    printf("test_divu_divs_memory_forms_do_not_misdecode_each_other_or_or\n");
    CHECK(AM_CPU_OPCODE_DIVU_W_AI_MATCH != AM_CPU_OPCODE_DIVS_W_AI_MATCH,
          "DIVU.W (An),Dn's own opcode is distinct from DIVS.W's own");
    CHECK(AM_CPU_OPCODE_DIVU_W_IMM_MATCH != AM_CPU_OPCODE_DIVS_W_IMM_MATCH,
          "DIVU.W #imm,Dn's own opcode is distinct from DIVS.W's own");
    CHECK((AM_CPU_OPCODE_OR_L_DN_DN_MATCH & AM_CPU_OPCODE_DIVU_W_AI_MASK) != AM_CPU_OPCODE_DIVU_W_AI_MATCH,
          "OR.L Dn,Dn's own opcode does not collide with DIVU.W (An),Dn");
    CHECK((AM_CPU_OPCODE_OR_L_DN_DN_MATCH & AM_CPU_OPCODE_DIVS_W_AI_MASK) != AM_CPU_OPCODE_DIVS_W_AI_MATCH,
          "OR.L Dn,Dn's own opcode does not collide with DIVS.W (An),Dn");
}

static void test_divs_does_not_misdecode_divu(void)
{
    printf("test_divs_does_not_misdecode_divu\n");
    CHECK((AM_CPU_OPCODE_DIVU_W_MATCH & AM_CPU_OPCODE_DIVS_W_MASK) != AM_CPU_OPCODE_DIVS_W_MATCH,
          "DIVU.W's own opcode does not satisfy DIVS.W's own mask/match pair");
}

static void test_divs_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_divs_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000140u, divs_w_opcode(1u, 2u));
    am_memory_write16(&memory2, 0x00000140u, divs_w_opcode(1u, 2u));
    cpu1.pc = cpu2.pc = 0x00000140u;
    cpu1.d[1] = cpu2.d[1] = 0xFFFFFF9Cu; /* -100 */
    cpu1.d[2] = cpu2.d[2] = 7u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

int main(void)
{
    printf("=== Aminds CPU DIVU.W/DIVS.W Dy,Dx and <ea>,Dx verification (R0304/R0305) ===\n");

    test_divu_basic();
    test_divu_treats_divisor_as_unsigned();
    test_divu_zero_divisor_traps_to_vector_5();
    test_divu_quotient_overflow_leaves_dx_completely_unchanged();
    test_divu_max_valid_quotient_does_not_overflow();
    test_divu_sets_n_from_quotient_bit_15_not_register_bit_31();
    test_divu_zero_quotient_sets_z();
    test_divu_c_always_cleared();
    test_divu_x_never_affected();
    test_divu_targets_correct_registers_only();
    test_divu_does_not_misdecode_or_or_divs();
    test_divu_is_deterministic_across_instances();

    test_divs_basic_positive_operands();
    test_divs_treats_divisor_as_signed();
    test_divs_two_negative_operands_produce_a_positive_quotient();
    test_divs_zero_divisor_traps_to_vector_5();
    test_divs_quotient_overflow_leaves_dx_completely_unchanged();
    test_divs_most_negative_dividend_by_minus_one_is_a_guaranteed_overflow();
    test_divs_max_valid_quotient_does_not_overflow();
    test_divs_min_valid_quotient_does_not_overflow();
    test_divs_x_never_affected();
    test_divs_does_not_misdecode_divu();
    test_divs_is_deterministic_across_instances();

    test_divu_ai_reads_word_from_memory_and_divides();
    test_divu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_divu_ai_zero_divisor_from_memory_still_traps();
    test_divu_pi_postincrements_and_divides();
    test_divu_pd_predecrements_and_divides();
    test_divu_di_uses_an_plus_displacement();
    test_divu_ix_uses_an_plus_index_plus_disp8();
    test_divu_aw_uses_sign_extended_absolute_address();
    test_divu_al_uses_full_32_bit_absolute_address();
    test_divu_pcdi_uses_extension_word_address_as_base();
    test_divu_pcix_uses_extension_word_address_as_base();
    test_divu_imm_reads_the_divisor_directly_from_the_extension_word();

    test_divs_ai_reads_word_from_memory_and_treats_it_as_signed();
    test_divs_pi_postincrements_and_divides();
    test_divs_pd_predecrements_and_divides();
    test_divs_di_uses_an_plus_displacement();
    test_divs_ix_uses_an_plus_index_plus_disp8();
    test_divs_aw_uses_sign_extended_absolute_address();
    test_divs_al_uses_full_32_bit_absolute_address();
    test_divs_pcdi_uses_extension_word_address_as_base();
    test_divs_pcix_uses_extension_word_address_as_base();
    test_divs_imm_reads_the_divisor_directly_from_the_extension_word();

    test_divu_divs_memory_forms_do_not_misdecode_each_other_or_or();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
