/*
 * test_cpu_movem_long.c
 *
 * Host-Side Automated Validation for R0308 - CPU MOVEM.L, both
 * directions (extending R0306's/R0307's own already-proven word-size
 * mechanism to 32-bit transfers). Same tiny dependency-free
 * [PASS]/[FAIL] style as every other test file in this project.
 *
 * Proves the ONE genuinely distinct quirk this Release exists for:
 * predecrement's own long-size write is NOT a single 32-bit write -
 * it performs two separate 16-bit writes (low word first, at ea+2;
 * high word second, at ea), confirmed directly against Musashi's own
 * movem/re/pd handler and re-confirmed via a standalone debug program
 * before this test file was authored.
 */
#include "aminds/am_cpu.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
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

static uint16_t movem_l_er_ai_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH   | an); }
static uint16_t movem_l_er_pi_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH   | an); }
static uint16_t movem_l_er_di_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH   | an); }
static uint16_t movem_l_er_ix_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH   | an); }
static uint16_t movem_l_er_aw_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH); }
static uint16_t movem_l_er_al_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH); }
static uint16_t movem_l_er_pcdi_opcode(void)        { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH); }
static uint16_t movem_l_er_pcix_opcode(void)        { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH); }

static uint16_t movem_l_re_ai_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH   | an); }
static uint16_t movem_l_re_pd_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH   | an); }
static uint16_t movem_l_re_di_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH   | an); }
static uint16_t movem_l_re_ix_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH   | an); }
static uint16_t movem_l_re_aw_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH); }
static uint16_t movem_l_re_al_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH); }

/* ---------------------------------------------------------------- */
/* Read direction (ER): full coverage of AI, basic for the rest      */
/* ---------------------------------------------------------------- */

static void test_movem_l_er_ai_transfers_full_32_bit_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_l_er_ai_transfers_full_32_bit_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 9)); /* D0, A1 */
    am_memory_write16(&memory, 0x00000010u, movem_l_er_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000012u, reglist);
    am_memory_write32(&memory, 0x00000100u, 0x12345678u);
    am_memory_write32(&memory, 0x00000104u, 0x9ABCDEF0u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (A0),D0/A1 returns AM_OK");
    CHECK(cpu.d[0] == 0x12345678u, "*** D0 receives the FULL 32-bit value, no truncation or extension needed");
    CHECK(cpu.a[1] == 0x9ABCDEF0u, "A1 receives the second full 32-bit value, at ea+4");
    CHECK(cpu.pc == 0x00000014u, "pc advances by 4: opcode word + register-list extension word");
    CHECK(cpu.a[0] == 0x00000100u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_movem_l_er_pi_postincrements_by_four_per_transferred_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_l_er_pi_postincrements_by_four_per_transferred_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 1));
    am_memory_write16(&memory, 0x00000020u, movem_l_er_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000022u, reglist);
    am_memory_write32(&memory, 0x00000100u, 1u);
    am_memory_write32(&memory, 0x00000104u, 2u);
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u && cpu.d[1] == 2u, "both registers correctly transferred");
    CHECK(cpu.a[0] == 0x00000108u, "*** A0 postincremented by exactly 4 PER TRANSFERRED REGISTER (2 * 4 = 8)");
}

static void test_movem_l_er_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_l_er_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000030u, movem_l_er_di_opcode(0u));
    am_memory_write16(&memory, 0x00000032u, reglist);
    am_memory_write16(&memory, 0x00000034u, 0x0010u);
    am_memory_write32(&memory, 0x00000110u, 7u);
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (d16,A0),D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at A0+16");
    CHECK(cpu.pc == 0x00000036u, "pc advances by 6: opcode word + register-list word + one displacement extension word");
}

static void test_movem_l_er_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t ext_word;

    printf("test_movem_l_er_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000040u, movem_l_er_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000042u, reglist);
    am_memory_write16(&memory, 0x00000044u, ext_word);
    am_memory_write32(&memory, 0x00000114u, 7u);
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (d8,A0,D2),D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at A0+D2+4");
    CHECK(cpu.pc == 0x00000046u, "pc advances by 6: opcode word + register-list word + one brief extension word");
}

static void test_movem_l_er_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_l_er_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000050u, movem_l_er_aw_opcode());
    am_memory_write16(&memory, 0x00000052u, reglist);
    am_memory_write16(&memory, 0x00000054u, 0x0120u);
    am_memory_write32(&memory, 0x00000120u, 7u);
    cpu.pc = 0x00000050u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (xxx).W,D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the absolute address");
    CHECK(cpu.pc == 0x00000056u, "pc advances by 6: opcode word + register-list word + one absolute-address extension word");
}

static void test_movem_l_er_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_l_er_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000060u, movem_l_er_al_opcode());
    am_memory_write16(&memory, 0x00000062u, reglist);
    am_memory_write32(&memory, 0x00000064u, 0x00000130u);
    am_memory_write32(&memory, 0x00000130u, 7u);
    cpu.pc = 0x00000060u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (xxx).L,D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the absolute address");
    CHECK(cpu.pc == 0x00000068u, "pc advances by 8: opcode word + register-list word + four address bytes");
}

static void test_movem_l_er_pcdi_uses_the_displacement_words_own_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_l_er_pcdi_uses_the_displacement_words_own_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000070u, movem_l_er_pcdi_opcode());
    am_memory_write16(&memory, 0x00000072u, reglist);
    am_memory_write16(&memory, 0x00000074u, 0x0010u); /* base = pc+4 = 0x74; +16 = 0x84 */
    am_memory_write32(&memory, 0x00000084u, 7u);
    cpu.pc = 0x00000070u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (d16,PC),D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the correctly-computed address");
    CHECK(cpu.pc == 0x00000076u, "pc advances by 6: opcode word + register-list word + one displacement extension word");
}

static void test_movem_l_er_pcix_uses_the_brief_extension_words_own_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t ext_word;

    printf("test_movem_l_er_pcix_uses_the_brief_extension_words_own_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000080u, movem_l_er_pcix_opcode());
    am_memory_write16(&memory, 0x00000082u, reglist);
    am_memory_write16(&memory, 0x00000084u, ext_word); /* base = pc+4 = 0x84; +D2+4 */
    am_memory_write32(&memory, 0x00000098u, 7u); /* 0x84 + 0x10 + 4 == 0x98 */
    cpu.pc = 0x00000080u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (d8,PC,D2),D0 returns AM_OK");
    CHECK(cpu.d[0] == 7u, "D0 receives the value at the correctly-computed address");
    CHECK(cpu.pc == 0x00000086u, "pc advances by 6: opcode word + register-list word + one brief extension word");
}

/* ---------------------------------------------------------------- */
/* Write direction (RE): full coverage of AI, basic for DI/IX/AW/AL  */
/* ---------------------------------------------------------------- */

static void test_movem_l_re_ai_writes_full_32_bit_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint32_t w0, w1;

    printf("test_movem_l_re_ai_writes_full_32_bit_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 9));
    am_memory_write16(&memory, 0x00000090u, movem_l_re_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000092u, reglist);
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0x12345678u;
    cpu.a[1] = 0x9ABCDEF0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L D0/A1,(A0) returns AM_OK");
    am_memory_read32(&memory, 0x00000100u, &w0);
    am_memory_read32(&memory, 0x00000104u, &w1);
    CHECK(w0 == 0x12345678u, "*** D0's own FULL 32-bit value is written, no truncation");
    CHECK(w1 == 0x9ABCDEF0u, "A1's own full 32-bit value written second, at ea+4");
    CHECK(cpu.pc == 0x00000094u, "pc advances by 4");
    CHECK(cpu.a[0] == 0x00000100u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_movem_l_re_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint32_t w0;

    printf("test_movem_l_re_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x000000A0u, movem_l_re_di_opcode(0u));
    am_memory_write16(&memory, 0x000000A2u, reglist);
    am_memory_write16(&memory, 0x000000A4u, 0x0010u);
    cpu.pc = 0x000000A0u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L D0,(d16,A0) returns AM_OK");
    am_memory_read32(&memory, 0x00000110u, &w0);
    CHECK(w0 == 7u, "D0's own value written at A0+16");
    CHECK(cpu.pc == 0x000000A6u, "pc advances by 6");
}

static void test_movem_l_re_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t ext_word;
    uint32_t w0;

    printf("test_movem_l_re_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000000B0u, movem_l_re_ix_opcode(0u));
    am_memory_write16(&memory, 0x000000B2u, reglist);
    am_memory_write16(&memory, 0x000000B4u, ext_word);
    cpu.pc = 0x000000B0u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000010u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L D0,(d8,A0,D2) returns AM_OK");
    am_memory_read32(&memory, 0x00000114u, &w0);
    CHECK(w0 == 7u, "D0's own value written at A0+D2+4");
    CHECK(cpu.pc == 0x000000B6u, "pc advances by 6");
}

static void test_movem_l_re_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint32_t w0;

    printf("test_movem_l_re_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x000000C0u, movem_l_re_aw_opcode());
    am_memory_write16(&memory, 0x000000C2u, reglist);
    am_memory_write16(&memory, 0x000000C4u, 0x0120u);
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L D0,(xxx).W returns AM_OK");
    am_memory_read32(&memory, 0x00000120u, &w0);
    CHECK(w0 == 7u, "D0's own value written at the absolute address");
    CHECK(cpu.pc == 0x000000C6u, "pc advances by 6");
}

static void test_movem_l_re_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint32_t w0;

    printf("test_movem_l_re_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x000000D0u, movem_l_re_al_opcode());
    am_memory_write16(&memory, 0x000000D2u, reglist);
    am_memory_write32(&memory, 0x000000D4u, 0x00000130u);
    cpu.pc = 0x000000D0u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L D0,(xxx).L returns AM_OK");
    am_memory_read32(&memory, 0x00000130u, &w0);
    CHECK(w0 == 7u, "D0's own value written at the absolute address");
    CHECK(cpu.pc == 0x000000D8u, "pc advances by 8");
}

/* ---------------------------------------------------------------- */
/* Predecrement: the one genuinely distinct quirk this Release       */
/* exists to prove - split-word write ordering                      */
/* ---------------------------------------------------------------- */

static void test_movem_l_re_pd_writes_the_full_value_across_two_split_words(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint32_t full;

    printf("test_movem_l_re_pd_writes_the_full_value_across_two_split_words\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 15); /* D0 (reversed index 0) */
    am_memory_write16(&memory, 0x000000E0u, movem_l_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x000000E2u, reglist);
    cpu.pc = 0x000000E0u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L D0,-(A0) returns AM_OK");
    am_memory_read32(&memory, 0x000001FCu, &full);
    CHECK(full == 0x12345678u, "*** the full 32-bit value, assembled from two separate 16-bit writes, reads back correctly as one unit");
    CHECK(cpu.a[0] == 0x000001FCu, "*** A0 predecremented by exactly 4 for one register");
    CHECK(cpu.pc == 0x000000E4u, "pc advances by exactly 4");
}

static void test_movem_l_re_pd_write_order_is_low_word_first_high_word_second(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t high_word_slot;

    printf("test_movem_l_re_pd_write_order_is_low_word_first_high_word_second\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* place an invalid boundary exactly where the LOW word (ea+2) would land, while the HIGH
     * word's own address (ea) remains independently valid - so if the implementation wrote
     * high-word-first, that write would SUCCEED before the low-word write then failed; only a
     * genuine low-word-first ordering leaves the high word's own slot completely untouched */
    reglist = (uint16_t)(1u << 15); /* D0 */
    am_memory_write16(&memory, 0x000000F0u, movem_l_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x000000F2u, reglist);
    cpu.pc = 0x000000F0u;
    cpu.a[0] = 0x00000402u; /* ea = 0x402-4 = 0x3FE: low word at ea+2 == 0x400 (INVALID), high word at ea == 0x3FE (independently valid) */
    cpu.d[0] = 0x12345678u;

memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the low word's own write (at ea+2 == 0x400) fails");
    am_memory_read16(&memory, 0x000003FEu, &high_word_slot);
    CHECK(high_word_slot == 0u,
          "*** the high word's own slot (0x3FE, independently valid) was NEVER written - proving the implementation attempts the LOW word FIRST and fails before ever reaching the high word, matching Musashi's own exact write order");
    CHECK(cpu.a[0] == 0x00000402u, "A0 is NOT predecremented at all - the failure occurred before the loop's own single register fully committed");
    memfault_reset();
}

static void test_movem_l_re_pd_reverses_the_register_list_bit_order(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint32_t w_first, w_second;

    printf("test_movem_l_re_pd_reverses_the_register_list_bit_order\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 15) | (1u << 14)); /* bit15 -> D0 (index0); bit14 -> D1 (index1) */
    am_memory_write16(&memory, 0x00000100u, movem_l_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, reglist);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.d[0] = 0x11111111u;
    cpu.d[1] = 0x22222222u;

    am_cpu_execute_instruction(&cpu, &memory);

    /* ascending loop order processes bit14 (D1) BEFORE bit15 (D0), since 14 < 15 */
    am_memory_read32(&memory, 0x000002FCu, &w_first); /* first register processed (bit14=D1): ea=0x300-4=0x2FC */
    am_memory_read32(&memory, 0x000002F8u, &w_second); /* second register processed (bit15=D0): ea=0x2FC-4=0x2F8 */
    CHECK(w_first == 0x22222222u, "*** bit 14 (processed first, since 14 < 15) maps to register index 1 = D1 - confirms the reversed mapping at a second data point");
    CHECK(w_second == 0x11111111u, "bit 15 (processed second) maps to register index 0 = D0");
    CHECK(cpu.a[0] == 0x000002F8u, "A0 predecremented by exactly 8 (2 registers * 4 bytes)");
}

/* ---------------------------------------------------------------- */
/* Misdecode regression and determinism                              */
/* ---------------------------------------------------------------- */

static void test_movem_l_does_not_misdecode_word_size_or_ext_l(void)
{
    printf("test_movem_l_does_not_misdecode_word_size_or_ext_l\n");
    CHECK(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH != AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH,
          "MOVEM.L's own ER AI form is distinct from MOVEM.W's own");
    CHECK(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH != AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH,
          "MOVEM.L's own RE PD form is distinct from MOVEM.W's own");
    CHECK((AM_CPU_OPCODE_EXT_L_MATCH & AM_CPU_OPCODE_MOVEM_L_RE_AI_MASK) != AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH,
          "*** EXT.L's own real opcode does not collide with MOVEM.L's own RE AI form (mode 010 vs EXT.L's own fixed mode 000)");
}

static void test_movem_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};
    uint16_t reglist;

    printf("test_movem_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    reglist = (uint16_t)((1u << 0) | (1u << 15));
    am_memory_write16(&memory1, 0x00000110u, movem_l_re_pd_opcode(0u));
    am_memory_write16(&memory2, 0x00000110u, movem_l_re_pd_opcode(0u));
    am_memory_write16(&memory1, 0x00000112u, reglist);
    am_memory_write16(&memory2, 0x00000112u, reglist);
    cpu1.pc = cpu2.pc = 0x00000110u;
    cpu1.a[0] = cpu2.a[0] = 0x00000300u;
    cpu1.d[0] = cpu2.d[0] = 0xABCDEF01u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
    CHECK(memcmp(&memory1, &memory2, sizeof(memory1)) == 0, "and identical memory contents");
}

int main(void)
{
    printf("=== Aminds CPU MOVEM.L verification (R0308, both directions) ===\n");

    test_movem_l_er_ai_transfers_full_32_bit_values();
    test_movem_l_er_pi_postincrements_by_four_per_transferred_register();
    test_movem_l_er_di_uses_an_plus_displacement();
    test_movem_l_er_ix_uses_an_plus_index_plus_disp8();
    test_movem_l_er_aw_uses_sign_extended_absolute_address();
    test_movem_l_er_al_uses_full_32_bit_absolute_address();
    test_movem_l_er_pcdi_uses_the_displacement_words_own_address_as_base();
    test_movem_l_er_pcix_uses_the_brief_extension_words_own_address_as_base();

    test_movem_l_re_ai_writes_full_32_bit_values();
    test_movem_l_re_di_uses_an_plus_displacement();
    test_movem_l_re_ix_uses_an_plus_index_plus_disp8();
    test_movem_l_re_aw_uses_sign_extended_absolute_address();
    test_movem_l_re_al_uses_full_32_bit_absolute_address();

    test_movem_l_re_pd_writes_the_full_value_across_two_split_words();
    test_movem_l_re_pd_write_order_is_low_word_first_high_word_second();
    test_movem_l_re_pd_reverses_the_register_list_bit_order();

    test_movem_l_does_not_misdecode_word_size_or_ext_l();
    test_movem_l_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
