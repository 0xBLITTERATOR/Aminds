/*
 * test_cpu_tas.c
 *
 * Host-Side Automated Validation for R0295 - CPU TAS, Dn AND all
 * seven data-alterable memory forms. Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_nbcd.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * TAS tests the operand's own ORIGINAL (pre-modification) value for
 * N/Z - the plain non-sticky set_nz_flags, matching TST's own
 * convention, not NEGX's own extend-family sticky-Z rule - then
 * unconditionally sets bit 7 and writes the result back. V/C are
 * unconditionally cleared; X is left completely unaffected.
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

static uint16_t tas_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_TAS_MATCH | reg); }
static uint16_t tas_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_TAS_AI_MATCH | reg); }
static uint16_t tas_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_TAS_PI_MATCH | reg); }
static uint16_t tas_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_TAS_PD_MATCH | reg); }
static uint16_t tas_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_TAS_DI_MATCH | reg); }
static uint16_t tas_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_TAS_IX_MATCH | reg); }
static uint16_t tas_aw_opcode(void) { return AM_CPU_OPCODE_TAS_AW_MATCH; }
static uint16_t tas_al_opcode(void) { return AM_CPU_OPCODE_TAS_AL_MATCH; }

/* ---------------------------------------------------------------- */
/* TAS Dn                                                             */
/* ---------------------------------------------------------------- */

static void test_tas_basic_sets_bit_7(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tas_basic_sets_bit_7\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, tas_opcode(3));
    cpu.pc = 0x00000010u;
    cpu.d[3] = 0x05u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TAS D3 returns AM_OK");
    CHECK((cpu.d[3] & 0xFFu) == 0x85u, "bit 7 is unconditionally set on top of the original value");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_tas_flags_reflect_original_value_not_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tas_flags_reflect_original_value_not_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, tas_opcode(3));
    cpu.pc = 0x00000020u;
    cpu.d[3] = 0x05u; /* positive, nonzero - N/Z must reflect THIS, not the post-OR 0x85 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) == 0u,
          "*** N reflects the ORIGINAL value's own sign bit (0x05, positive), NOT the "
          "post-modification 0x85 (which would be negative) - the load-bearing TAS-specific check");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear: the original value was nonzero");
}

static void test_tas_zero_operand_sets_z_and_still_sets_bit_7(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tas_zero_operand_sets_z_and_still_sets_bit_7\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, tas_opcode(3));
    cpu.pc = 0x00000030u;
    cpu.d[3] = 0x00u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 0x80u, "0x00 | 0x80 == 0x80: bit 7 is set even for a zero operand");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: the ORIGINAL value (0x00) was zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear: the ORIGINAL value's own sign bit was 0");
}

static void test_tas_already_negative_operand_sets_n(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tas_already_negative_operand_sets_n\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, tas_opcode(3));
    cpu.pc = 0x00000040u;
    cpu.d[3] = 0x81u; /* already has bit 7 set */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 0x81u, "0x81 | 0x80 == 0x81: idempotent when bit 7 is already set");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the ORIGINAL value's own sign bit was already 1");
}

static void test_tas_v_and_c_unconditionally_cleared(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tas_v_and_c_unconditionally_cleared\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, tas_opcode(3));
    cpu.pc = 0x00000050u;
    cpu.d[3] = 0x05u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_tas_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_tas_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, tas_opcode(3));
    cpu.pc = 0x00000060u;
    cpu.d[3] = 0x05u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_tas_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_tas_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, tas_opcode(3));
    cpu.pc = 0x00000070u;
    cpu.d[3] = 0x05u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_tas_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tas_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, tas_opcode(2));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[2] & 0xFFu) == (0x02u | 0x80u), "D2's own low byte gets bit 7 set");
    CHECK((cpu.d[2] & 0xFFFFFF00u) == 0xDEAD0000u, "the upper 24 bits of D2 are preserved unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_tas_does_not_misdecode_tst_or_illegal(void)
{
    printf("test_tas_does_not_misdecode_tst_or_illegal\n");
    CHECK((AM_CPU_OPCODE_TST_B_MATCH & AM_CPU_OPCODE_TAS_MASK) != AM_CPU_OPCODE_TAS_MATCH,
          "TST.B Dn's own opcode (size=00, not the repurposed size=11) does not collide with TAS");
    CHECK((AM_CPU_OPCODE_ILLEGAL_MATCH & AM_CPU_OPCODE_TAS_AL_MASK) != AM_CPU_OPCODE_TAS_AL_MATCH,
          "*** the load-bearing check: ILLEGAL's own opcode (0x4AFC) does not collide with TAS's "
          "own highest slot, (xxx).L (0x4AF9)");
}

static void test_tas_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_tas_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000090u, tas_opcode(4));
    am_memory_write16(&memory2, 0x00000090u, tas_opcode(4));
    cpu1.pc = cpu2.pc = 0x00000090u;
    cpu1.d[4] = cpu2.d[4] = 0x42u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* TAS (An) / (An)+ / -(An) / (d16,An) / (d8,An,Xn) / (xxx).W /      */
/* (xxx).L                                                            */
/* ---------------------------------------------------------------- */

static void test_tas_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_tas_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, tas_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x05u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TAS (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0x85u, "0x05 | 0x80 == 0x85 written back through memory");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N reflects the ORIGINAL memory value (0x05, positive)");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_tas_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_tas_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, tas_ai_opcode(0u));
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails before any write is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_tas_pi_sets_bit_7_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_tas_pi_sets_bit_7_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, tas_pi_opcode(1u));
    am_memory_write8(&memory, 0x00000200u, 0x05u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000200u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &after);
    CHECK(after == 0x85u, "0x85 written back");
    CHECK(cpu.a[1] == 0x00000201u, "A1 postincremented by 1 (byte width)");
}

static void test_tas_pd_predecrements_and_sets_bit_7(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_tas_pd_predecrements_and_sets_bit_7\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, tas_pd_opcode(1u));
    am_memory_write8(&memory, 0x00000200u, 0x05u);
    cpu.pc = 0x000001A0u;
    cpu.a[1] = 0x00000201u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &after);
    CHECK(after == 0x85u, "0x85 written back at the predecremented address");
    CHECK(cpu.a[1] == 0x00000200u, "A1 predecremented by 1 (byte width) before the access");
}

static void test_tas_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_tas_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, tas_di_opcode(2u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write8(&memory, 0x00000210u, 0x05u);
    cpu.pc = 0x000001B0u;
    cpu.a[2] = 0x00000200u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000210u, &after);
    CHECK(after == 0x85u, "0x85 written back at A2+16");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_tas_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;
    uint16_t ext_word;

    printf("test_tas_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (3u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000001C0u, tas_ix_opcode(2u));
    am_memory_write16(&memory, 0x000001C2u, ext_word);
    am_memory_write8(&memory, 0x00000214u, 0x05u);
    cpu.pc = 0x000001C0u;
    cpu.a[2] = 0x00000200u;
    cpu.d[3] = 0x00000010u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000214u, &after);
    CHECK(after == 0x85u, "0x85 written back at A2+D3+4 == 0x214");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_tas_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_tas_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, tas_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0220u);
    am_memory_write8(&memory, 0x00000220u, 0x05u);
    cpu.pc = 0x000001D0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000220u, &after);
    CHECK(after == 0x85u, "0x85 written back at the absolute .W address");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_tas_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_tas_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, tas_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000230u);
    am_memory_write8(&memory, 0x00000230u, 0x05u);
    cpu.pc = 0x000001E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000230u, &after);
    CHECK(after == 0x85u, "0x85 written back at the full 32-bit absolute address");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by 6: opcode word + four address bytes");
}

int main(void)
{
    printf("=== Aminds CPU Program Control - TAS, Dn and all seven "
           "data-alterable memory forms verification (R0295) ===\n");

    test_tas_basic_sets_bit_7();
    test_tas_flags_reflect_original_value_not_result();
    test_tas_zero_operand_sets_z_and_still_sets_bit_7();
    test_tas_already_negative_operand_sets_n();
    test_tas_v_and_c_unconditionally_cleared();
    test_tas_leaves_x_unaffected_when_set();
    test_tas_leaves_x_unaffected_when_clear();
    test_tas_targets_correct_register_only();
    test_tas_does_not_misdecode_tst_or_illegal();
    test_tas_is_deterministic_across_instances();

    test_tas_ai_basic();
    test_tas_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_tas_pi_sets_bit_7_and_postincrements();
    test_tas_pd_predecrements_and_sets_bit_7();
    test_tas_di_uses_an_plus_displacement();
    test_tas_ix_uses_an_plus_index_plus_disp8();
    test_tas_aw_uses_sign_extended_absolute_address();
    test_tas_al_uses_full_32_bit_absolute_address();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
