/*
 * test_cpu_bcc.c
 *
 * Host-Side Automated Validation for the fourteen real Bcc conditional
 * branches (R0021 - CPU Program Control), BRA's own "second wave":
 * BHI, BLS, BCC, BCS, BNE, BEQ, BVC, BVS, BPL, BMI, BGE, BLT, BGT,
 * BLE. One file for all fourteen, mirroring R0016's own AND+OR
 * bundling: fourteen mnemonics, one shared mechanism
 * (resolve_conditional_branch), each contributing only its own
 * one-line condition test. Same tiny dependency-free [PASS]/[FAIL]
 * style as every prior test_cpu_*.c file. NULL/uninitialized-argument
 * handling is opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * Generic branch/no-branch mechanism coverage (word-extension
 * handling, register/SR isolation, misdecode regressions) is
 * exercised once via BEQ as a representative condition - the
 * mechanism itself is identical across all fourteen and was already
 * proven for BRA's own case in R0020. What is NOT shared, and
 * therefore gets its own FULL, exhaustive coverage per mnemonic, is
 * each condition's own boolean formula: every one of the fourteen is
 * checked against all sixteen N/Z/V/C combinations, with the expected
 * result computed independently in this file (deliberately phrased
 * differently from am_cpu.c's own boolean expressions, not copied),
 * per releases/R0021_CPU_Program_Control_Bcc/specs/bcc_semantics.md.
 *
 * R0022 note: test_bcc_does_not_misdecode_bsr_shaped_opcode was
 * UPDATED (not deleted) that Release: 0x6100 was this file's own "not
 * yet implemented" misdecode-regression opcode, now BSR's own real
 * opcode. Same planned-correction category as every prior occurrence
 * this session. See
 * releases/R0022_CPU_Program_Control_Bsr_Rts/specs/bsr_rts_semantics.md.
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

/* BRA-shaped opcode (cccc=0000): 0x6000. Must not be misdecoded as
 * any conditional Bcc - it is unconditional and always branches,
 * regardless of CCR contents (proven from BRA's own side in R0020;
 * this file proves it once more from Bcc's side). */
#define OPCODE_BRA_SHAPE ((uint16_t)0x6000u)

/* BSR-shaped opcode (cccc=0001): 0x6100. R0022 made this real - a
 * distinct mnemonic (subroutine call) living at a structurally
 * different top byte than any Bcc, confirmed not misdecoded as any
 * conditional Bcc below. */
#define OPCODE_BSR_SHAPE ((uint16_t)0x6100u)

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

static uint16_t bcc_opcode(uint16_t match, uint8_t disp_byte)
{
    return (uint16_t)(match | disp_byte);
}

/* ===================== Generic mechanism (via BEQ) ===================== */

static void test_bcc_taken_byte_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bcc_taken_byte_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x10u));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_Z; /* BEQ's condition holds */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BEQ (taken) returns AM_OK");
    CHECK(cpu.pc == 0x00000022u, "pc = base(0x12) + 16 = 0x22: condition held, branch taken");
}

static void test_bcc_not_taken_byte_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bcc_not_taken_byte_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x10u));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* Z clear: BEQ's condition does not hold */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u,
          "pc = base(0x12), NOT the branch target - condition failed, pc simply advances "
          "past the one-word opcode, the same value byte-form instructions have always used");
}

static void test_bcc_taken_word_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bcc_taken_word_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x00u));
    am_memory_write16(&memory, 0x00000022u, 0x0100u); /* extension word: +256 */
    cpu.pc = 0x00000020u;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000122u, "pc = base(0x22) + 256 = 0x122: condition held, word-form branch taken");
}

static void test_bcc_not_taken_word_displacement_skips_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bcc_not_taken_word_displacement_skips_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x00u));
    am_memory_write16(&memory, 0x00000022u, 0x0100u);
    cpu.pc = 0x00000020u;
    cpu.sr = 0u; /* condition fails */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000024u,
          "pc = base(0x22) + 2 = 0x24: the FULL instruction (opcode word + extension word) "
          "is skipped, not just the opcode word - the one genuinely new fact BRA never needed");
}

static void test_bcc_word_extension_still_read_when_not_taken(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bcc_word_extension_still_read_when_not_taken\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Opcode at 0x3FE - the retired interim store's last word; the
     * extension word's failure is injected below (R0355, ADR-0016). The
     * condition is deliberately set to FALSE here, proving the
     * extension word is still attempted - matching real hardware's
     * own unconditional instruction fetch - not skipped just because
     * the branch won't be taken. */
    am_memory_write16(&memory, 0x000003FEu, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x00u));
    cpu.pc = 0x000003FEu;
    cpu.sr = 0u; /* condition fails */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read fails at the injected fault (R0355) even though the branch would not "
          "have been taken - the read happens unconditionally");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_bcc_word_extension_read_failure_when_taken(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bcc_word_extension_read_failure_when_taken\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x00u));
    cpu.pc = 0x000003FEu;
    cpu.sr = AM_CPU_SR_Z; /* condition holds - still fails, the read happens first regardless */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read fails at the injected fault (R0355) the same way when the condition holds");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_bcc_does_not_modify_any_data_or_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bcc_does_not_modify_any_data_or_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x10u));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.sr |= AM_CPU_SR_Z; /* poison_registers doesn't touch sr; set Z so the branch is taken */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged - Bcc touches only pc");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
    CHECK(cpu.pc == 0x00000022u, "pc DOES change, to the computed branch target");
}

static void test_bcc_does_not_modify_sr_when_taken(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_bcc_does_not_modify_sr_when_taken\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x10u));
    cpu.pc = 0x00000010u;
    poisoned_sr = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK
                              | AM_CPU_SR_X | AM_CPU_SR_Z);
    cpu.sr = poisoned_sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr,
          "sr is BYTE-IDENTICAL before and after when the branch IS taken - Bcc READS the "
          "CCR but writes none of it, unlike every prior data-processing instruction");
}

static void test_bcc_does_not_modify_sr_when_not_taken(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_bcc_does_not_modify_sr_when_not_taken\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x10u));
    cpu.pc = 0x00000010u;
    poisoned_sr = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK | AM_CPU_SR_X);
    cpu.sr = poisoned_sr; /* Z clear: condition fails */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr, "sr is BYTE-IDENTICAL before and after when the branch is NOT taken too");
}

static void test_bcc_does_not_misdecode_bra_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bcc_does_not_misdecode_bra_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Byte-form displacement (+16), deliberately nonzero: BRA's own
     * taken target (base+16=0x22) is then unambiguously different
     * from what ANY Bcc's not-taken fallback (base=0x12) would
     * produce, unlike testing the bare word-form 0x6000 opcode alone
     * (whose zero-valued extension word would coincidentally also
     * land on base, masking a role mix-up). */
    am_memory_write16(&memory, 0x00000010u, bcc_opcode(OPCODE_BRA_SHAPE, 0x10u));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* every real Bcc condition below would need specific bits; BRA ignores sr entirely */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "a BRA-shaped opcode is decoded (as BRA itself)");
    CHECK(cpu.pc == 0x00000022u,
          "pc = base(0x12) + 16 = 0x22: BRA always branches regardless of sr=0 (which "
          "would make every real Bcc's condition false) - proving 0x60xx dispatches to "
          "BRA's own unconditional handler, not any conditional Bcc");
}

static void test_bcc_does_not_misdecode_bsr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_value = 0;

    printf("test_bcc_does_not_misdecode_bsr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_BSR_SHAPE);
    cpu.pc = 0x00000010u;
    cpu.usp = 0x00000100u; /* valid stack address; sr=0 (user mode) selects usp as A7 */

    /* R0022 correction: 0x6100 is BSR's own real opcode now, not a
     * rejected shape - confirmed from Bcc's own test file too, not
     * just test_cpu_bra.c's own corrected test or test_cpu_bsr_rts.c's
     * own dedicated suite. Bcc's own condition evaluation is entirely
     * irrelevant here since BSR is unconditional, like BRA - proving
     * 0x6100 dispatches to BSR's own handler regardless of sr's
     * N/Z/V/C bits. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "0x6100 is BSR's own real opcode (word-extension form), not rejected");
    CHECK(cpu.pc == 0x00000012u, "pc = base(0x12) + 0 = 0x12: BSR's own branch target");
    CHECK(cpu.usp == 0x000000FCu, "usp decremented by 4 (0x100 -> 0xFC): BSR pushed onto the user stack");
    am_memory_read32(&memory, 0x000000FCu, &pushed_value);
    CHECK(pushed_value == 0x00000014u, "the pushed return address is base+2=0x14 (the word-extension form's own full length)");
}

static void test_bcc_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_bcc_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x20u));
    am_memory_write16(&memory_b, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x20u));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.sr = AM_CPU_SR_Z;
    cpu_b.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BEQ with identical starting state are byte-for-byte identical");
}

static void test_bcc_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    /* A mixed taken/not-taken chain: BEQ at 0x10 with Z clear (not
     * taken, falls through to 0x12), then BEQ at 0x12 with Z set
     * (taken, jumps by +8 to 0x1C). Both cpus start with Z clear;
     * flipping sr between the two executions on each instance
     * exercises both outcomes identically on both. */
    printf("test_bcc_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x20u));
    am_memory_write16(&memory_b, 0x00000010u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x20u));
    am_memory_write16(&memory_a, 0x00000012u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x08u));
    am_memory_write16(&memory_b, 0x00000012u, bcc_opcode(AM_CPU_OPCODE_BEQ_MATCH, 0x08u));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.sr = 0u; /* not taken at 0x10 */
    cpu_b.sr = 0u;

    for (i = 0; i < 2; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
        cpu_a.sr = AM_CPU_SR_Z; /* taken on the second hop */
        cpu_b.sr = AM_CPU_SR_Z;
    }

    CHECK(cpu_a.pc == 0x0000001Cu, "pc = 0x12 (not taken) then base(0x14)+8 = 0x1C (taken)");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same mixed taken/not-taken sequence twice is reproducible");
}

/* ===================== Exhaustive per-condition truth tables ===================== */

static int expected_hi(int n, int z, int v, int c) { (void)n; (void)v; return (!c) && (!z); }
static int expected_ls(int n, int z, int v, int c) { (void)n; (void)v; return c || z; }
static int expected_cc(int n, int z, int v, int c) { (void)n; (void)z; (void)v; return !c; }
static int expected_cs(int n, int z, int v, int c) { (void)n; (void)z; (void)v; return c != 0; }
static int expected_ne(int n, int z, int v, int c) { (void)n; (void)v; (void)c; return !z; }
static int expected_eq(int n, int z, int v, int c) { (void)n; (void)v; (void)c; return z != 0; }
static int expected_vc(int n, int z, int v, int c) { (void)n; (void)z; (void)c; return !v; }
static int expected_vs(int n, int z, int v, int c) { (void)n; (void)z; (void)c; return v != 0; }
static int expected_pl(int n, int z, int v, int c) { (void)z; (void)v; (void)c; return !n; }
static int expected_mi(int n, int z, int v, int c) { (void)z; (void)v; (void)c; return n != 0; }
static int expected_ge(int n, int z, int v, int c) { (void)z; (void)c; return (n && v) || ((!n) && (!v)); }
static int expected_lt(int n, int z, int v, int c) { (void)z; (void)c; return (n && (!v)) || ((!n) && v); }
static int expected_gt(int n, int z, int v, int c)
{
    (void)c;
    return (((n && v) || ((!n) && (!v)))) && (!z);
}
static int expected_le(int n, int z, int v, int c)
{
    (void)c;
    return z || ((n && (!v)) || ((!n) && v));
}

typedef int (*condition_fn)(int n, int z, int v, int c);

static void run_truth_table(const char *name, uint16_t match, condition_fn expected)
{
    int n;
    int z;
    int v;
    int c;

    printf("truth table: %s\n", name);
    for (n = 0; n < 2; n++) {
        for (z = 0; z < 2; z++) {
            for (v = 0; v < 2; v++) {
                for (c = 0; c < 2; c++) {
                    am_cpu_t cpu = {0};
                    am_memory_t memory = {0};
                    uint16_t sr = 0u;
                    int want_taken;
                    uint32_t expected_pc;

                    am_cpu_init(&cpu);
                    am_memory_init(&memory);
                    am_memory_write16(&memory, 0x00000010u, bcc_opcode(match, 0x10u));
                    cpu.pc = 0x00000010u;
                    if (n) { sr |= AM_CPU_SR_N; }
                    if (z) { sr |= AM_CPU_SR_Z; }
                    if (v) { sr |= AM_CPU_SR_V; }
                    if (c) { sr |= AM_CPU_SR_C; }
                    cpu.sr = sr;

                    want_taken = expected(n, z, v, c);
                    expected_pc = want_taken ? 0x00000022u : 0x00000012u;

                    am_cpu_execute_instruction(&cpu, &memory);

                    printf("  N=%d Z=%d V=%d C=%d -> %s\n", n, z, v, c, want_taken ? "taken" : "not taken");
                    CHECK(cpu.pc == expected_pc,
                          "branch outcome matches the independently-computed condition formula");
                }
            }
        }
    }
}

static void test_bhi_truth_table(void) { run_truth_table("BHI", AM_CPU_OPCODE_BHI_MATCH, expected_hi); }
static void test_bls_truth_table(void) { run_truth_table("BLS", AM_CPU_OPCODE_BLS_MATCH, expected_ls); }
static void test_bcc_truth_table(void) { run_truth_table("BCC", AM_CPU_OPCODE_BCC_MATCH, expected_cc); }
static void test_bcs_truth_table(void) { run_truth_table("BCS", AM_CPU_OPCODE_BCS_MATCH, expected_cs); }
static void test_bne_truth_table(void) { run_truth_table("BNE", AM_CPU_OPCODE_BNE_MATCH, expected_ne); }
static void test_beq_truth_table(void) { run_truth_table("BEQ", AM_CPU_OPCODE_BEQ_MATCH, expected_eq); }
static void test_bvc_truth_table(void) { run_truth_table("BVC", AM_CPU_OPCODE_BVC_MATCH, expected_vc); }
static void test_bvs_truth_table(void) { run_truth_table("BVS", AM_CPU_OPCODE_BVS_MATCH, expected_vs); }
static void test_bpl_truth_table(void) { run_truth_table("BPL", AM_CPU_OPCODE_BPL_MATCH, expected_pl); }
static void test_bmi_truth_table(void) { run_truth_table("BMI", AM_CPU_OPCODE_BMI_MATCH, expected_mi); }
static void test_bge_truth_table(void) { run_truth_table("BGE", AM_CPU_OPCODE_BGE_MATCH, expected_ge); }
static void test_blt_truth_table(void) { run_truth_table("BLT", AM_CPU_OPCODE_BLT_MATCH, expected_lt); }
static void test_bgt_truth_table(void) { run_truth_table("BGT", AM_CPU_OPCODE_BGT_MATCH, expected_gt); }
static void test_ble_truth_table(void) { run_truth_table("BLE", AM_CPU_OPCODE_BLE_MATCH, expected_le); }

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0021: Bcc, 14 conditions) ===\n\n");

    test_bcc_taken_byte_displacement();
    test_bcc_not_taken_byte_displacement();
    test_bcc_taken_word_displacement();
    test_bcc_not_taken_word_displacement_skips_extension_word();
    test_bcc_word_extension_still_read_when_not_taken();
    test_bcc_word_extension_read_failure_when_taken();
    test_bcc_does_not_modify_any_data_or_address_register();
    test_bcc_does_not_modify_sr_when_taken();
    test_bcc_does_not_modify_sr_when_not_taken();
    test_bcc_does_not_misdecode_bra_shaped_opcode();
    test_bcc_does_not_misdecode_bsr_shaped_opcode();
    test_bcc_is_deterministic_across_instances();
    test_bcc_repeated_n_times_is_reproducible();

    test_bhi_truth_table();
    test_bls_truth_table();
    test_bcc_truth_table();
    test_bcs_truth_table();
    test_bne_truth_table();
    test_beq_truth_table();
    test_bvc_truth_table();
    test_bvs_truth_table();
    test_bpl_truth_table();
    test_bmi_truth_table();
    test_bge_truth_table();
    test_blt_truth_table();
    test_bgt_truth_table();
    test_ble_truth_table();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
