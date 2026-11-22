/*
 * test_cpu_movem_write.c
 *
 * Host-Side Automated Validation for R0307 - CPU MOVEM.W
 * register-list,<ea> (register-to-memory / write direction, word
 * size only) - the write-direction counterpart to R0306's own
 * test_cpu_movem.c. Same tiny dependency-free [PASS]/[FAIL] style.
 *
 * Proves the genuinely distinct sub-mechanism this Release exists
 * for: predecrement's own REVERSED register-list bit order (bit 0 =
 * A7, ..., bit 15 = D0, the exact opposite of every other MOVEM form)
 * combined with decrement-before-write ordering - confirmed directly
 * against Musashi's own movem/re/pd handler before any code was
 * written, and re-confirmed here via a dedicated standalone debug
 * program before this test file itself was authored.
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

static uint16_t movem_w_re_ai_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH | an); }
static uint16_t movem_w_re_pd_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | an); }
static uint16_t movem_w_re_di_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH | an); }
static uint16_t movem_w_re_ix_opcode(unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH | an); }
static uint16_t movem_w_re_aw_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH); }
static uint16_t movem_w_re_al_opcode(void)          { return (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH); }

/* ---------------------------------------------------------------- */
/* Ascending-order forms: AI (full coverage), DI/IX/AW/AL (basic)    */
/* ---------------------------------------------------------------- */

static void test_movem_re_ai_writes_selected_registers_in_ascending_bit_order(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0, w1;

    printf("test_movem_re_ai_writes_selected_registers_in_ascending_bit_order\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 9)); /* D0, A1 */
    am_memory_write16(&memory, 0x00000010u, movem_w_re_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000012u, reglist);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0x00001111u;
    cpu.a[1] = 0x00002222u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D0/A1,(A0) returns AM_OK");
    am_memory_read16(&memory, 0x00000100u, &w0);
    am_memory_read16(&memory, 0x00000102u, &w1);
    CHECK(w0 == 0x1111u, "D0's own low word (bit 0) written first, at the base address");
    CHECK(w1 == 0x2222u, "*** A1's own low word (bit 9) written second - ascending bit order, D0..D7 then A0..A7");
    CHECK(cpu.pc == 0x00000014u, "pc advances by 4: opcode word + register-list extension word");
    CHECK(cpu.a[0] == 0x00000100u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_movem_re_ai_truncates_each_register_to_its_own_low_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0;

    printf("test_movem_re_ai_truncates_each_register_to_its_own_low_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000020u, movem_w_re_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000022u, reglist);
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0xDEADBEEFu; /* only the low word (0xBEEF) should be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &w0);
    CHECK(w0 == 0xBEEFu, "*** only the low 16 bits of D0 are written - the upper word is truncated, not the whole 32-bit value");
}

static void test_movem_re_never_touches_ccr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t before_sr;

    printf("test_movem_re_never_touches_ccr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000030u, movem_w_re_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000032u, reglist);
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u; /* a zero value, which would set Z if MOVEM computed flags */
    cpu.sr = 0x001Fu;
    before_sr = cpu.sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == before_sr, "*** sr is completely untouched, even writing a zero value - MOVEM never computes flags");
}

static void test_movem_re_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_movem_re_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, movem_w_re_ai_opcode(0u)); /* register-list word would be at 0x400: invalid */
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

static void test_movem_re_ai_mid_loop_failure_leaves_earlier_writes_committed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0;

    printf("test_movem_re_ai_mid_loop_failure_leaves_earlier_writes_committed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 0) | (1u << 1)); /* D0 then D1 */
    am_memory_write16(&memory, 0x00000040u, movem_w_re_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000042u, reglist);
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x000003FEu; /* D0's own word lands at 0x3FE (valid); D1's own word would land at 0x400 (invalid) */
    cpu.d[0] = 0x00004444u;
    cpu.d[1] = 0x00005555u;

memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the second register's own write fails (its word would sit at the 0x400 boundary)");
    am_memory_read16(&memory, 0x000003FEu, &w0);
    CHECK(w0 == 0x4444u, "*** D0's own write (committed BEFORE the failure) remains in memory - the deliberately non-atomic, historically-accurate policy");
    CHECK(cpu.pc == 0x00000040u, "*** pc is NOT advanced - pc is only ever committed on full success");
    CHECK(cpu.a[0] == 0x000003FEu, "A0 itself is unchanged (AI addressing has no side effect regardless of outcome)");
    memfault_reset();
}

static void test_movem_re_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0;

    printf("test_movem_re_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000050u, movem_w_re_di_opcode(0u));
    am_memory_write16(&memory, 0x00000052u, reglist);
    am_memory_write16(&memory, 0x00000054u, 0x0010u); /* displacement extension word, at pc+4 */
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D0,(d16,A0) returns AM_OK: writes to A0+16");
    am_memory_read16(&memory, 0x00000110u, &w0);
    CHECK(w0 == 7u, "D0's own value written at A0+16");
    CHECK(cpu.pc == 0x00000056u, "pc advances by 6: opcode word + register-list word + one displacement extension word");
}

static void test_movem_re_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t ext_word;
    uint16_t w0;

    printf("test_movem_re_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000060u, movem_w_re_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000062u, reglist);
    am_memory_write16(&memory, 0x00000064u, ext_word);
    cpu.pc = 0x00000060u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000010u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D0,(d8,A0,D2) returns AM_OK: writes to A0+D2+4 == 0x114");
    am_memory_read16(&memory, 0x00000114u, &w0);
    CHECK(w0 == 7u, "D0's own value written at A0+D2+4");
    CHECK(cpu.pc == 0x00000066u, "pc advances by 6: opcode word + register-list word + one brief extension word");
}

static void test_movem_re_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0;

    printf("test_movem_re_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000070u, movem_w_re_aw_opcode());
    am_memory_write16(&memory, 0x00000072u, reglist);
    am_memory_write16(&memory, 0x00000074u, 0x0120u);
    cpu.pc = 0x00000070u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D0,(xxx).W returns AM_OK");
    am_memory_read16(&memory, 0x00000120u, &w0);
    CHECK(w0 == 7u, "D0's own value written at the absolute address");
    CHECK(cpu.pc == 0x00000076u, "pc advances by 6: opcode word + register-list word + one absolute-address extension word");
}

static void test_movem_re_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0;

    printf("test_movem_re_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 0);
    am_memory_write16(&memory, 0x00000080u, movem_w_re_al_opcode());
    am_memory_write16(&memory, 0x00000082u, reglist);
    am_memory_write32(&memory, 0x00000084u, 0x00000130u);
    cpu.pc = 0x00000080u;
    cpu.d[0] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D0,(xxx).L returns AM_OK");
    am_memory_read16(&memory, 0x00000130u, &w0);
    CHECK(w0 == 7u, "D0's own value written at the absolute address");
    CHECK(cpu.pc == 0x00000088u, "pc advances by 8: opcode word + register-list word + four address bytes");
}

/* ---------------------------------------------------------------- */
/* Predecrement: the genuinely distinct sub-mechanism                */
/* ---------------------------------------------------------------- */

static void test_movem_re_pd_reverses_the_register_list_bit_order(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w_first_processed;
    uint16_t w_second_processed;

    printf("test_movem_re_pd_reverses_the_register_list_bit_order\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 15) | (1u << 0)); /* bit 15 -> D0 (index 0); bit 0 -> A7 (index 15) */
    am_memory_write16(&memory, 0x00000090u, movem_w_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x00000092u, reglist);
    cpu.pc = 0x00000090u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0x0000AAAAu;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x0000BBBBu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D0/A7,-(A0) returns AM_OK");
    am_memory_read16(&memory, 0x000001FEu, &w_first_processed);
    am_memory_read16(&memory, 0x000001FCu, &w_second_processed);
    CHECK(w_first_processed == 0xBBBBu, "*** bit 0 (processed FIRST, ascending loop order) maps to register index 15 = A7 - REVERSED from every other MOVEM form, written at the FIRST (highest) predecremented address");
    CHECK(w_second_processed == 0xAAAAu, "*** bit 15 (processed SECOND) maps to register index 0 = D0, written at the SECOND (lower) predecremented address - the address decrements further with each register");
    CHECK(cpu.a[0] == 0x000001FCu, "*** A0 predecremented by exactly 2 PER TRANSFERRED REGISTER (2 * 2 = 4), committed only after full success");
    CHECK(cpu.pc == 0x00000094u, "pc advances by exactly 4 - Predecrement has no ea-specific extension word");
}

static void test_movem_re_pd_decrements_before_each_write_not_after(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0;

    printf("test_movem_re_pd_decrements_before_each_write_not_after\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)(1u << 15); /* D0 only (index 0, since 15-15=0) */
    am_memory_write16(&memory, 0x000000A0u, movem_w_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x000000A2u, reglist);
    cpu.pc = 0x000000A0u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x000001FEu, &w0);
    CHECK(w0 == 7u, "*** the value is written at A0-2 (0x1FE), NOT at the original A0 (0x200) - decrement happens BEFORE the write");
    CHECK(cpu.a[0] == 0x000001FEu, "A0 ends at exactly 0x1FE after one register");
}

static void test_movem_re_pd_addressing_register_included_in_list_writes_its_own_original_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;
    uint16_t w0, w1;

    printf("test_movem_re_pd_addressing_register_included_in_list_writes_its_own_original_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* A0 is both the addressing register AND, via bit (15-8)=7, one of the transferred registers */
    reglist = (uint16_t)((1u << 7) | (1u << 15)); /* bit 7 -> index 8 = A0; bit 15 -> index 0 = D0 */
    am_memory_write16(&memory, 0x000000B0u, movem_w_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x000000B2u, reglist);
    cpu.pc = 0x000000B0u;
    cpu.a[0] = 0x00000200u; /* the ORIGINAL value that must be written, not any partially-decremented one */
    cpu.d[0] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    /* bit 7 (A0) processed first: ea = 0x200-2 = 0x1FE, write A0's own ORIGINAL value (0x200) */
    am_memory_read16(&memory, 0x000001FEu, &w0);
    CHECK(w0 == 0x0200u, "*** A0, included in its own predecrement list, writes its OWN ORIGINAL value (0x200) - not a partially-decremented one");
    /* bit 15 (D0) processed second: ea = 0x1FE-2 = 0x1FC, write D0 */
    am_memory_read16(&memory, 0x000001FCu, &w1);
    CHECK(w1 == 7u, "D0's own value written second, at the further-decremented address");
    CHECK(cpu.a[0] == 0x000001FCu, "A0's own FINAL committed value reflects both decrements");
}

static void test_movem_re_pd_mid_loop_failure_leaves_an_completely_uncommitted(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t reglist;

    printf("test_movem_re_pd_mid_loop_failure_leaves_an_completely_uncommitted\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    reglist = (uint16_t)((1u << 15) | (1u << 14)); /* bit15 -> D0 (index0), bit14 -> D1 (index1) */
    am_memory_write16(&memory, 0x000000C0u, movem_w_re_pd_opcode(0u));
    am_memory_write16(&memory, 0x000000C2u, reglist);
    cpu.pc = 0x000000C0u;
    cpu.a[0] = 0x00000000u; /* first decrement (0-2) underflows to 0xFFFFFFFE: invalid */
    cpu.d[0] = 7u;
    cpu.d[1] = 8u;

memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the first register's own write fails (address underflows out of bounds)");
    CHECK(cpu.a[0] == 0x00000000u, "*** A0 is NOT predecremented at all on failure - the commit happens only after the ENTIRE transfer succeeds");
    CHECK(cpu.pc == 0x000000C0u, "pc is not advanced");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* Misdecode regression and determinism                              */
/* ---------------------------------------------------------------- */

static void test_movem_re_does_not_misdecode_ext_w_or_read_direction(void)
{
    printf("test_movem_re_does_not_misdecode_ext_w_or_read_direction\n");
    CHECK((AM_CPU_OPCODE_EXT_W_MATCH & AM_CPU_OPCODE_MOVEM_W_RE_AI_MASK) != AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH,
          "*** EXT.W's own real opcode (0x4880, mode 000) does not collide with MOVEM.W's own RE AI form (mode 010) - the WRITE direction's own general base IS the exact same bit pattern as EXT.W at mode 000, confirmed structurally excluded, not merely assumed");
    CHECK(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH != AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH,
          "the write direction's own AI form is distinct from the read direction's own AI form");
    CHECK(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH != AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH,
          "the write direction's own PD form does not collide with the read direction's own PI form");
}

static void test_movem_re_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};
    uint16_t reglist;

    printf("test_movem_re_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    reglist = (uint16_t)((1u << 0) | (1u << 15));
    am_memory_write16(&memory1, 0x000000D0u, movem_w_re_pd_opcode(0u));
    am_memory_write16(&memory2, 0x000000D0u, movem_w_re_pd_opcode(0u));
    am_memory_write16(&memory1, 0x000000D2u, reglist);
    am_memory_write16(&memory2, 0x000000D2u, reglist);
    cpu1.pc = cpu2.pc = 0x000000D0u;
    cpu1.a[0] = cpu2.a[0] = 0x00000200u;
    cpu1.d[0] = cpu2.d[0] = 0x1234u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
    CHECK(memcmp(&memory1, &memory2, sizeof(memory1)) == 0, "and identical memory contents");
}

int main(void)
{
    printf("=== Aminds CPU MOVEM.W register-list,<ea> verification (R0307, write direction) ===\n");

    test_movem_re_ai_writes_selected_registers_in_ascending_bit_order();
    test_movem_re_ai_truncates_each_register_to_its_own_low_word();
    test_movem_re_never_touches_ccr();
    test_movem_re_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_movem_re_ai_mid_loop_failure_leaves_earlier_writes_committed();

    test_movem_re_di_uses_an_plus_displacement();
    test_movem_re_ix_uses_an_plus_index_plus_disp8();
    test_movem_re_aw_uses_sign_extended_absolute_address();
    test_movem_re_al_uses_full_32_bit_absolute_address();

    test_movem_re_pd_reverses_the_register_list_bit_order();
    test_movem_re_pd_decrements_before_each_write_not_after();
    test_movem_re_pd_addressing_register_included_in_list_writes_its_own_original_value();
    test_movem_re_pd_mid_loop_failure_leaves_an_completely_uncommitted();

    test_movem_re_does_not_misdecode_ext_w_or_read_direction();
    test_movem_re_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
