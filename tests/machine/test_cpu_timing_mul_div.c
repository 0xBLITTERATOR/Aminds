/*
 * test_cpu_timing_mul_div.c
 *
 * Host-Side Automated Validation for R0351 (Machine Timing milestone,
 * data-rollout batch B17): Table 8-4's starred MULU/MULS/DIVU/DIVS
 * residue, 43 rows - THE CAMPAIGN'S FINAL DATA BATCH. With it, all
 * 1164 dispatch rows publish and none reads UNAVAILABLE.
 *
 * THE DECISION THIS BATCH OWNED. ADR-0014 Decision 5 places DIVS/DIVU
 * in Class M, and MULS/MULU there too "unless their batch adopts the
 * documented exact formula". This batch adopts it, because the source
 * prints it in full:
 *
 *   "38+2n clocks where n is defined as: MULU: n = the number of ones
 *    in the <ea>; MULS: n = concatenate the <ea> with a zero as the LSB;
 *    n is the resultant number of 10 or 01 patterns in the 17-bit
 *    source; i.e., worst case happens when the source is $5555."
 *
 * Nothing has to be guessed, so Manifest Sec 7.3's priority order -
 * Historical Fidelity first - settles it: MULU and MULS publish EXACT
 * with n computed per execution, not a maximum. DIVU and DIVS have no
 * such formula (the source offers only "less than 10% difference
 * between the best- and worst-case timings"), so they stay Class M and
 * publish MAXIMUM.
 *
 * The arithmetic cross-check that the formula and the printed cell
 * describe the same instruction: both worst cases give n = 16, hence
 * 38 + 32 = 70, which is exactly the starred maximum the table prints.
 * MULU's worst case is $FFFF (sixteen ones); MULS's is $5555, named in
 * the source itself. Both are asserted below.
 *
 * DIVU's own Dn-source row was attached by R0326's proof set and is not
 * re-attached here; its ten memory siblings are, and R0326's own
 * comment in divu_w_finish predicted exactly that ("the ten gated-0
 * <ea> sibling forms that also reach it are masked by the dispatcher's
 * backstop until their own batch lands").
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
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

static void expect_kind(const am_cpu_t *cpu, uint16_t kind, const char *kn,
                        unsigned n, unsigned r, unsigned w, const char *what)
{
    char msg[220];
    snprintf(msg, sizeof(msg), "%s publishes %s %u(%u/%u)", what, kn, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == kind
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}
static void expect(const am_cpu_t *cpu, unsigned n, unsigned r, unsigned w, const char *what)
{ expect_kind(cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, "EXACT", n, r, w, what); }
static void expect_max(const am_cpu_t *cpu, unsigned n, unsigned r, unsigned w, const char *what)
{ expect_kind(cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, "MAXIMUM", n, r, w, what); }

static void test_mulu_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_mulu_timing\n");

    /* mulu.w dn src=0 (n=0): 38+0 + 2*0 = 38(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0x0000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w dn src=0 (n=0) executes");
    expect(&cpu, 38u, 1u, 0u, "mulu.w dn src=0 (n=0)");

    /* mulu.w ai src=0 (n=0): 38+4 + 2*0 = 42(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w ai src=0 (n=0) executes");
    expect(&cpu, 42u, 2u, 0u, "mulu.w ai src=0 (n=0)");

    /* mulu.w pi src=0 (n=0): 38+4 + 2*0 = 42(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w pi src=0 (n=0) executes");
    expect(&cpu, 42u, 2u, 0u, "mulu.w pi src=0 (n=0)");

    /* mulu.w pd src=0 (n=0): 38+6 + 2*0 = 44(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000212u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w pd src=0 (n=0) executes");
    expect(&cpu, 44u, 2u, 0u, "mulu.w pd src=0 (n=0)");

    /* mulu.w di src=0 (n=0): 38+8 + 2*0 = 46(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w di src=0 (n=0) executes");
    expect(&cpu, 46u, 3u, 0u, "mulu.w di src=0 (n=0)");

    /* mulu.w ix src=0 (n=0): 38+10 + 2*0 = 48(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w ix src=0 (n=0) executes");
    expect(&cpu, 48u, 3u, 0u, "mulu.w ix src=0 (n=0)");

    /* mulu.w aw src=0 (n=0): 38+8 + 2*0 = 46(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0210u);
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w aw src=0 (n=0) executes");
    expect(&cpu, 46u, 3u, 0u, "mulu.w aw src=0 (n=0)");

    /* mulu.w al src=0 (n=0): 38+12 + 2*0 = 50(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000210u);
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w al src=0 (n=0) executes");
    expect(&cpu, 50u, 4u, 0u, "mulu.w al src=0 (n=0)");

    /* mulu.w pcdi src=0 (n=0): 38+8 + 2*0 = 46(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    am_memory_write16(&memory, 0x00000112u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w pcdi src=0 (n=0) executes");
    expect(&cpu, 46u, 3u, 0u, "mulu.w pcdi src=0 (n=0)");

    /* mulu.w pcix src=0 (n=0): 38+10 + 2*0 = 48(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    am_memory_write16(&memory, 0x00000112u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w pcix src=0 (n=0) executes");
    expect(&cpu, 48u, 3u, 0u, "mulu.w pcix src=0 (n=0)");

    /* mulu.w imm src=0 (n=0): 38+4 + 2*0 = 42(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w imm src=0 (n=0) executes");
    expect(&cpu, 42u, 2u, 0u, "mulu.w imm src=0 (n=0)");

    /* mulu.w dn src=0xFFFF (n=16): 38 + 2*16 = 70(1/0) - WORST CASE, matches the printed maximum 70 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0xFFFFu;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w dn src=0xFFFF (n=16) executes");
    expect(&cpu, 70u, 1u, 0u, "mulu.w dn src=0xFFFF (n=16)");

    /* mulu.w dn src=0x5555 (n=8): 38 + 2*8 = 54(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0x5555u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "mulu.w dn src=0x5555 (n=8) executes");
    expect(&cpu, 54u, 1u, 0u, "mulu.w dn src=0x5555 (n=8)");

}

static void test_muls_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_muls_timing\n");

    /* muls.w dn src=0 (n=0): 38+0 + 2*0 = 38(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0x0000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w dn src=0 (n=0) executes");
    expect(&cpu, 38u, 1u, 0u, "muls.w dn src=0 (n=0)");

    /* muls.w ai src=0 (n=0): 38+4 + 2*0 = 42(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w ai src=0 (n=0) executes");
    expect(&cpu, 42u, 2u, 0u, "muls.w ai src=0 (n=0)");

    /* muls.w pi src=0 (n=0): 38+4 + 2*0 = 42(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w pi src=0 (n=0) executes");
    expect(&cpu, 42u, 2u, 0u, "muls.w pi src=0 (n=0)");

    /* muls.w pd src=0 (n=0): 38+6 + 2*0 = 44(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000212u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w pd src=0 (n=0) executes");
    expect(&cpu, 44u, 2u, 0u, "muls.w pd src=0 (n=0)");

    /* muls.w di src=0 (n=0): 38+8 + 2*0 = 46(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w di src=0 (n=0) executes");
    expect(&cpu, 46u, 3u, 0u, "muls.w di src=0 (n=0)");

    /* muls.w ix src=0 (n=0): 38+10 + 2*0 = 48(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w ix src=0 (n=0) executes");
    expect(&cpu, 48u, 3u, 0u, "muls.w ix src=0 (n=0)");

    /* muls.w aw src=0 (n=0): 38+8 + 2*0 = 46(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0210u);
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w aw src=0 (n=0) executes");
    expect(&cpu, 46u, 3u, 0u, "muls.w aw src=0 (n=0)");

    /* muls.w al src=0 (n=0): 38+12 + 2*0 = 50(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000210u);
    am_memory_write16(&memory, 0x00000210u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w al src=0 (n=0) executes");
    expect(&cpu, 50u, 4u, 0u, "muls.w al src=0 (n=0)");

    /* muls.w pcdi src=0 (n=0): 38+8 + 2*0 = 46(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    am_memory_write16(&memory, 0x00000112u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w pcdi src=0 (n=0) executes");
    expect(&cpu, 46u, 3u, 0u, "muls.w pcdi src=0 (n=0)");

    /* muls.w pcix src=0 (n=0): 38+10 + 2*0 = 48(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    am_memory_write16(&memory, 0x00000112u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w pcix src=0 (n=0) executes");
    expect(&cpu, 48u, 3u, 0u, "muls.w pcix src=0 (n=0)");

    /* muls.w imm src=0 (n=0): 38+4 + 2*0 = 42(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w imm src=0 (n=0) executes");
    expect(&cpu, 42u, 2u, 0u, "muls.w imm src=0 (n=0)");

    /* muls.w dn src=0xFFFF (n=1): 38 + 2*1 = 40(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0xFFFFu;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w dn src=0xFFFF (n=1) executes");
    expect(&cpu, 40u, 1u, 0u, "muls.w dn src=0xFFFF (n=1)");

    /* muls.w dn src=0x5555 (n=16): 38 + 2*16 = 70(1/0) - WORST CASE, matches the printed maximum 70 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULS_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0x5555u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "muls.w dn src=0x5555 (n=16) executes");
    expect(&cpu, 70u, 1u, 0u, "muls.w dn src=0x5555 (n=16)");

}

static void test_divu_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_divu_timing\n");

    /* divu.w dn: STARRED maximum 140 + Table 8-1 EA = 140(1/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000005u; /* both dividend and divisor: quotient 1, no trap */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w dn executes");
    expect_max(&cpu, 140u, 1u, 0u, "divu.w dn");

    /*
     * R0393 - THE DIVIDE-BY-ZERO ENTRY, which had no timing coverage
     * and was publishing Table 8-14's base without the "+" its row
     * carries. ADR-0014 Decision 2 specifies the split by name: "5 Zero
     * Divide 38(4/3), base, the form's own '+' EA time added by its
     * handler."
     *
     * NO ORACLE CHECKS THIS. The reference corpus contains no
     * divide-by-zero case in either family - measured: the only vector
     * address any DIVU or DIVS case reads is 12, Address Error. These
     * hand-written cases are the entire safety net, which is why both
     * a zero-EA and a non-zero-EA form are covered: a Dn-form test
     * alone passes against a handler that ignores the addend entirely.
     *
     * EXACT, not MAXIMUM: the starred maximum belongs to the division,
     * and a division by zero never performs one. Only the entry
     * happens, and Table 8-14's entry row is not starred.
     */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000014u, 0x00000400u); /* vector 5 */
    cpu.d[0] = 0x00000000u;   /* divisor zero: it traps */
    cpu.d[1] = 0x00001234u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w dn by zero traps");
    CHECK(cpu.pc == 0x00000400u, "*** it really entered the vector-5 handler");
    expect(&cpu, 38u, 4u, 3u,
           "divu.w dn zero-divide entry");

    /* divu.w ai by zero: 8-14 38(4/3) + 8-1 (An) 4(1/0) = 42(5/3) */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_AI_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000014u, 0x00000400u);
    am_memory_write16(&memory, 0x00000200u, 0x0000u);   /* divisor zero, in memory */
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0x00001234u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w ai by zero traps");
    expect(&cpu, 42u, 5u, 3u,
           "divu.w ai zero-divide entry");

    /* divu.w ai: STARRED maximum 140 + Table 8-1 EA = 144(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w ai executes");
    expect_max(&cpu, 144u, 2u, 0u, "divu.w ai");

    /* divu.w pi: STARRED maximum 140 + Table 8-1 EA = 144(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w pi executes");
    expect_max(&cpu, 144u, 2u, 0u, "divu.w pi");

    /* divu.w pd: STARRED maximum 140 + Table 8-1 EA = 146(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000212u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w pd executes");
    expect_max(&cpu, 146u, 2u, 0u, "divu.w pd");

    /* divu.w di: STARRED maximum 140 + Table 8-1 EA = 148(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w di executes");
    expect_max(&cpu, 148u, 3u, 0u, "divu.w di");

    /* divu.w ix: STARRED maximum 140 + Table 8-1 EA = 150(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w ix executes");
    expect_max(&cpu, 150u, 3u, 0u, "divu.w ix");

    /* divu.w aw: STARRED maximum 140 + Table 8-1 EA = 148(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0210u);
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w aw executes");
    expect_max(&cpu, 148u, 3u, 0u, "divu.w aw");

    /* divu.w al: STARRED maximum 140 + Table 8-1 EA = 152(4/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000210u);
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w al executes");
    expect_max(&cpu, 152u, 4u, 0u, "divu.w al");

    /* divu.w pcdi: STARRED maximum 140 + Table 8-1 EA = 148(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    am_memory_write16(&memory, 0x00000112u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w pcdi executes");
    expect_max(&cpu, 148u, 3u, 0u, "divu.w pcdi");

    /* divu.w pcix: STARRED maximum 140 + Table 8-1 EA = 150(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    am_memory_write16(&memory, 0x00000112u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w pcix executes");
    expect_max(&cpu, 150u, 3u, 0u, "divu.w pcix");

    /* divu.w imm: STARRED maximum 140 + Table 8-1 EA = 144(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divu.w imm executes");
    expect_max(&cpu, 144u, 2u, 0u, "divu.w imm");

}

static void test_divs_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_divs_timing\n");

    /* divs.w dn: STARRED maximum 158 + Table 8-1 EA = 158(1/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000005u; /* both dividend and divisor: quotient 1, no trap */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w dn executes");
    expect_max(&cpu, 158u, 1u, 0u, "divs.w dn");

    /* R0393 - DIVS's own divide-by-zero entry. Same rule, same absence
     * of any oracle; see the DIVU block above for the reasoning. */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000014u, 0x00000400u);
    cpu.d[0] = 0x00000000u;
    cpu.d[1] = 0x00001234u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w dn by zero traps");
    CHECK(cpu.pc == 0x00000400u, "*** it really entered the vector-5 handler");
    expect(&cpu, 38u, 4u, 3u,
           "divs.w dn zero-divide entry");

    /* divs.w al by zero: 8-14 38(4/3) + 8-1 (xxx).L 12(3/0) = 50(7/3),
     * the largest addend the family takes. */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_AL_MATCH | (1u << 9));
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    am_memory_write32(&memory, 0x00000014u, 0x00000400u);
    am_memory_write16(&memory, 0x00000200u, 0x0000u);
    cpu.d[1] = 0x00001234u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w al by zero traps");
    expect(&cpu, 50u, 7u, 3u,
           "divs.w al zero-divide entry");

    /*
     * R0389 - THE OVERFLOW PATH, which had no timing coverage and was
     * publishing nothing at all.
     *
     * divs_w_finish has three AM_OK exits. Two of them published; this
     * one did not, and the row's publishes_timing gate is 1, so the
     * dispatcher deliberately writes nothing behind a handler that
     * returns AM_OK. The consequence in a running machine is worse
     * than a wrong number: the field kept the PREVIOUS instruction's
     * figures, which is the stale-value failure ADR-0014 Decision 3
     * exists to make structurally impossible.
     *
     * The test therefore executes a NOP-like instruction first and
     * asserts the DIVS overflow did not leave ITS figures standing -
     * asserting the cell alone would also pass against a handler that
     * published nothing if the field happened to start empty.
     */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "a NOP runs first");
    CHECK(cpu.last_instruction_timing.n == 4u,
          "and leaves its own 4(1/0) in the field, which the next check must displace");
    am_memory_write16(&memory, cpu.pc, opcode);
    /* R0586: was no queue reset here, CC-51 - the test rewrites the word at
     * the pc the prefetch queue already holds (harness contamination, spec
     * section 8, Gate 2 change 20); the queue is emptied test-side. */
    cpu.pq_valid = 0u;
    cpu.d[0] = 0x00000001u;      /* divisor 1 */
    cpu.d[1] = 0x7FFFFFFFu;      /* dividend: quotient 0x7FFFFFFF does not fit a word */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w dn overflow executes");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** it really took the overflow path (V set)");
    CHECK(cpu.d[1] == 0x7FFFFFFFu, "and left the destination untouched, as overflow must");
    expect_max(&cpu, 158u, 1u, 0u, "divs.w dn overflow");

    /* divs.w ai: STARRED maximum 158 + Table 8-1 EA = 162(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w ai executes");
    expect_max(&cpu, 162u, 2u, 0u, "divs.w ai");

    /* divs.w pi: STARRED maximum 158 + Table 8-1 EA = 162(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000210u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w pi executes");
    expect_max(&cpu, 162u, 2u, 0u, "divs.w pi");

    /* divs.w pd: STARRED maximum 158 + Table 8-1 EA = 164(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000212u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w pd executes");
    expect_max(&cpu, 164u, 2u, 0u, "divs.w pd");

    /* divs.w di: STARRED maximum 158 + Table 8-1 EA = 166(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w di executes");
    expect_max(&cpu, 166u, 3u, 0u, "divs.w di");

    /* divs.w ix: STARRED maximum 158 + Table 8-1 EA = 168(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    cpu.a[0] = 0x00000200u;
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w ix executes");
    expect_max(&cpu, 168u, 3u, 0u, "divs.w ix");

    /* divs.w aw: STARRED maximum 158 + Table 8-1 EA = 166(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0210u);
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w aw executes");
    expect_max(&cpu, 166u, 3u, 0u, "divs.w aw");

    /* divs.w al: STARRED maximum 158 + Table 8-1 EA = 170(4/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000210u);
    am_memory_write16(&memory, 0x00000210u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w al executes");
    expect_max(&cpu, 170u, 4u, 0u, "divs.w al");

    /* divs.w pcdi: STARRED maximum 158 + Table 8-1 EA = 166(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    am_memory_write16(&memory, 0x00000112u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w pcdi executes");
    expect_max(&cpu, 166u, 3u, 0u, "divs.w pcdi");

    /* divs.w pcix: STARRED maximum 158 + Table 8-1 EA = 168(3/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x7010u); /* index D7 (=0), disp 0x10 */
    am_memory_write16(&memory, 0x00000112u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w pcix executes");
    expect_max(&cpu, 168u, 3u, 0u, "divs.w pcix");

    /* divs.w imm: STARRED maximum 158 + Table 8-1 EA = 162(2/0), kind MAXIMUM */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVS_W_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0005u);
    cpu.d[0] = 0x00000064u; /* dividend; divisor 5 -> quotient 20, no overflow */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "divs.w imm executes");
    expect_max(&cpu, 162u, 2u, 0u, "divs.w imm");

}

int main(void)
{
    printf("=== Aminds R0351 Machine Timing - Batch B17 (Table 8-4 MULU/MULS/DIVU/DIVS) verification ===\n\n");

    test_mulu_timing();
    test_muls_timing();
    test_divu_timing();
    test_divs_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
