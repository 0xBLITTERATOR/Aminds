/*
 * test_cpu_timing_movem.c
 *
 * Host-Side Automated Validation for R0347 (Machine Timing milestone,
 * data-rollout batch B13): Table 8-10's remaining 28 rows - MOVEM -
 * closing the table R0346 opened.
 *
 * THREE THINGS MAKE THIS THE MOST INVOLVED BATCH OF THE CAMPAIGN.
 *
 * 1. n, r AND w are all count-dependent. R0343's shifts computed only
 *    n; MOVEM's read and write counts scale with the register count
 *    too, so no am_cpu_timing_cell_t can hold a form. ADR-0014
 *    Decision 4 provides for the shape ("12+4n ... with n supplied by
 *    the handler, which alone knows it"); the six-coefficient
 *    am_cpu_movem_timing_t is its representation. Each form is
 *    asserted at n = 1, 8 and 16, so a wrong coefficient cannot hide
 *    behind a single count.
 *
 * 2. Two cells are NUMBERED CONVENTIONS, not transcriptions, and they
 *    publish kind CONVENTION so the difference is machine readable:
 *      X-C3  MOVEM.L M->R, (An)+     printed 12+8n(3+n/0)
 *      X-C4  MOVEM.W M->R, (d16,PC)  printed 16+4n(4n/0)
 *    R0326's frozen Sec 8.3 quarantined both and forbade attaching
 *    them until either the User's Manual page image confirms them or
 *    the batch registers a numbered convention with the proposed
 *    value. The page image could not be obtained, so the convention
 *    route was taken - see this Release's own specs and docs for the
 *    physical corroboration that made the proposed values the only
 *    coherent reading.
 *
 * 3. Every memory-to-register form documents one read more than this
 *    model performs. The MC68000's MOVEM M->R reads one word beyond
 *    the last register transferred; the transfer helpers here do not.
 *    That is a hardware behaviour, NOT S-1's instruction prefetch, so
 *    it is registered as its own disclosed simplification S-3 with
 *    exception-list entry X-P12 and its own assertion helper -
 *    reusing the S-1 helper would have misattributed the cause, the
 *    same trap R0340 avoided for TAS. Register-to-memory forms match
 *    exactly.
 *
 * NULL/argument handling, transfer order, atomicity and PC advancement
 * are covered by this project's own MOVEM suites - not duplicated here.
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

static void expect(const am_cpu_t *cpu, uint16_t kind,
                   unsigned n, unsigned r, unsigned w, const char *what)
{
    char msg[240];
    const char *kn = (kind == (uint16_t)AM_CPU_TIMING_KIND_CONVENTION) ? "CONVENTION" : "EXACT";
    snprintf(msg, sizeof(msg), "%s publishes %s %u(%u/%u)", what, kn, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == kind
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_movem_w_er_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movem_w_er_timing\n");

    /* movem.w er ai n=1: 12+4*1 = 16(4/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er ai n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "movem.w er ai n=1");

    /* movem.w er ai n=8: 12+4*8 = 44(11/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er ai n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 44u, 11u, 0u, "movem.w er ai n=8");

    /* movem.w er ai n=16: 12+4*16 = 76(19/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er ai n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 19u, 0u, "movem.w er ai n=16");

    /* movem.w er pi n=1: 12+4*1 = 16(4/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pi n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "movem.w er pi n=1");

    /* movem.w er pi n=8: 12+4*8 = 44(11/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pi n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 44u, 11u, 0u, "movem.w er pi n=8");

    /* movem.w er pi n=16: 12+4*16 = 76(19/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pi n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 19u, 0u, "movem.w er pi n=16");

    /* movem.w er di n=1: 16+4*1 = 20(5/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er di n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 5u, 0u, "movem.w er di n=1");

    /* movem.w er di n=8: 16+4*8 = 48(12/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er di n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 48u, 12u, 0u, "movem.w er di n=8");

    /* movem.w er di n=16: 16+4*16 = 80(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er di n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 20u, 0u, "movem.w er di n=16");

    /* movem.w er ix n=1: 18+4*1 = 22(5/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er ix n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 5u, 0u, "movem.w er ix n=1");

    /* movem.w er ix n=8: 18+4*8 = 50(12/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er ix n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 50u, 12u, 0u, "movem.w er ix n=8");

    /* movem.w er ix n=16: 18+4*16 = 82(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er ix n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 82u, 20u, 0u, "movem.w er ix n=16");

    /* movem.w er aw n=1: 16+4*1 = 20(5/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er aw n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 5u, 0u, "movem.w er aw n=1");

    /* movem.w er aw n=8: 16+4*8 = 48(12/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er aw n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 48u, 12u, 0u, "movem.w er aw n=8");

    /* movem.w er aw n=16: 16+4*16 = 80(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er aw n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 20u, 0u, "movem.w er aw n=16");

    /* movem.w er al n=1: 20+4*1 = 24(6/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er al n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 6u, 0u, "movem.w er al n=1");

    /* movem.w er al n=8: 20+4*8 = 52(13/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er al n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 52u, 13u, 0u, "movem.w er al n=8");

    /* movem.w er al n=16: 20+4*16 = 84(21/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er al n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 84u, 21u, 0u, "movem.w er al n=16");

    /* movem.w er pcdi n=1: 16+4*1 = 20(5/0), kind CONVENTION - X-C4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pcdi n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 20u, 5u, 0u, "movem.w er pcdi n=1");

    /* movem.w er pcdi n=8: 16+4*8 = 48(12/0), kind CONVENTION - X-C4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pcdi n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 48u, 12u, 0u, "movem.w er pcdi n=8");

    /* movem.w er pcdi n=16: 16+4*16 = 80(20/0), kind CONVENTION - X-C4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pcdi n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 80u, 20u, 0u, "movem.w er pcdi n=16");

    /* movem.w er pcix n=1: 18+4*1 = 22(5/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pcix n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 5u, 0u, "movem.w er pcix n=1");

    /* movem.w er pcix n=8: 18+4*8 = 50(12/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pcix n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 50u, 12u, 0u, "movem.w er pcix n=8");

    /* movem.w er pcix n=16: 18+4*16 = 82(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w er pcix n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 82u, 20u, 0u, "movem.w er pcix n=16");

}

static void test_movem_l_er_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movem_l_er_timing\n");

    /* movem.l er ai n=1: 12+8*1 = 20(5/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er ai n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 5u, 0u, "movem.l er ai n=1");

    /* movem.l er ai n=8: 12+8*8 = 76(19/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er ai n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 19u, 0u, "movem.l er ai n=8");

    /* movem.l er ai n=16: 12+8*16 = 140(35/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er ai n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 140u, 35u, 0u, "movem.l er ai n=16");

    /* movem.l er pi n=1: 12+8*1 = 20(5/0), kind CONVENTION - X-C3 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pi n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 20u, 5u, 0u, "movem.l er pi n=1");

    /* movem.l er pi n=8: 12+8*8 = 76(19/0), kind CONVENTION - X-C3 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pi n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 76u, 19u, 0u, "movem.l er pi n=8");

    /* movem.l er pi n=16: 12+8*16 = 140(35/0), kind CONVENTION - X-C3 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pi n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 140u, 35u, 0u, "movem.l er pi n=16");

    /* movem.l er di n=1: 16+8*1 = 24(6/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er di n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 6u, 0u, "movem.l er di n=1");

    /* movem.l er di n=8: 16+8*8 = 80(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er di n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 20u, 0u, "movem.l er di n=8");

    /* movem.l er di n=16: 16+8*16 = 144(36/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er di n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 144u, 36u, 0u, "movem.l er di n=16");

    /* movem.l er ix n=1: 18+8*1 = 26(6/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er ix n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 26u, 6u, 0u, "movem.l er ix n=1");

    /* movem.l er ix n=8: 18+8*8 = 82(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er ix n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 82u, 20u, 0u, "movem.l er ix n=8");

    /* movem.l er ix n=16: 18+8*16 = 146(36/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er ix n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 146u, 36u, 0u, "movem.l er ix n=16");

    /* movem.l er aw n=1: 16+8*1 = 24(6/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er aw n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 6u, 0u, "movem.l er aw n=1");

    /* movem.l er aw n=8: 16+8*8 = 80(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er aw n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 20u, 0u, "movem.l er aw n=8");

    /* movem.l er aw n=16: 16+8*16 = 144(36/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er aw n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 144u, 36u, 0u, "movem.l er aw n=16");

    /* movem.l er al n=1: 20+8*1 = 28(7/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er al n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 28u, 7u, 0u, "movem.l er al n=1");

    /* movem.l er al n=8: 20+8*8 = 84(21/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er al n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 84u, 21u, 0u, "movem.l er al n=8");

    /* movem.l er al n=16: 20+8*16 = 148(37/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er al n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 148u, 37u, 0u, "movem.l er al n=16");

    /* movem.l er pcdi n=1: 16+8*1 = 24(6/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pcdi n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 6u, 0u, "movem.l er pcdi n=1");

    /* movem.l er pcdi n=8: 16+8*8 = 80(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pcdi n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 20u, 0u, "movem.l er pcdi n=8");

    /* movem.l er pcdi n=16: 16+8*16 = 144(36/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pcdi n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 144u, 36u, 0u, "movem.l er pcdi n=16");

    /* movem.l er pcix n=1: 18+8*1 = 26(6/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pcix n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 26u, 6u, 0u, "movem.l er pcix n=1");

    /* movem.l er pcix n=8: 18+8*8 = 82(20/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pcix n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 82u, 20u, 0u, "movem.l er pcix n=8");

    /* movem.l er pcix n=16: 18+8*16 = 146(36/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l er pcix n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 146u, 36u, 0u, "movem.l er pcix n=16");

}

static void test_movem_w_re_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movem_w_re_timing\n");

    /* movem.w re ai n=1: 8+4*1 = 12(2/1), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ai n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "movem.w re ai n=1");

    /* movem.w re ai n=8: 8+4*8 = 40(2/8), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ai n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 40u, 2u, 8u, "movem.w re ai n=8");

    /* movem.w re ai n=16: 8+4*16 = 72(2/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ai n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 72u, 2u, 16u, "movem.w re ai n=16");

    /* movem.w re pd n=1: 8+4*1 = 12(2/1), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re pd n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "movem.w re pd n=1");

    /* movem.w re pd n=8: 8+4*8 = 40(2/8), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re pd n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 40u, 2u, 8u, "movem.w re pd n=8");

    /* movem.w re pd n=16: 8+4*16 = 72(2/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re pd n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 72u, 2u, 16u, "movem.w re pd n=16");

    /* movem.w re di n=1: 12+4*1 = 16(3/1), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re di n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "movem.w re di n=1");

    /* movem.w re di n=8: 12+4*8 = 44(3/8), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re di n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 44u, 3u, 8u, "movem.w re di n=8");

    /* movem.w re di n=16: 12+4*16 = 76(3/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re di n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 3u, 16u, "movem.w re di n=16");

    /* movem.w re ix n=1: 14+4*1 = 18(3/1), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ix n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "movem.w re ix n=1");

    /* movem.w re ix n=8: 14+4*8 = 46(3/8), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ix n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 46u, 3u, 8u, "movem.w re ix n=8");

    /* movem.w re ix n=16: 14+4*16 = 78(3/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ix n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 78u, 3u, 16u, "movem.w re ix n=16");

    /* movem.w re aw n=1: 12+4*1 = 16(3/1), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re aw n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "movem.w re aw n=1");

    /* movem.w re aw n=8: 12+4*8 = 44(3/8), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re aw n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 44u, 3u, 8u, "movem.w re aw n=8");

    /* movem.w re aw n=16: 12+4*16 = 76(3/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re aw n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 3u, 16u, "movem.w re aw n=16");

    /* movem.w re al n=1: 16+4*1 = 20(4/1), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re al n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "movem.w re al n=1");

    /* movem.w re al n=8: 16+4*8 = 48(4/8), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re al n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 48u, 4u, 8u, "movem.w re al n=8");

    /* movem.w re al n=16: 16+4*16 = 80(4/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re al n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 4u, 16u, "movem.w re al n=16");

}

static void test_movem_l_re_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movem_l_re_timing\n");

    /* movem.l re ai n=1: 8+8*1 = 16(2/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ai n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 2u, "movem.l re ai n=1");

    /* movem.l re ai n=8: 8+8*8 = 72(2/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ai n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 72u, 2u, 16u, "movem.l re ai n=8");

    /* movem.l re ai n=16: 8+8*16 = 136(2/32), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ai n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 136u, 2u, 32u, "movem.l re ai n=16");

    /* movem.l re pd n=1: 8+8*1 = 16(2/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    cpu.a[0] = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re pd n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 2u, "movem.l re pd n=1");

    /* movem.l re pd n=8: 8+8*8 = 72(2/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    cpu.a[0] = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re pd n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 72u, 2u, 16u, "movem.l re pd n=8");

    /* movem.l re pd n=16: 8+8*16 = 136(2/32), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    cpu.a[0] = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re pd n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 136u, 2u, 32u, "movem.l re pd n=16");

    /* movem.l re di n=1: 12+8*1 = 20(3/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re di n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 2u, "movem.l re di n=1");

    /* movem.l re di n=8: 12+8*8 = 76(3/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re di n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 3u, 16u, "movem.l re di n=8");

    /* movem.l re di n=16: 12+8*16 = 140(3/32), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re di n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 140u, 3u, 32u, "movem.l re di n=16");

    /* movem.l re ix n=1: 14+8*1 = 22(3/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ix n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 3u, 2u, "movem.l re ix n=1");

    /* movem.l re ix n=8: 14+8*8 = 78(3/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ix n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 78u, 3u, 16u, "movem.l re ix n=8");

    /* movem.l re ix n=16: 14+8*16 = 142(3/32), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ix n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 142u, 3u, 32u, "movem.l re ix n=16");

    /* movem.l re aw n=1: 12+8*1 = 20(3/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re aw n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 2u, "movem.l re aw n=1");

    /* movem.l re aw n=8: 12+8*8 = 76(3/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re aw n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 76u, 3u, 16u, "movem.l re aw n=8");

    /* movem.l re aw n=16: 12+8*16 = 140(3/32), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re aw n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 140u, 3u, 32u, "movem.l re aw n=16");

    /* movem.l re al n=1: 16+8*1 = 24(4/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re al n=1 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 4u, 2u, "movem.l re al n=1");

    /* movem.l re al n=8: 16+8*8 = 80(4/16), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re al n=8 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 80u, 4u, 16u, "movem.l re al n=8");

    /* movem.l re al n=16: 16+8*16 = 144(4/32), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0xFFFFu); /* register mask */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re al n=16 executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 144u, 4u, 32u, "movem.l re al n=16");

}

int main(void)
{
    printf("=== Aminds R0347 Machine Timing - Batch B13 (Table 8-10 MOVEM) verification ===\n\n");

    test_movem_w_er_timing();
    test_movem_l_er_timing();
    test_movem_w_re_timing();
    test_movem_l_re_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
