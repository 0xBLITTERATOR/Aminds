/*
 * bench_dispatch_cost.c
 *
 * The benchmark that produced ADR-0018's cost model, committed with
 * R0365 so the fit can be RE-RUN rather than believed (Gate 2, pass 1
 * condition 10 and pass 2's Reproducibility finding: the ADR's first
 * issue quoted a least-squares fit at R^2 ~ 0.998 whose measuring
 * program was not in the repository).
 *
 * NOT A TEST. It asserts nothing, it is wired to no `add_test`, and it
 * is deliberately NOT part of `verify` - a timing measurement is not a
 * pass/fail gate and must never be able to fail a build because a host
 * was busy. Build it with `cmake --build build --target bench_dispatch_cost`
 * and run it yourself.
 *
 * BUILD IT OPTIMISED OR THROW THE NUMBERS AWAY. R0363 measured a 5.3x
 * factor between this repository's default Debug build and Release on
 * one workload and 5.1x on another. This program refuses to print its
 * headline fit without stating which build produced it, exactly as
 * R0362's harness was made to do.
 *
 * WHAT IT MEASURES, in three parts:
 *
 *   1. PER-OPCODE EXECUTION COST AT KNOWN TABLE DEPTHS, over 23 points,
 *      2,000,000 iterations each, and the least-squares fit through
 *      them. Under the linear scan this fit is the whole argument for
 *      ADR-0018: cost(row) = intercept + slope x row, where the
 *      intercept is the real work and everything above it is search.
 *      Two independent hosts produced
 *          13.0 ns + 0.5200 ns x row   R^2 = 0.99812
 *          10.3 ns + 0.4232 ns x row   R^2 = 0.99771
 *      AFTER R0365 THE SLOPE COLLAPSES TO ~0 AND THE FIT BECOMES
 *      MEANINGLESS AS A FIT - which is the result, not a defect: the
 *      per-opcode column goes flat at ~11-14 ns at every depth. To
 *      reproduce the pre-change fit, build this file against the
 *      commit before R0365; it compiles unchanged there except that
 *      part 3 has nothing to measure.
 *
 *   2. THE OPCODE-FETCH PATH, 20,000,000 iterations per posture. This
 *      is the measurement whose earlier version was WRONG and is the
 *      most consequential correction Gate 2 made: 3.1 ns was measured
 *      with NO BUS ATTACHED. In the posture the machine actually runs
 *      in - bus attached, ADR-0015 charging every access -
 *      am_memory_read16 costs ~10.4 ns, and after R0365 it is ~90% of
 *      what an instruction costs. All three postures are printed side
 *      by side so the difference cannot be misread again.
 *
 *   3. THE INDEX BUILD ITSELF: build time (best of 5 cold builds),
 *      footprint, and the cost of a guarded re-entry - the case
 *      test_cpu_move_matrix.c exercises 65,536 times in a loop.
 *
 * HOST-CLOCK DISCLOSURE, which the ADR's first issue omitted. On the
 * host these figures were taken on - a 4-vCPU aarch64 Linux VM on
 * Apple silicon - the only clock is a 24 MHz architected counter, i.e.
 * 41.7 ns per tick. A 13 ns intercept is a THIRD of one tick and is
 * recoverable only by averaging: that is why the iteration counts
 * below are in the millions and are named in the output.
 *
 * WHY IT INCLUDES THE TRANSLATION UNIT: it needs k_opcode_table to
 * report each opcode's row depth, and dispatch_index_build to time it.
 * Both are file-static, and measurement machinery does not justify new
 * public API (Manifest Sec 15.7, and the precedent R0361 set).
 *
 * TWO MEASUREMENT DEFECTS FOUND AND FIXED IN R0365's GATE 3, recorded
 * here rather than silently corrected, because the version this file
 * descends from is the one that produced the ADR's published figures.
 *
 *   (a) A7 WAS NOT RESET BETWEEN ITERATIONS. Only pc was. Any opcode
 *       that pushes or pops therefore walked A7 through megabytes of
 *       address space over 2,000,000 iterations - out of chip RAM and
 *       into unmapped space, which is UNCONDITIONED and therefore
 *       CHEAPER - and reported that walk as its cost. It made ILLEGAL
 *       read 51.9 ns or 15.7 ns from nothing but which opcode had run
 *       before it. With A7 restored each iteration it settles at its
 *       true 61.9 ns, which is six bus-charged cycles at ~10.4 ns:
 *       the vector fetch, the three-word Group-1 frame, and the fetch.
 *       So the old figures UNDER-reported. Both A7 and pc are now
 *       restored each iteration, and the empty-loop line below does the
 *       same two stores so it stays a comparable baseline. THE ADR'S
 *       OWN SIX FITTED POINTS ARE UNAFFECTED - MOVE, NOP, SUBQ, BNE and
 *       the unimplemented walk are all stack-neutral - which is why the
 *       defect survived Gate 2 without corrupting a published number.
 *   (b) THE FIRST POINT MEASURED PAID A WARM-UP PENALTY. The same
 *       opcode read 22.59 ns first in the list and 14.13 ns last -
 *       host frequency ramp, not dispatch. A full discard pass over
 *       every point now runs before any figure is kept.
 */
#define _POSIX_C_SOURCE 199309L

#include "../../src/machine/am_cpu.c"

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* --- iteration counts, named so the averaging is not a hidden fact --- */
#define ITERATIONS_DISPATCH   2000000ul
#define ITERATIONS_WARMUP       10000ul
#define ITERATIONS_MEMORY    20000000ul
#define ITERATIONS_REENTRY   10000000ul
#define BUILD_REPEATS               5

#define CODE_AT 0x00002000u

/* Restored before EVERY iteration together with pc - see defect (a) in
 * the header. $00070000 is the initial SSP the reset image below sets. */
#define STACK_TOP 0x00070000u

static am_machine_t g_machine;
static am_memory_t g_unbused;
static volatile uint32_t g_sink32;
static volatile uint16_t g_sink16;

static double now_seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

/* The row a linear first-match scan would reach, 0-based; ROWS when no
 * row matches (i.e. the full scan was walked). */
static size_t row_of(uint16_t opcode)
{
    size_t rows = sizeof(k_opcode_table) / sizeof(k_opcode_table[0]);
    size_t i;

    for (i = 0; i < rows; i++) {
        if ((uint16_t)(opcode & k_opcode_table[i].mask) == k_opcode_table[i].match) {
            return i;
        }
    }
    return rows;
}

static double bench_opcode(uint16_t opcode, am_status_t *out_status)
{
    unsigned long i;
    double t0;
    double t1;
    am_status_t status = AM_OK;

    am_memory_storage_write16(&g_machine.memory, CODE_AT, opcode);
    am_memory_storage_write16(&g_machine.memory, CODE_AT + 2u, 0x0000u);
    am_memory_storage_write16(&g_machine.memory, CODE_AT + 4u, 0x0000u);

    for (i = 0ul; i < ITERATIONS_WARMUP; i++) {
        am_cpu_set_a7(&g_machine.cpu, STACK_TOP);
        g_machine.cpu.pc = CODE_AT;
        status = am_cpu_execute_instruction(&g_machine.cpu, &g_machine.memory);
    }
    t0 = now_seconds();
    for (i = 0ul; i < ITERATIONS_DISPATCH; i++) {
        am_cpu_set_a7(&g_machine.cpu, STACK_TOP);
        g_machine.cpu.pc = CODE_AT;
        status = am_cpu_execute_instruction(&g_machine.cpu, &g_machine.memory);
    }
    t1 = now_seconds();
    *out_status = status;
    return (t1 - t0) / (double)ITERATIONS_DISPATCH * 1e9;
}

static double bench_empty_loop(void)
{
    unsigned long i;
    double t0;
    double t1;

    t0 = now_seconds();
    for (i = 0ul; i < ITERATIONS_DISPATCH; i++) {
        am_cpu_set_a7(&g_machine.cpu, STACK_TOP);
        g_machine.cpu.pc = CODE_AT;
        g_sink32 += g_machine.cpu.pc;
    }
    t1 = now_seconds();
    return (t1 - t0) / (double)ITERATIONS_DISPATCH * 1e9;
}

static double bench_read16(am_memory_t *memory, int timed)
{
    unsigned long i;
    double t0;
    double t1;
    uint16_t value = 0u;

    for (i = 0ul; i < 1000000ul; i++) {
        if (timed) {
            am_memory_read16(memory, CODE_AT, &value);
        } else {
            am_memory_storage_read16(memory, CODE_AT, &value);
        }
    }
    t0 = now_seconds();
    for (i = 0ul; i < ITERATIONS_MEMORY; i++) {
        if (timed) {
            am_memory_read16(memory, CODE_AT, &value);
        } else {
            am_memory_storage_read16(memory, CODE_AT, &value);
        }
        g_sink16 = (uint16_t)(g_sink16 + value);
    }
    t1 = now_seconds();
    return (t1 - t0) / (double)ITERATIONS_MEMORY * 1e9;
}

struct point {
    const char *name;
    uint16_t opcode;
};

/* The 23 points. Chosen to span the table's whole depth - the shallowest
 * hot row to a walk of the whole table - not to flatter any conclusion.
 * (R0401: this said "a full 1,394-row walk". The table held 1,394 rows
 * at R0365 and holds more now; the point was always "the deepest walk
 * there is", which does not need a number to say.) */
static const struct point k_points[23] = {
    { "MOVE.L D0,D0",   0x2000u },
    { "MOVE.B D0,D0",   0x1000u },
    { "NOP",            0x4E71u },
    { "MOVEQ #1,D0",    0x7001u },
    { "CLR.L D0",       0x4280u },
    { "NOT.L D0",       0x4680u },
    { "SWAP D0",        0x4840u },
    { "EXT.W D0",       0x4880u },
    { "ADD.L D1,D0",    0xD081u },
    { "SUB.L D1,D0",    0x9081u },
    { "ADDQ.L #1,D0",   0x5280u },
    { "SUBQ.L #1,D0",   0x5380u },
    { "TST.L D0",       0x4A80u },
    { "ASL.L #1,D0",    0xE380u },
    { "LSR.L #1,D0",    0xE288u },
    { "ST D0",          0x50C0u },
    { "SF D0",          0x51C0u },
    { "BNE.S +2",       0x6602u },
    { "BRA.S +2",       0x6002u },
    { "RTS",            0x4E75u },
    { "ILLEGAL",        0x4AFCu },
    { "unimpl 0x4E7B",  0x4E7Bu },
    { "unimpl 0xFFFF",  0xFFFFu }
};

int main(void)
{
    /* A minimal ROM image: initial SSP $00078000, initial pc $00002000,
     * so am_machine_reset performs the historical boot and leaves a
     * composed, BUS-ATTACHED machine - the posture that matters. */
    static const unsigned char k_reset_vectors[8] = {
        0x00u, 0x07u, 0x80u, 0x00u, 0x00u, 0x00u, 0x20u, 0x00u
    };
    double depth[23];
    double cost[23];
    double sum_x = 0.0;
    double sum_y = 0.0;
    double sum_xx = 0.0;
    double sum_xy = 0.0;
    double mean_y;
    double slope;
    double intercept;
    double ss_residual = 0.0;
    double ss_total = 0.0;
    double best_build = 1e9;
    double t0;
    double t1;
    size_t rows = sizeof(k_opcode_table) / sizeof(k_opcode_table[0]);
    unsigned k;
    int repeat;
    unsigned long i;

    printf("=== R0365 / ADR-0018 dispatch cost benchmark ===\n\n");
#if defined(__OPTIMIZE__) && defined(NDEBUG)
    printf("build: OPTIMISED, NDEBUG - the posture these numbers mean anything in\n");
#else
    printf("build: UNOPTIMISED and/or assertions enabled. THE NUMBERS BELOW ARE\n"
           "       A FACT ABOUT COMPILER FLAGS, NOT ABOUT THE MODEL (R0363).\n");
#endif
    printf("iterations: %lu per opcode (after %lu warm-up), %lu per memory "
           "posture,\n            %lu per guarded re-entry, %d cold index builds\n\n",
           ITERATIONS_DISPATCH, ITERATIONS_WARMUP, ITERATIONS_MEMORY,
           ITERATIONS_REENTRY, BUILD_REPEATS);

    if (am_machine_init(&g_machine) != AM_OK) {
        printf("am_machine_init failed\n");
        return 1;
    }
    if (am_memory_load_rom(&g_machine.memory, k_reset_vectors,
                           sizeof(k_reset_vectors)) != AM_OK) {
        printf("am_memory_load_rom failed\n");
        return 1;
    }
    if (am_machine_reset(&g_machine) != AM_OK) {
        printf("am_machine_reset failed\n");
        return 1;
    }
    if (am_memory_set_overlay(&g_machine.memory, 0) != AM_OK) {
        printf("am_memory_set_overlay failed\n");
        return 1;
    }
    g_machine.cpu.sr = (uint16_t)(g_machine.cpu.sr | AM_CPU_SR_SUPERVISOR);
    for (k = 0u; k < 8u; k++) {
        g_machine.cpu.d[k] = 1u;
    }
    am_cpu_set_a7(&g_machine.cpu, 0x00070000u);
    /* a plausible return address, so RTS is a real dispatch and not a fault */
    am_memory_write32(&g_machine.memory, 0x00070000u, CODE_AT);

    /* --- 1. per-opcode cost at known depths, and the fit ------------- */
    printf("1. per-opcode execution cost (bus attached), %lu iterations each\n",
           ITERATIONS_DISPATCH);
    printf("   empty-loop overhead: %.3f ns\n", bench_empty_loop());
    /* A full DISCARD pass over every point before any figure is kept -
     * see defect (b) in the header. */
    for (k = 0u; k < 23u; k++) {
        am_status_t discarded = AM_OK;
        (void)bench_opcode(k_points[k].opcode, &discarded);
    }
    printf("   %-16s %-7s %-7s %10s  %s\n", "opcode", "word", "row", "ns", "status");
    for (k = 0u; k < 23u; k++) {
        am_status_t status = AM_OK;
        size_t row = row_of(k_points[k].opcode);
        double ns = bench_opcode(k_points[k].opcode, &status);

        /* A no-row opcode is charged the FULL table depth: that is
         * literally how far the linear scan walked before giving up.
         * The assignment is disclosed rather than silent. */
        depth[k] = (double)((row == rows) ? rows : (row + 1u));
        cost[k] = ns;
        if (row == rows) {
            printf("   %-16s 0x%04X %-7s %10.2f  st=%d\n", k_points[k].name,
                   k_points[k].opcode, "none", ns, (int)status);
        } else {
            printf("   %-16s 0x%04X %-7zu %10.2f  st=%d\n", k_points[k].name,
                   k_points[k].opcode, row + 1u, ns, (int)status);
        }
    }
    for (k = 0u; k < 23u; k++) {
        sum_x += depth[k];
        sum_y += cost[k];
        sum_xx += depth[k] * depth[k];
        sum_xy += depth[k] * cost[k];
    }
    slope = (23.0 * sum_xy - sum_x * sum_y) / (23.0 * sum_xx - sum_x * sum_x);
    intercept = (sum_y - slope * sum_x) / 23.0;
    mean_y = sum_y / 23.0;
    for (k = 0u; k < 23u; k++) {
        double predicted = intercept + slope * depth[k];
        ss_residual += (cost[k] - predicted) * (cost[k] - predicted);
        ss_total += (cost[k] - mean_y) * (cost[k] - mean_y);
    }
    printf("\n   least-squares fit over all 23 points:\n");
    printf("   cost(row) = %.3f ns + %.6f ns x row     R^2 = %.5f\n",
           intercept, slope, (ss_total > 0.0) ? (1.0 - ss_residual / ss_total) : 0.0);
    printf("   (under the linear scan: 13.0 + 0.5200, R^2 0.99812 on the ADR's\n"
           "    host; 10.3 + 0.4232, R^2 0.99771 on the review host. A slope\n"
           "    at or near zero here means the scan is gone.)\n");
    printf("   Three points sit ABOVE the flat line for a documented reason that\n"
           "   has nothing to do with dispatch: RTS reads a longword off the\n"
           "   stack and ILLEGAL takes an exception, so each pays several extra\n"
           "   bus-charged cycles at ~10.4 ns (ADR-0015). That is the cost the\n"
           "   NEXT performance question is about.\n\n");

    /* --- 2. the opcode-fetch path ------------------------------------ */
    printf("2. opcode fetch, %lu iterations each\n", ITERATIONS_MEMORY);
    memset(&g_unbused, 0, sizeof(g_unbused));
    if (am_memory_init(&g_unbused) != AM_OK) {
        printf("am_memory_init failed\n");
        return 1;
    }
    if (am_memory_set_overlay(&g_unbused, 0) != AM_OK) {
        printf("am_memory_set_overlay failed\n");
        return 1;
    }
    am_memory_storage_write16(&g_unbused, CODE_AT, 0x4E71u);
    printf("   am_memory_read16       (bus ATTACHED, chip window): %7.3f ns\n",
           bench_read16(&g_machine.memory, 1));
    printf("   am_memory_read16       (NO bus attached)          : %7.3f ns\n",
           bench_read16(&g_unbused, 1));
    printf("   am_memory_storage_read16 (untimed host path)      : %7.3f ns\n",
           bench_read16(&g_machine.memory, 0));
    printf("   The FIRST line is the posture the machine runs in. ADR-0018's\n"
           "   withdrawn 3.1 ns figure was the second.\n\n");

    /* --- 3. the index itself ----------------------------------------- */
    printf("3. the dispatch index\n");
    for (repeat = 0; repeat < BUILD_REPEATS; repeat++) {
        memset(g_dispatch_index, 0, sizeof(g_dispatch_index));
        g_dispatch_index_built = 0;
        t0 = now_seconds();
        dispatch_index_build();
        t1 = now_seconds();
        if (t1 - t0 < best_build) {
            best_build = t1 - t0;
        }
    }
    printf("   dispatch_index_build(), best of %d cold builds : %7.1f us\n",
           BUILD_REPEATS, best_build * 1e6);
    printf("   sizeof(g_dispatch_index)                       : %7zu bytes\n",
           sizeof(g_dispatch_index));
    t0 = now_seconds();
    for (i = 0ul; i < ITERATIONS_REENTRY; i++) {
        dispatch_index_build();
    }
    t1 = now_seconds();
    printf("   guarded re-entry                               : %7.3f ns/call\n",
           (t1 - t0) / (double)ITERATIONS_REENTRY * 1e9);
    /*
     * R0401 - BOTH FIGURES COMPUTED. This line used to print `rows`
     * from sizeof() beside a LITERAL "44,944 covered opcodes": one true
     * number and one false number in the same sentence, which is worse
     * than printing neither, because the true one lends the false one
     * its credibility. 44,944 was correct at R0365 and wrong from
     * R0387, when the Line A and Line F rows landed.
     *
     * The index has just been built, so counting its non-zero entries
     * is the covered count by definition - no second traversal of the
     * table, and no way for it to disagree with what the dispatcher
     * actually does.
     */
    {
        unsigned long covered = 0ul;
        unsigned long op;

        for (op = 0ul; op < 65536ul; op++) {
            if (g_dispatch_index[op] != 0u) {
                covered++;
            }
        }
        printf("   %zu rows, %lu covered opcodes, one write each; "
               "%lu uncovered.\n", rows, covered, 65536ul - covered);
        printf("   the naive double loop would cost %lu tests for the same "
               "result.\n", (unsigned long)rows * 65536ul);
    }

    return 0;
}
