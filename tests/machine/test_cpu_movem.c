/*
 * test_cpu_movem.c
 *
 * Host-Side Automated Validation for R0306 - CPU MOVEM.W <ea>,
 * register-list (memory-to-register / read direction only, word
 * size only). Same tiny dependency-free [PASS]/[FAIL] style as
 * every other test file in this project.
 *
 * The FIRST instruction in this codebase's own history that
 * transfers a VARIABLE NUMBER of registers (0 to 16) in a single
 * execution, selected by a 16-bit register-list mask read as its own
 * first extension word. Also the first instruction whose own
 * addressing-mode extension word sits at pc+4 rather than pc+2 (the
 * register-list word occupies pc+2 ahead of it), and the first with
 * a deliberately-disclosed NON-atomic failure policy: registers
 * already transferred before a mid-loop Memory read failure remain
 * transferred, matching real MC68000 hardware's own non-atomic
 * per-register behavior.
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

static uint16_t movem_w_er_ai_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH   | an); }
static uint16_t movem_w_er_pi_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH   | an); }
static uint16_t movem_w_er_di_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH   | an); }
static uint16_t movem_w_er_ix_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH   | an); }
static uint16_t movem_w_er_aw_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH); }
static uint16_t movem_w_er_al_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH); }
static uint16_t movem_w_er_pcdi_opcode(void)        { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH); }
static uint16_t movem_w_er_pcix_opcode(void)        { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH); }

/* ---------------------------------------------------------------- */
/* Core mechanism: register-list decode, sign-extension, bit order   */
/* ---------------------------------------------------------------- */

static void test_movem_ai_transfers_selected_registers_in_ascending_bit_order(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_ai_transfers_selected_registers_in_ascending_bit_order\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 2) | (1u << 9)); /* D0, D2, A1 */
    am_memory_write16(&memory, 0x00000010u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000012u, reglist);
    am_memory_write16(&memory, 0x00000100u, 0x1111u); /* D0's own word, read first (lowest ea) */
    am_memory_write16(&memory, 0x00000102u, 0x2222u); /* D2's own word, read second */
    am_memory_write16(&memory, 0x00000104u, 0x3333u); /* A1's own word, read third */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (A0),D0/D2/A1 returns AM_OK");
    CHECK(cpu.d[0] == 0x00001111u, "D0 (bit 0) receives the first word read");
    CHECK(cpu.d[2] == 0x00002222u, "D2 (bit 2) receives the second word read");
    CHECK(cpu.a[1] == 0x00003333u, "*** A1 (bit 9) receives the third word - the register-list bit order is D0..D7 then A0..A7, verified directly");
    CHECK(cpu.pc == 0x00000014u, "pc advances by 4: opcode word + register-list extension word");
    CHECK(cpu.a[0] == 0x00000100u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_movem_ai_sign_extends_each_word_to_32_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_ai_sign_extends_each_word_to_32_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0); /* D0 only */
    am_memory_write16(&memory, 0x00000020u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000022u, reglist);
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 as a 16-bit word */
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFFFFFFFFu, "*** 0xFFFF is sign-extended to the FULL 32-bit register (0xFFFFFFFF), not zero-extended");
}

static void test_movem_ai_empty_register_list_is_a_genuine_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movem_ai_empty_register_list_is_a_genuine_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000032u, 0u); /* empty register list */
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000100u;
    poison_registers(&cpu);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (A0),<empty> returns AM_OK");
    CHECK(cpu.d[0] == 0xDEAD0000u, "*** an empty register list transfers nothing - every register stays exactly as poisoned");
    CHECK(cpu.a[1] == (0xBEEF0000u + 1u), "A1 is also unaffected");
}

static void test_movem_never_touches_ccr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t before_sr;

    printf("test_movem_never_touches_ccr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000040u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000042u, reglist);
    am_memory_write16(&memory, 0x00000100u, 0x0000u); /* a zero value, which would set Z if MOVEM computed flags */
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000100u;
    cpu.sr = 0x001Fu; /* every CCR bit poisoned set */
    before_sr = cpu.sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == before_sr, "*** sr is completely untouched, even loading a zero value - MOVEM never computes flags");
}

/* ---------------------------------------------------------------- */
/* Disclosed non-atomic failure policy                               */
/* ---------------------------------------------------------------- */

static void test_movem_ai_register_list_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_movem_ai_register_list_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, movem_w_er_ai_opcode(0u)); /* register-list word would be at 0x400: invalid */
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000100u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the register-list word read fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_movem_ai_mid_loop_failure_leaves_earlier_registers_transferred(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_ai_mid_loop_failure_leaves_earlier_registers_transferred\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 1)); /* D0 then D1 */
    am_memory_write16(&memory, 0x00000050u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000052u, reglist);
    am_memory_write16(&memory, 0x000003FEu, 0x4444u); /* D0's own word: last valid word before the boundary */
    /* D1's own word would be read at 0x3FE+2 == 0x400, exactly the invalid boundary */
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x000003FEu;

memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the second register's own read fails (its word would sit at the 0x400 boundary)");
    CHECK(cpu.d[0] == 0x00004444u, "*** D0 (transferred BEFORE the failure) remains loaded - the deliberately non-atomic, historically-accurate policy");
    CHECK(cpu.pc == 0x00000050u, "*** pc is NOT advanced - pc is only ever committed on full success, unlike the per-register transfers");
    CHECK(cpu.a[0] == 0x000003FEu, "A0 itself is unchanged (AI addressing has no side effect regardless of outcome)");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* Postincrement: An updated only after full success                 */
/* ---------------------------------------------------------------- */

static void test_movem_pi_postincrements_by_two_per_transferred_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_pi_postincrements_by_two_per_transferred_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 1) | (1u << 2)); /* D0, D1, D2: three registers */
    am_memory_write16(&memory, 0x00000060u, movem_w_er_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000062u, reglist);
    am_memory_write16(&memory, 0x00000100u, 1u);
    am_memory_write16(&memory, 0x00000102u, 2u);
    am_memory_write16(&memory, 0x00000104u, 3u);
    cpu.pc = 0x00000060u;
    cpu.a[0] = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u && cpu.d[1] == 2u && cpu.d[2] == 3u, "all three registers correctly transferred");
    CHECK(cpu.a[0] == 0x00000106u, "*** A0 postincremented by exactly 2 PER TRANSFERRED REGISTER (3 * 2 = 6), not a fixed amount");
    CHECK(cpu.pc == 0x00000064u, "pc advances by exactly 4 - Postincrement has no ea-specific extension word");
}

static void test_movem_pi_an_update_committed_only_after_full_success(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_pi_an_update_committed_only_after_full_success\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 1));
    am_memory_write16(&memory, 0x00000070u, movem_w_er_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000072u, reglist);
    am_memory_write16(&memory, 0x000003FEu, 0x5555u);
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x000003FEu; /* second register's own word lands on the invalid boundary */

memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the second register's own read fails");
    CHECK(cpu.d[0] == 0x00005555u, "D0 (transferred before the failure) remains loaded");
    CHECK(cpu.a[0] == 0x000003FEu, "*** A0 is NOT postincremented at all on failure - the postincrement commits only after the ENTIRE transfer succeeds");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* The remaining six addressing forms: one basic correctness test    */
/* each, confirming address computation and pc advancement           */
/* ---------------------------------------------------------------- */

static void test_movem_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000080u, movem_w_er_di_opcode(0u));
    am_memory_write16(&memory, 0x00000082u, reglist);
    am_memory_write16(&memory, 0x00000084u, 0x0010u); /* displacement extension word, at pc+4 */
    am_memory_write16(&memory, 0x00000110u, 7u);
    cpu.pc = 0x00000080u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (d16,A0),D0 returns AM_OK: A0+16 holds D0's own word");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at A0+16");
    CHECK(cpu.pc == 0x00000086u, "pc advances by 6: opcode word + register-list word + one displacement extension word");
}

static void test_movem_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t ext_word;

    printf("test_movem_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000090u, movem_w_er_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000092u, reglist);
    am_memory_write16(&memory, 0x00000094u, ext_word); /* brief extension word, at pc+4 */
    am_memory_write16(&memory, 0x00000114u, 7u);
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (d8,A0,D2),D0 returns AM_OK: A0+D2+4 == 0x114 holds D0's own word");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at A0+D2+4");
    CHECK(cpu.pc == 0x00000096u, "pc advances by 6: opcode word + register-list word + one brief extension word");
}

static void test_movem_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x000000A0u, movem_w_er_aw_opcode());
    am_memory_write16(&memory, 0x000000A2u, reglist);
    am_memory_write16(&memory, 0x000000A4u, 0x0120u); /* absolute address extension word, at pc+4 */
    am_memory_write16(&memory, 0x00000120u, 7u);
    cpu.pc = 0x000000A0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (xxx).W,D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the absolute address");
    CHECK(cpu.pc == 0x000000A6u, "pc advances by 6: opcode word + register-list word + one absolute-address extension word");
}

static void test_movem_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x000000B0u, movem_w_er_al_opcode());
    am_memory_write16(&memory, 0x000000B2u, reglist);
    am_memory_write32(&memory, 0x000000B4u, 0x00000130u); /* full 32-bit address, at pc+4 */
    am_memory_write16(&memory, 0x00000130u, 7u);
    cpu.pc = 0x000000B0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (xxx).L,D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the absolute address");
    CHECK(cpu.pc == 0x000000B8u, "pc advances by 8: opcode word + register-list word + four address bytes");
}

static void test_movem_pcdi_uses_the_displacement_words_own_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_pcdi_uses_the_displacement_words_own_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x000000C0u, movem_w_er_pcdi_opcode());
    am_memory_write16(&memory, 0x000000C2u, reglist);
    am_memory_write16(&memory, 0x000000C4u, 0x0010u); /* base = pc+4 = 0xC4; +16 = 0xD4 */
    am_memory_write16(&memory, 0x000000D4u, 7u);
    cpu.pc = 0x000000C0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** MOVEM.W (d16,PC),D0 returns AM_OK - the PC-relative base is pc+4 (the displacement word's own address), NOT pc+2 (the register-list word's own address)");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the correctly-computed address");
    CHECK(cpu.pc == 0x000000C6u, "pc advances by 6: opcode word + register-list word + one displacement extension word");
}

static void test_movem_pcix_uses_the_brief_extension_words_own_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t ext_word;

    printf("test_movem_pcix_uses_the_brief_extension_words_own_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000000D0u, movem_w_er_pcix_opcode());
    am_memory_write16(&memory, 0x000000D2u, reglist);
    am_memory_write16(&memory, 0x000000D4u, ext_word); /* base = pc+4 = 0xD4; +D2+4 */
    am_memory_write16(&memory, 0x000000E8u, 7u); /* 0xD4 + 0x10 + 4 == 0xE8 */
    cpu.pc = 0x000000D0u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (d8,PC,D2),D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the correctly-computed address");
    CHECK(cpu.pc == 0x000000D6u, "pc advances by 6: opcode word + register-list word + one brief extension word");
}

/* ---------------------------------------------------------------- */
/* Misdecode regression and determinism                              */
/* ---------------------------------------------------------------- */

static void test_movem_does_not_misdecode_ext_w_or_pea(void)
{
    printf("test_movem_does_not_misdecode_ext_w_or_pea\n");
    CHECK((AM_CPU_OPCODE_EXT_W_MATCH & AM_CPU_OPCODE_MOVEM_W_ER_AI_MASK) != AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH,
          "*** EXT.W's own real opcode (0x4880, mode 000) does not collide with MOVEM.W's AI form (mode 010) - mode 000 is permanently EXT.W's own, confirmed before any MOVEM constant was written");
    CHECK((AM_CPU_OPCODE_PEA_AI_MATCH & AM_CPU_OPCODE_MOVEM_W_ER_AI_MASK) != AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH,
          "PEA (A0)'s own opcode does not collide with MOVEM.W (A0),register-list");
}

static void test_movem_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};
    uint16_t reglist;

    printf("test_movem_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    reglist = (uint16_t)((1u << 0) | (1u << 15));
    am_memory_write16(&memory1, 0x000000E0u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory2, 0x000000E0u, movem_w_er_ai_opcode(0u));
    am_memory_write16(&memory1, 0x000000E2u, reglist);
    am_memory_write16(&memory2, 0x000000E2u, reglist);
    am_memory_write16(&memory1, 0x00000100u, 0x1234u);
    am_memory_write16(&memory2, 0x00000100u, 0x1234u);
    am_memory_write16(&memory1, 0x00000102u, 0x5678u);
    am_memory_write16(&memory2, 0x00000102u, 0x5678u);
    cpu1.pc = cpu2.pc = 0x000000E0u;
    cpu1.a[0] = cpu2.a[0] = 0x00000100u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

int main(void)
{
    printf("=== Aminds CPU MOVEM.W <ea>,register-list verification (R0306) ===\n");

    test_movem_ai_transfers_selected_registers_in_ascending_bit_order();
    test_movem_ai_sign_extends_each_word_to_32_bits();
    test_movem_ai_empty_register_list_is_a_genuine_no_op();
    test_movem_never_touches_ccr();

    test_movem_ai_register_list_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_movem_ai_mid_loop_failure_leaves_earlier_registers_transferred();

    test_movem_pi_postincrements_by_two_per_transferred_register();
    test_movem_pi_an_update_committed_only_after_full_success();

    test_movem_di_uses_an_plus_displacement();
    test_movem_ix_uses_an_plus_index_plus_disp8();
    test_movem_aw_uses_sign_extended_absolute_address();
    test_movem_al_uses_full_32_bit_absolute_address();
    test_movem_pcdi_uses_the_displacement_words_own_address_as_base();
    test_movem_pcix_uses_the_brief_extension_words_own_address_as_base();

    test_movem_does_not_misdecode_ext_w_or_pea();
    test_movem_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
