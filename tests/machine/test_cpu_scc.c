/*
 * test_cpu_scc.c
 *
 * Host-Side Automated Validation for the sixteen Scc (Set according
 * to Condition) mnemonics (R0023 - CPU Program Control): ST, SF, SHI,
 * SLS, SCC, SCS, SNE, SEQ, SVC, SVS, SPL, SMI, SGE, SLT, SGT, SLE.
 * One file for all sixteen, mirroring R0021's own Bcc bundling: one
 * shared mechanism (resolve_scc), each contributing only its own
 * one-line condition test. Same tiny dependency-free [PASS]/[FAIL]
 * style as every prior test_cpu_*.c file. NULL/uninitialized-argument
 * handling is opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * Scc reads Memory not at all (Dn-direct only, single fixed-length
 * instruction, no extension words) - the simplest instruction shape
 * the Program Control family has. Generic mechanism coverage (partial-
 * width preserve, register isolation, sr preservation, misdecode
 * regression) is exercised once via SEQ as a representative condition.
 * What is NOT shared, and therefore gets its own FULL exhaustive
 * coverage per mnemonic, is each condition's own boolean formula -
 * the same "correctness over speed" priority R0021's own truth tables
 * already applied, extended here to all SIXTEEN conditions (Scc has
 * two more real variants than Bcc: T and F, BRA/BSR's own reserved
 * slots in Bcc's opcode space).
 *
 * See releases/R0023_CPU_Program_Control_Scc/specs/scc_semantics.md.
 *
 * R0024 note: test_scc_does_not_misdecode_dbt_shaped_opcode was
 * UPDATED (not deleted) that Release: 0x50C8 was this file's own "not
 * yet implemented" misdecode-regression opcode, now DBT's own real
 * opcode. Same planned-correction category as every prior occurrence
 * this session. See
 * releases/R0024_CPU_Program_Control_Dbcc/specs/dbcc_semantics.md.
 */
#include "aminds/am_cpu.h"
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

/* DBT-shaped opcode (cccc=0000, reg=0): 0x50C8. R0023 predicted this
 * would need correcting once DBcc was implemented (R0024) - this is
 * now DBT's own real opcode. DBcc's own opmode-11 slot (bits7-3=11001)
 * differs from Scc's own (bits7-3=11000) by exactly one bit (bit3) -
 * the corrected test below confirms it is decoded as DBT's own real
 * effect, not misdecoded as ST. */
#define OPCODE_DBT_SHAPE ((uint16_t)0x50C8u)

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

static uint16_t scc_opcode(uint16_t match, unsigned reg)
{
    return (uint16_t)(match | reg);
}

/* ===================== Generic mechanism (via SEQ) ===================== */

static void test_scc_sets_low_byte_to_0xff_when_true(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_sets_low_byte_to_0xff_when_true\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_Z; /* SEQ's condition holds */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SEQ returns AM_OK");
    CHECK((cpu.d[0] & 0xFFu) == 0xFFu, "D0's low byte is set to 0xFF: condition held");
}

static void test_scc_sets_low_byte_to_0x00_when_false(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_sets_low_byte_to_0x00_when_false\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* Z clear: SEQ's condition does not hold */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "D0's low byte is set to 0x00: condition failed");
}

static void test_scc_preserves_upper_three_bytes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_preserves_upper_three_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_Z;
    cpu.d[0] = 0xBEEFBE00u; /* distinctive poison in the upper 3 bytes */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xBEEFBEFFu,
          "the upper 3 bytes survive byte-for-byte; only the low byte changes (0x00 -> 0xFF)");
}

static void test_scc_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 5));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.sr |= AM_CPU_SR_Z; /* poison_registers doesn't touch sr */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD00FFu, "D5's low byte receives the set-byte result, upper preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_scc_advances_pc_by_exactly_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_advances_pc_by_exactly_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 0));
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word, unlike Bcc's own word form");
}

static void test_scc_does_not_modify_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_scc_does_not_modify_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 0));
    cpu.pc = 0x00000010u;
    poisoned_sr = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK
                              | AM_CPU_SR_X | AM_CPU_SR_Z);
    cpu.sr = poisoned_sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr,
          "sr is BYTE-IDENTICAL before and after - Scc READS the CCR but writes none of it");
}

static void test_st_always_sets_regardless_of_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_st_always_sets_regardless_of_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_ST_MATCH, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* every real condition would be false with sr=0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0xFFu, "ST always sets 0xFF, regardless of sr's own N/Z/V/C bits");
}

static void test_sf_always_clears_regardless_of_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sf_always_clears_regardless_of_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SF_MATCH, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C); /* every flag set */
    cpu.d[0] = 0x000000FFu; /* pre-set, to prove SF actively clears it rather than leaving it */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "SF always clears to 0x00, regardless of sr's own N/Z/V/C bits");
}

static void test_scc_does_not_misdecode_dbt_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_does_not_misdecode_dbt_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_DBT_SHAPE);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u; /* DBT never decrements - D0 must survive completely untouched */

    /* R0024 correction: 0x50C8 is DBT's own real opcode now, not a
     * rejected shape - confirmed from Scc's own test file too, not
     * just test_cpu_dbcc.c's own dedicated suite. DBT (cccc=0000, T)
     * always terminates: it never branches and never decrements,
     * regardless of the (here, zero-valued default) extension word. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "0x50C8 is DBT's own real opcode (bits7-3=11001, DBcc's own marker), not rejected");
    CHECK(cpu.pc == 0x00000014u, "pc = base(0x12) + 2 = 0x14: DBT always falls through, never branches");
    CHECK(cpu.d[0] == 0x12345678u, "D0 is completely unchanged - DBT's condition (T) always holds, so it never decrements");
}

static void test_scc_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_scc_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 3));
    am_memory_write16(&memory_b, 0x00000010u, scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, 3));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.sr = AM_CPU_SR_Z;
    cpu_b.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SEQ with identical starting state are byte-for-byte identical");
}

static void test_scc_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_scc_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    cpu_a.sr = AM_CPU_SR_Z;
    cpu_b.sr = AM_CPU_SR_Z;
    for (i = 0; i < 4; i++) {
        uint16_t op = scc_opcode(AM_CPU_OPCODE_SEQ_MATCH, (unsigned)i);
        am_memory_write16(&memory_a, 0x00000010u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000010u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000010u + 8u, "pc advances by exactly 2*N after N SEQ instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SEQ sequence twice is reproducible");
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
                    uint8_t expected_byte;

                    am_cpu_init(&cpu);
                    am_memory_init(&memory);
                    am_memory_write16(&memory, 0x00000010u, scc_opcode(match, 0));
                    cpu.pc = 0x00000010u;
                    if (n) { sr |= AM_CPU_SR_N; }
                    if (z) { sr |= AM_CPU_SR_Z; }
                    if (v) { sr |= AM_CPU_SR_V; }
                    if (c) { sr |= AM_CPU_SR_C; }
                    cpu.sr = sr;

                    want_true = expected(n, z, v, c);
                    expected_byte = want_true ? 0xFFu : 0x00u;

                    am_cpu_execute_instruction(&cpu, &memory);

                    printf("  N=%d Z=%d V=%d C=%d -> %s\n", n, z, v, c, want_true ? "0xFF" : "0x00");
                    CHECK((cpu.d[0] & 0xFFu) == expected_byte,
                          "set-byte outcome matches the independently-computed condition formula");
                }
            }
        }
    }
}

static void test_st_truth_table(void) { run_truth_table("ST", AM_CPU_OPCODE_ST_MATCH, expected_t); }
static void test_sf_truth_table(void) { run_truth_table("SF", AM_CPU_OPCODE_SF_MATCH, expected_f); }
static void test_shi_truth_table(void) { run_truth_table("SHI", AM_CPU_OPCODE_SHI_MATCH, expected_hi); }
static void test_sls_truth_table(void) { run_truth_table("SLS", AM_CPU_OPCODE_SLS_MATCH, expected_ls); }
static void test_scc_truth_table(void) { run_truth_table("SCC", AM_CPU_OPCODE_SCC_MATCH, expected_cc); }
static void test_scs_truth_table(void) { run_truth_table("SCS", AM_CPU_OPCODE_SCS_MATCH, expected_cs); }
static void test_sne_truth_table(void) { run_truth_table("SNE", AM_CPU_OPCODE_SNE_MATCH, expected_ne); }
static void test_seq_truth_table(void) { run_truth_table("SEQ", AM_CPU_OPCODE_SEQ_MATCH, expected_eq); }
static void test_svc_truth_table(void) { run_truth_table("SVC", AM_CPU_OPCODE_SVC_MATCH, expected_vc); }
static void test_svs_truth_table(void) { run_truth_table("SVS", AM_CPU_OPCODE_SVS_MATCH, expected_vs); }
static void test_spl_truth_table(void) { run_truth_table("SPL", AM_CPU_OPCODE_SPL_MATCH, expected_pl); }
static void test_smi_truth_table(void) { run_truth_table("SMI", AM_CPU_OPCODE_SMI_MATCH, expected_mi); }
static void test_sge_truth_table(void) { run_truth_table("SGE", AM_CPU_OPCODE_SGE_MATCH, expected_ge); }
static void test_slt_truth_table(void) { run_truth_table("SLT", AM_CPU_OPCODE_SLT_MATCH, expected_lt); }
static void test_sgt_truth_table(void) { run_truth_table("SGT", AM_CPU_OPCODE_SGT_MATCH, expected_gt); }
static void test_sle_truth_table(void) { run_truth_table("SLE", AM_CPU_OPCODE_SLE_MATCH, expected_le); }


/* ---------------------------------------------------------------- */
/* R0368: Scc with a MEMORY destination.                             */
/*                                                                   */
/* Table 8-6 gives ONE cell, 8(1/1)+, for Byte/False AND Byte/True   */
/* alike - the memory form writes its byte either way, so unlike the */
/* register form nothing but the value written is outcome-dependent. */
/* These tests assert that asymmetry directly, because getting it    */
/* wrong is invisible in the register form.                          */
/* ---------------------------------------------------------------- */

static void test_scc_memory_writes_ff_when_condition_holds(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0x00u;

    printf("test_scc_memory_writes_ff_when_condition_holds\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SEQ_AI_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    cpu.sr = AM_CPU_SR_Z; /* SEQ's condition holds */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SEQ (A3) returns AM_OK");
    CHECK(am_memory_read8(&memory, 0x00000200u, &byte) == AM_OK, "destination byte readable");
    CHECK(byte == 0xFFu, "the destination byte is 0xFF: condition held");
    CHECK(cpu.pc == 0x00000012u, "pc advanced by the opcode word only");
}

static void test_scc_memory_writes_00_when_condition_fails(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0xAAu;

    printf("test_scc_memory_writes_00_when_condition_fails\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write8(&memory, 0x00000200u, 0xAAu);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SEQ_AI_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    cpu.sr = 0u; /* SEQ's condition fails */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SEQ (A3) returns AM_OK");
    CHECK(am_memory_read8(&memory, 0x00000200u, &byte) == AM_OK, "destination byte readable");
    CHECK(byte == 0x00u,
          "the destination byte is written 0x00, NOT left alone: the memory "
          "form writes on both outcomes");
}

static void test_scc_memory_writes_exactly_one_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before = 0u;
    uint8_t after = 0u;

    printf("test_scc_memory_writes_exactly_one_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write8(&memory, 0x00000201u, 0x5Au); /* the neighbour */
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_ST_AI_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;

    CHECK(am_memory_read8(&memory, 0x00000201u, &before) == AM_OK, "neighbour readable");
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ST (A3) returns AM_OK");
    CHECK(am_memory_read8(&memory, 0x00000201u, &after) == AM_OK, "neighbour still readable");
    CHECK(after == 0x5Au && before == 0x5Au, "the adjacent byte is untouched");
}

static void test_scc_memory_absolute_long_reaches_its_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0u;

    printf("test_scc_memory_absolute_long_reaches_its_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* SCC (xxx).L - the exact encoding MicroCoreLabs' MCL68 suite uses. */
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_SCC_AL_MATCH);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0300u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* C clear: SCC (carry clear) holds */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SCC (xxx).L returns AM_OK");
    CHECK(am_memory_read8(&memory, 0x00000300u, &byte) == AM_OK, "destination byte readable");
    CHECK(byte == 0xFFu, "the absolute long destination byte is 0xFF");
    CHECK(cpu.pc == 0x00000016u, "pc advanced past both address words");
}

static void test_scc_memory_predecrement_updates_the_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte = 0u;

    printf("test_scc_memory_predecrement_updates_the_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_ST_PD_MATCH | 4u));
    cpu.pc = 0x00000010u;
    cpu.a[4] = 0x00000201u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ST -(A4) returns AM_OK");
    CHECK(cpu.a[4] == 0x00000200u, "A4 predecremented by one for a byte operand");
    CHECK(am_memory_read8(&memory, 0x00000200u, &byte) == AM_OK, "destination readable");
    CHECK(byte == 0xFFu, "the byte landed at the decremented address");
}

static void test_scc_memory_leaves_every_flag_alone(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t sr_before;

    printf("test_scc_memory_leaves_every_flag_alone\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SF_AI_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    cpu.sr = (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);
    sr_before = cpu.sr;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF (A3) returns AM_OK");
    CHECK(cpu.sr == sr_before, "Scc writes no condition code, at any destination");
}

static void test_scc_memory_rows_do_not_swallow_dbcc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_memory_rows_do_not_swallow_dbcc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* 0x54C8 is DBCC D0,<disp> - mode 001, which shares Scc's ten
     * leading bits. R0368's masks are narrow precisely so that no Scc
     * row covers mode 001; if one did, this would decode as an Scc
     * writing through an address register and the displacement word
     * would never be consumed. */
    am_memory_write16(&memory, 0x00000010u, 0x54C8u);
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 3u;
    cpu.sr = AM_CPU_SR_C; /* CC false, so DBcc decrements and branches */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "0x54C8 executes");
    CHECK((cpu.d[0] & 0xFFFFu) == 2u, "D0's low word was DECREMENTED: this is DBCC, not Scc");
    CHECK(cpu.pc == 0x00000016u, "pc followed DBcc's displacement, not Scc's length");
}

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0023: Scc, 16 conditions) ===\n\n");

    test_scc_memory_writes_ff_when_condition_holds();
    test_scc_memory_writes_00_when_condition_fails();
    test_scc_memory_writes_exactly_one_byte();
    test_scc_memory_absolute_long_reaches_its_address();
    test_scc_memory_predecrement_updates_the_address_register();
    test_scc_memory_leaves_every_flag_alone();
    test_scc_memory_rows_do_not_swallow_dbcc();
    test_scc_sets_low_byte_to_0xff_when_true();
    test_scc_sets_low_byte_to_0x00_when_false();
    test_scc_preserves_upper_three_bytes();
    test_scc_targets_correct_register_only();
    test_scc_advances_pc_by_exactly_two();
    test_scc_does_not_modify_sr();
    test_st_always_sets_regardless_of_sr();
    test_sf_always_clears_regardless_of_sr();
    test_scc_does_not_misdecode_dbt_shaped_opcode();
    test_scc_is_deterministic_across_instances();
    test_scc_repeated_n_times_is_reproducible();

    test_st_truth_table();
    test_sf_truth_table();
    test_shi_truth_table();
    test_sls_truth_table();
    test_scc_truth_table();
    test_scs_truth_table();
    test_sne_truth_table();
    test_seq_truth_table();
    test_svc_truth_table();
    test_svs_truth_table();
    test_spl_truth_table();
    test_smi_truth_table();
    test_sge_truth_table();
    test_slt_truth_table();
    test_sgt_truth_table();
    test_sle_truth_table();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
