/*
 * test_cpu_dbcc.c
 *
 * Host-Side Automated Validation for the sixteen DBcc (Test
 * Condition, Decrement and Branch) mnemonics (R0024 - CPU Program
 * Control): DBT, DBRA, DBHI, DBLS, DBCC, DBCS, DBNE, DBEQ, DBVC,
 * DBVS, DBPL, DBMI, DBGE, DBLT, DBGT, DBLE. One file for all sixteen,
 * mirroring R0021's own Bcc bundling: one shared mechanism
 * (resolve_dbcc), each contributing only its own one-line condition
 * test. Same tiny dependency-free [PASS]/[FAIL] style as every prior
 * test_cpu_*.c file. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * DBcc combines two mechanisms already proven separately: Bcc's own
 * unconditional extension-word read (R0021) and a masked-preserve
 * register decrement (the same partial-width idiom EXT.W/MOVE.W
 * established). Generic mechanism coverage is exercised once via
 * DBEQ as a representative condition. What is NOT shared, and
 * therefore gets its own FULL exhaustive coverage per mnemonic, is
 * each condition's own boolean formula - the same "correctness over
 * speed" priority R0021's and R0023's own truth tables already
 * applied.
 *
 * See releases/R0024_CPU_Program_Control_Dbcc/specs/dbcc_semantics.md.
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

/* ST's own real opcode (R0023, cccc=0000, reg=0): 0x50C0. Scc's own
 * opmode-11 slot (bits7-3=11000) differs from DBcc's own
 * (bits7-3=11001) by exactly one bit (bit3) - must dispatch to ST's
 * own real effect, not be misdecoded as DBT. */
#define OPCODE_ST_SHAPE ((uint16_t)0x50C0u)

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

static uint16_t dbcc_opcode(uint16_t match, unsigned reg)
{
    return (uint16_t)(match | reg);
}

/* ===================== Generic mechanism (via DBEQ) ===================== */

static void test_dbcc_condition_true_falls_through_without_decrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbcc_condition_true_falls_through_without_decrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* extension word: +16, irrelevant here */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_Z; /* DBEQ's condition holds */
    cpu.d[0] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DBEQ (condition true) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc = base(0x12) + 2 = 0x14: falls through, never branches");
    CHECK(cpu.d[0] == 0x12345678u, "D0 is completely unchanged - condition true means no decrement at all");
}

static void test_dbcc_condition_false_decrements_and_branches_when_not_expired(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbcc_condition_false_decrements_and_branches_when_not_expired\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* extension word: +16 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* Z clear: DBEQ's condition does not hold */
    cpu.d[0] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000004u, "D0's low word decremented from 5 to 4");
    CHECK(cpu.pc == 0x00000022u, "pc = base(0x12) + 16 = 0x22: 4 != 0xFFFF, so it branches");
}

static void test_dbcc_condition_false_falls_through_when_counter_expires(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbcc_condition_false_falls_through_when_counter_expires\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.d[0] = 0x00000000u; /* low word wraps 0 -> 0xFFFF */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x0000FFFFu, "D0's low word wraps from 0 to 0xFFFF");
    CHECK(cpu.pc == 0x00000014u, "pc = base(0x12) + 2 = 0x14: the counter expired, so it falls through");
}

static void test_dbcc_preserves_upper_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbcc_preserves_upper_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.d[0] = 0xBEEF0005u; /* distinctive poison in the upper word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xBEEF0004u, "the upper word survives byte-for-byte; only the low word is decremented");
}

static void test_dbcc_extension_word_read_failure_when_condition_true(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_dbcc_extension_word_read_failure_when_condition_true\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Opcode at 0x3FE - the retired interim store's last word; the
     * extension word's failure is injected below (R0355, ADR-0016). */
    am_memory_write16(&memory, 0x000003FEu, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    cpu.pc = 0x000003FEu;
    cpu.sr = AM_CPU_SR_Z; /* condition true - the read still happens first, unconditionally */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read fails at the injected fault (R0355) even though the condition holds");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_dbcc_extension_word_read_failure_when_condition_false(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_dbcc_extension_word_read_failure_when_condition_false\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    cpu.pc = 0x000003FEu;
    cpu.sr = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read fails at the injected fault (R0355) the same way when the condition doesn't hold");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged - D0 was NOT decremented");
    memfault_reset();
}

static void test_dbcc_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbcc_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    /* poison_registers doesn't touch sr; leave it 0 (condition false) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0004u, "D5's low word decremented from 0x0005 to 0x0004, upper preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_dbcc_does_not_modify_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_dbcc_does_not_modify_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poisoned_sr = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK | AM_CPU_SR_X);
    cpu.sr = poisoned_sr; /* Z clear: condition false, decrement path exercised too */
    cpu.d[0] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr,
          "sr is BYTE-IDENTICAL before and after - DBcc READS the CCR but writes none of it");
}

static void test_dbcc_does_not_misdecode_st_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbcc_does_not_misdecode_st_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ST (0x50C0, Scc's own bits7-3=11000 marker) is ALREADY a real
     * opcode as of R0023 - unlike every other misdecode-regression
     * constant in this project, this is not a "not yet implemented"
     * check but a proof that ST's own real effect (set byte, no
     * extension word) is what runs here, not DBT's (decrement/branch,
     * always reads an extension word) - the two are one bit apart
     * (bits7-3=11000 vs 11001) and must not be confused in either
     * direction. */
    am_memory_write16(&memory, 0x00000010u, OPCODE_ST_SHAPE);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345600u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "0x50C0 dispatches to ST's own real handler");
    CHECK((cpu.d[0] & 0xFFu) == 0xFFu, "D0's low byte is set to 0xFF - ST's own effect (T is always true)");
    CHECK(cpu.pc == 0x00000012u,
          "pc = base(0x12), a plain +2 - ST reads no extension word at all, unlike DBT which always would");
}

static void test_dbcc_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_dbcc_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 3));
    am_memory_write16(&memory_b, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBEQ_MATCH, 3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 0x00000005u;
    cpu_b.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed DBEQ with identical starting state are byte-for-byte identical");
}

static void test_dbra_classic_loop_terminates_after_counter_plus_one_iterations(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_dbra_classic_loop_terminates_after_counter_plus_one_iterations\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* DBRA D0 at 0x10, branching back to itself (disp = -2, base(0x12) - 2 = 0x10) -
     * a self-referential decrement loop, the classic "DBRA Dn,label" pattern
     * where label is the loop's own top. D0 starts at 2: real 68000
     * semantics loop counter+1 times (here, 3) before falling through. */
    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(AM_CPU_OPCODE_DBRA_MATCH, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFEu); /* extension word: -2 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000002u;

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x00000010u && cpu.d[0] == 0x00000001u, "iteration 1: 2 -> 1, branches back to 0x10");

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x00000010u && cpu.d[0] == 0x00000000u, "iteration 2: 1 -> 0, branches back to 0x10");

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x00000014u && (cpu.d[0] & 0x0000FFFFu) == 0x0000FFFFu,
          "iteration 3: 0 -> 0xFFFF, counter expired - falls through to 0x14, loop exits "
          "after counter+1 = 3 iterations, exactly the documented DBRA behavior");
}

/* ===================== Exhaustive per-condition truth tables ===================== */

static int expected_t(int n, int z, int v, int c) { (void)n; (void)z; (void)v; (void)c; return 1; }
static int expected_f(int n, int z, int v, int c) { (void)n; (void)z; (void)v; (void)c; return 0; }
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
                    int want_true;
                    uint32_t expected_d0;
                    uint32_t expected_pc;

                    am_cpu_init(&cpu);
                    am_memory_init(&memory);
                    am_memory_write16(&memory, 0x00000010u, dbcc_opcode(match, 0));
                    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* extension word: +16 */
                    cpu.pc = 0x00000010u;
                    cpu.d[0] = 0x00000005u;
                    if (n) { sr |= AM_CPU_SR_N; }
                    if (z) { sr |= AM_CPU_SR_Z; }
                    if (v) { sr |= AM_CPU_SR_V; }
                    if (c) { sr |= AM_CPU_SR_C; }
                    cpu.sr = sr;

                    want_true = expected(n, z, v, c);
                    if (want_true) {
                        expected_d0 = 0x00000005u; /* condition true: never decrements */
                        expected_pc = 0x00000014u; /* base + 2: falls through */
                    } else {
                        expected_d0 = 0x00000004u; /* condition false: decrements 5 -> 4 */
                        expected_pc = 0x00000022u; /* base + 16: 4 != 0xFFFF, branches */
                    }

                    am_cpu_execute_instruction(&cpu, &memory);

                    printf("  N=%d Z=%d V=%d C=%d -> %s\n", n, z, v, c, want_true ? "unaffected" : "decrement+branch");
                    CHECK(cpu.d[0] == expected_d0 && cpu.pc == expected_pc,
                          "decrement/branch outcome matches the independently-computed condition formula");
                }
            }
        }
    }
}

static void test_dbt_truth_table(void) { run_truth_table("DBT", AM_CPU_OPCODE_DBT_MATCH, expected_t); }
static void test_dbra_truth_table(void) { run_truth_table("DBRA", AM_CPU_OPCODE_DBRA_MATCH, expected_f); }
static void test_dbhi_truth_table(void) { run_truth_table("DBHI", AM_CPU_OPCODE_DBHI_MATCH, expected_hi); }
static void test_dbls_truth_table(void) { run_truth_table("DBLS", AM_CPU_OPCODE_DBLS_MATCH, expected_ls); }
static void test_dbcc_truth_table(void) { run_truth_table("DBCC", AM_CPU_OPCODE_DBCC_MATCH, expected_cc); }
static void test_dbcs_truth_table(void) { run_truth_table("DBCS", AM_CPU_OPCODE_DBCS_MATCH, expected_cs); }
static void test_dbne_truth_table(void) { run_truth_table("DBNE", AM_CPU_OPCODE_DBNE_MATCH, expected_ne); }
static void test_dbeq_truth_table(void) { run_truth_table("DBEQ", AM_CPU_OPCODE_DBEQ_MATCH, expected_eq); }
static void test_dbvc_truth_table(void) { run_truth_table("DBVC", AM_CPU_OPCODE_DBVC_MATCH, expected_vc); }
static void test_dbvs_truth_table(void) { run_truth_table("DBVS", AM_CPU_OPCODE_DBVS_MATCH, expected_vs); }
static void test_dbpl_truth_table(void) { run_truth_table("DBPL", AM_CPU_OPCODE_DBPL_MATCH, expected_pl); }
static void test_dbmi_truth_table(void) { run_truth_table("DBMI", AM_CPU_OPCODE_DBMI_MATCH, expected_mi); }
static void test_dbge_truth_table(void) { run_truth_table("DBGE", AM_CPU_OPCODE_DBGE_MATCH, expected_ge); }
static void test_dblt_truth_table(void) { run_truth_table("DBLT", AM_CPU_OPCODE_DBLT_MATCH, expected_lt); }
static void test_dbgt_truth_table(void) { run_truth_table("DBGT", AM_CPU_OPCODE_DBGT_MATCH, expected_gt); }
static void test_dble_truth_table(void) { run_truth_table("DBLE", AM_CPU_OPCODE_DBLE_MATCH, expected_le); }

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0024: DBcc, 16 conditions) ===\n\n");

    test_dbcc_condition_true_falls_through_without_decrementing();
    test_dbcc_condition_false_decrements_and_branches_when_not_expired();
    test_dbcc_condition_false_falls_through_when_counter_expires();
    test_dbcc_preserves_upper_word();
    test_dbcc_extension_word_read_failure_when_condition_true();
    test_dbcc_extension_word_read_failure_when_condition_false();
    test_dbcc_targets_correct_register_only();
    test_dbcc_does_not_modify_sr();
    test_dbcc_does_not_misdecode_st_shaped_opcode();
    test_dbcc_is_deterministic_across_instances();
    test_dbra_classic_loop_terminates_after_counter_plus_one_iterations();

    test_dbt_truth_table();
    test_dbra_truth_table();
    test_dbhi_truth_table();
    test_dbls_truth_table();
    test_dbcc_truth_table();
    test_dbcs_truth_table();
    test_dbne_truth_table();
    test_dbeq_truth_table();
    test_dbvc_truth_table();
    test_dbvs_truth_table();
    test_dbpl_truth_table();
    test_dbmi_truth_table();
    test_dbge_truth_table();
    test_dblt_truth_table();
    test_dbgt_truth_table();
    test_dble_truth_table();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
