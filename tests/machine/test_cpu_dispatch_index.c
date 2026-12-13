/*
 * test_cpu_dispatch_index.c
 *
 * Host-Side Automated Validation for R0365 - the Direct Dispatch
 * Index. Same tiny dependency-free [PASS]/[FAIL] style as every other
 * test file in this project.
 *
 * WHY THIS FILE EXISTS, in one number: R0365 replaces a linear scan of
 * 1,514 dispatch rows with a 65,536-entry index built at run time by
 * enumerating each row's covered opcodes. The index holds 54,024
 * written entries, and A SINGLE WRONG ENTRY WOULD BE INVISIBLE TO
 * EVERY OTHER TEST IN THIS REPOSITORY - the suites exercise a few
 * thousand carefully chosen opcodes, not the space. Both Gate 2
 * reviews independently recommended escalating Gate 3 on exactly that
 * ground. This file is the acceptance evidence, and it implements
 * releases/R0365_CPU_Direct_Dispatch_Index/specs/
 * dispatch_index_semantics.md Sec 5, items 1 and 2:
 *
 *   1. FULL-OPCODE-SPACE IDENTITY. For all 65,536 opcodes, the
 *      dispatcher's observable behaviour - am_status_t, every byte of
 *      am_cpu_t, every byte of the three storage windows of
 *      am_memory_t - is identical to first-match over k_opcode_table,
 *      computed here without going through the index. Explicitly
 *      including opcode 0x23FA (the table's ONLY publishes_timing == 0
 *      row, and therefore the only opcode that exercises the
 *      UNAVAILABLE write), an odd-pc Address Error path, and an
 *      uncovered opcode.
 *   2. WHOLE-TABLE DISJOINTNESS and the match-outside-mask guard,
 *      owned by this release (ADR-0018 Decisions 6 and 7; ADR-0017
 *      Decision 6's disjointness requirement is PROMOTED by ADR-0018
 *      from a safety check on a row reordering to the correctness
 *      premise of the dispatcher itself).
 *
 * Spec Sec 5 item 3 - the R0362 timed guest re-run, asserting
 * 26,916,013 steps and 134,782,605 colour clocks bit-identical to the
 * pre-change values (the CCK total is 134,782,603 since R0425
 * discharged X-C1: STOP performs zero bus reads, so this guest's
 * terminating STOP ends the run 2 CCK earlier - see the erratum in
 * CMakeLists.txt's timed68k target) - is NOT in this file and NOT in
 * `verify`. It
 * needs the m68k cross toolchain and about a minute of wall clock, and
 * `verify` deliberately depends on neither (CMakeLists.txt, R0359's
 * own note). It lives in the `timed68k` target instead, as two
 * assertion steps added there.
 *
 * HOW THIS FILE READS THE TABLE, and why that is not new public API.
 * Item 1 needs to CALL the first-matching row's handler, not merely
 * name it, and k_opcode_table is file-static in am_cpu.c. R0361's
 * test_cpu_move_matrix.c faced the same wall for its own disjointness
 * assertion and solved it by PARSING the table out of the repository
 * sources at run time - because exposing the table would mean new
 * public API, which a Gate 3 does not add unilaterally (Manifest
 * Sec 6.3). That parse cannot call a handler, so this file takes the
 * other route that adds no public API either: it #includes the
 * translation unit. Not one byte of src/machine changes for this
 * file's benefit, and nothing outside am_cpu.c gains access to
 * anything (Manifest Sec 15.7).
 *
 * THE DISCIPLINE THAT COMES WITH THAT, stated rather than assumed.
 * Including the translation unit puts g_dispatch_index and
 * g_dispatch_index_built in this file's scope. THIS FILE NEVER READS
 * OR WRITES EITHER. ADR-0018 Decision 10 requires the index to be
 * proved through OBSERVABLE BEHAVIOUR and never exposed for
 * inspection; a test that read the array would be checking the
 * builder against itself. Every assertion below is made through
 * am_cpu_execute_instruction's return value and the state it leaves.
 *
 * THE REFERENCE MODEL is a verbatim transcription of
 * am_cpu_execute_instruction AS IT STOOD BEFORE R0365 (commit 69fd894,
 * am_cpu.c:54615-54662) - the linear scan, its NULL and initialized
 * guards, its odd-pc Address Error, its fetch and failure
 * propagation, its first-match-wins loop and its UNAVAILABLE write. It
 * is ADR-0014 Decision 4's independent second record: two structures
 * derived from one table, each read by its own code path, compared
 * over the whole input space. It reads k_opcode_table and NOTHING
 * else, so it cannot inherit a defect from the index.
 *
 * THE THREE NUMBERS BELOW MOVE TOGETHER. 1,514 rows, 54,024 covered
 * opcodes, 11,512 uncovered. They are asserted exactly, not loosely,
 * because ADR-0018's own arithmetic (covered = sum over rows of
 * 2^popcount(~mask), and exactly that many index writes) is what makes the change
 * checkable at all. A future release that adds a dispatch row updates
 * all three here, deliberately and in one place.
 */
#include "../../src/machine/am_cpu.c" /* see "HOW THIS FILE READS THE TABLE" above */

#include "aminds/am_memory.h"
#include <stdio.h>
#include <string.h>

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

#define PC_BASE         0x00001000u

/*
 * The chip bytes re-zeroed before every one of the 65,536 executions,
 * so each opcode is judged from the same start state rather than from
 * whatever its predecessor left behind.
 *
 * WHY 32 KB IS ENOUGH, argued rather than assumed. Every address any
 * handler can compute is a function of the register file, the
 * extension words at pc, and pc itself, and this fixture confines all
 * three: A0-A6 are $2000..$2180, SSP is $3000, USP is $3400, D0-D7 are
 * 0..28, pc is $1000, and the four extension words after the opcode
 * are $0000. So An, (d16,An), (d8,An,Xn), (xxx).W, (xxx).L, the
 * PC-relative forms, MOVEM's window, the pre/post-modified forms and
 * the exception frames pushed at SSP all land below $4000. The
 * exception VECTOR table at $0000-$03FF is inside the window too, so
 * a taken exception reads a zeroed vector rather than a stale one.
 * Nothing here DEPENDS on that argument being right: the comparison
 * below covers all three storage windows in full, so a write outside
 * this one would still be seen - it would simply persist into later
 * opcodes.
 */
#define FIXTURE_WINDOW  0x00008000u

/* The two machines under comparison. Static, not stack: am_memory_t is
 * ~1.25 MiB since R0355. */
static am_memory_t g_mem_reference;
static am_memory_t g_mem_index;

/* Covered-opcode sets, one per method - see test 2. */
static unsigned char g_cover_predicate[65536];
static unsigned char g_cover_subset[65536];

/* ------------------------------------------------------------------ */
/* The reference model: the pre-R0365 dispatcher, transcribed          */
/* ------------------------------------------------------------------ */

static am_status_t reference_execute_instruction(am_cpu_t *cpu, am_memory_t *memory)
{
    am_status_t status;
    uint16_t opcode;
    size_t i;
    /* R0586 (CC-51): the queue mirror's locals, as execute's */
    uint32_t pq_p;
    uint32_t pq_pc0;
    uint16_t pq_w0;
    uint16_t pq_w1;
    uint8_t pq_v0;
    uint8_t pq_hit;
    uint8_t pq_cls;
    uint8_t pq_kind;
    uint8_t pq_snap = 0u;
    uint16_t pq_a = 0u;
    uint16_t pq_b = 0u;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* R0565 (ADR-0087 D1, ADR-0011 A1; RATIFIED 2026-11-22): amended where it lives - the mirror tracks execute's two new writes ahead
     * of dispatch (T sampled into trace_pending at the top, cur_opcode stored before the handler) and their clears (a failed return, and
     * D8's odd pc at a successful end), so the identity below still compares every byte of am_cpu_t. */
    cpu->reset_line = 0;
    cpu->trace_pending = (uint8_t)((cpu->sr & AM_CPU_SR_TRACE) != 0u);
    if ((cpu->pc & 1u) != 0u) {
        uint8_t function_code = ((cpu->sr & AM_CPU_SR_SUPERVISOR) != 0u) ? 6u : 2u;
        status = am_cpu_raise_address_error(cpu, memory, cpu->pc, function_code, 0u, 1u);
        if (status != AM_OK) {
            cpu->trace_pending = 0u;
        }
        return status;
    }

    /* R0425 (ADR-0035) level-1: mirror am_cpu_execute_instruction's
     * prefetch. The opcode is read fresh (no bus cycle, overlay-aware);
     * the fetch-ahead bus cycle is issued at the tail (below). This
     * reference must track execute byte-for-byte or the identity test is
     * testing the wrong thing. */
    /* R0586 (ADR-0035 A1, CC-51): amended where it lives - was the fresh read alone. The mirror tracks execute's prefetch queue: the
     * held opcode when the queue holds one for this pc, the dispatch snapshot, the step mark, and the queue after the step (spec
     * section 4). The class is computed here by pq_classify on the row the linear scan finds - never read from g_pq_class, by the
     * same discipline that keeps this file away from g_dispatch_index - so the identity below still compares every byte of am_cpu_t. */
    pq_p = cpu->pc;
    pq_pc0 = cpu->pq_pc;
    pq_w0 = cpu->pq_w[0];
    pq_w1 = cpu->pq_w[1];
    pq_v0 = cpu->pq_valid;
    pq_hit = (pq_pc0 == pq_p) ? (uint8_t)(pq_v0 & (AM_CPU_PQ_W0 | AM_CPU_PQ_W1)) : 0u;
    if ((pq_hit & AM_CPU_PQ_W0) != 0u) {
        opcode = pq_w0;
    } else {
        status = am_memory_prefetch_read16(memory, cpu->pc, &opcode);
        if (status != AM_OK) {
            cpu->trace_pending = 0u;
            return status; /* cpu untouched */
        }
    }

    for (i = 0; i < sizeof(k_opcode_table) / sizeof(k_opcode_table[0]); i++) {
        if ((uint16_t)(opcode & k_opcode_table[i].mask) == k_opcode_table[i].match) {
            cpu->cur_opcode = opcode;
            pq_cls = pq_classify(opcode);
            pq_kind = (uint8_t)(pq_cls & 0x0Fu);
            if (pq_kind == PQ_BEFORE || pq_kind == PQ_AFTER || pq_kind == PQ_BETWEEN) {
                uint32_t len = (uint32_t)(pq_cls >> 4);

                if (len == 2u && (pq_hit & AM_CPU_PQ_W1) != 0u) {
                    pq_a = pq_w1;
                    pq_snap = AM_CPU_PQ_W0;
                } else if (pq_peek(memory, pq_p + len, &pq_a)) {
                    pq_snap = AM_CPU_PQ_W0;
                }
                if (pq_kind != PQ_AFTER && pq_peek(memory, pq_p + len + 2u, &pq_b)) {
                    pq_snap = (uint8_t)(pq_snap | AM_CPU_PQ_W1);
                }
            }
            cpu->pq_valid = (uint8_t)(AM_CPU_PQ_STEP | (pq_hit & AM_CPU_PQ_W1));
            status = k_opcode_table[i].handler(cpu, memory, opcode);
            if (status != AM_OK) {
                cpu->pq_pc = pq_pc0;
                cpu->pq_w[0] = pq_w0;
                cpu->pq_w[1] = pq_w1;
                cpu->pq_valid = pq_v0;
            } else if ((cpu->pq_valid & AM_CPU_PQ_STEP) == 0u) {
                cpu->pq_valid = (uint8_t)(cpu->pq_valid & (AM_CPU_PQ_W0 | AM_CPU_PQ_W1));
            } else if (cpu->stopped != 0) {
                cpu->pq_valid = pq_v0;
            } else if (pq_kind == PQ_FLOW) {
                cpu->pq_valid = 0u;
            } else {
                uint32_t np = cpu->pc;
                uint16_t nw0 = 0u;
                uint16_t nw1 = 0u;
                uint8_t nv = 0u;

                if (pq_kind == PQ_BEFORE) {
                    nw0 = pq_a;
                    nw1 = pq_b;
                    nv = pq_snap;
                } else if (pq_kind == PQ_AFTER) {
                    nw0 = pq_a;
                    nv = (uint8_t)(pq_snap & AM_CPU_PQ_W0);
                    if (pq_peek(memory, np + 2u, &nw1)) {
                        nv = (uint8_t)(nv | AM_CPU_PQ_W1);
                    }
                } else if (pq_kind == PQ_BETWEEN) {
                    nw0 = pq_a;
                    nv = (uint8_t)(pq_snap & AM_CPU_PQ_W0);
                    if (((read_address_register(cpu, (uint8_t)((opcode >> 9) & 7u)) ^ (np + 2u)) & 0x00FFFFFFu) == 0u) {
                        nw1 = pq_b;
                        nv = (uint8_t)(nv | (pq_snap & AM_CPU_PQ_W1));
                    } else if (pq_peek(memory, np + 2u, &nw1)) {
                        nv = (uint8_t)(nv | AM_CPU_PQ_W1);
                    }
                } else {
                    if (pq_kind == PQ_PLAIN && np - pq_p == 2u && (pq_hit & AM_CPU_PQ_W1) != 0u) {
                        nw0 = pq_w1;
                        nv = AM_CPU_PQ_W0;
                    } else if (pq_peek(memory, np, &nw0)) {
                        nv = AM_CPU_PQ_W0;
                    }
                    if (pq_peek(memory, np + 2u, &nw1)) {
                        nv = (uint8_t)(nv | AM_CPU_PQ_W1);
                    }
                }
                cpu->pq_pc = np;
                cpu->pq_w[0] = nw0;
                cpu->pq_w[1] = nw1;
                cpu->pq_valid = nv;
            }
            if (status == AM_OK && k_opcode_table[i].publishes_timing == 0u) {
                timing_publish(cpu, (uint16_t)AM_CPU_TIMING_KIND_UNAVAILABLE, 0u, 0u, 0u);
            }
            /* the tail fetch-ahead (pure placement, value discarded),
             * mirroring execute's epilogue */
            if (status == AM_OK && cpu->stopped == 0 && (cpu->pc & 1u) == 0u) {
                uint16_t ahead;
                (void)am_memory_read16(memory, cpu->pc, &ahead);
            }
            if (status == AM_OK && (cpu->pc & 1u) != 0u) {
                cpu->trace_pending = 0u;
            }
            if (status != AM_OK) {
                cpu->trace_pending = 0u;
            }
            return status;
        }
    }

    /* R0402 / ADR-0021 Decision 7: the reference engine takes the same
     * fallback, so full-opcode-space identity between the two engines
     * is preserved rather than quietly redefined. */
    cpu->cur_opcode = opcode;
    status = am_cpu_raise_exception(cpu, memory, 4u);
    if (status != AM_OK) {
        cpu->trace_pending = 0u;
    }
    return status;
}

/* ------------------------------------------------------------------ */
/* Fixture                                                            */
/* ------------------------------------------------------------------ */

static void fixture_reset_cpu(am_cpu_t *cpu, uint32_t pc)
{
    unsigned i;

    /* am_cpu_init zeroes the whole structure, which is what makes the
     * byte-for-byte memcmp below legitimate: the padding bytes of both
     * copies are zero and no handler ever writes them. */
    am_cpu_init(cpu);
    for (i = 0u; i < 8u; i++) {
        cpu->d[i] = (uint32_t)(i * 4u);
    }
    for (i = 0u; i < 7u; i++) {
        cpu->a[i] = 0x00002000u + (uint32_t)(i * 0x40u);
    }
    cpu->usp = 0x00003400u;
    cpu->ssp = 0x00003000u;
    cpu->sr = AM_CPU_SR_SUPERVISOR;
    cpu->pc = pc;
}

static void fixture_seed_memory(am_memory_t *memory, uint32_t at, uint16_t opcode)
{
    /* The reset ROM overlay is cleared explicitly on every iteration.
     * Historically this guarded against $4E70 (RESET) re-asserting it
     * mid-sweep (R0357); since R0406 (ADR-0022 D6) RESET no longer
     * touches a bench memory's overlay - the re-route runs at machine
     * level - so the clear now guards only the INITIAL asserted state
     * (ADR-0016 D4), cheaply and unconditionally. An overlay left
     * standing would make every later opcode fetch from the empty ROM
     * image instead of from the word this fixture just wrote. */
    am_memory_set_overlay(memory, 0);
    memset(memory->chip, 0, FIXTURE_WINDOW);
    am_memory_storage_write16(memory, at, opcode);
    /* The four extension words after the opcode stay $0000 - the
     * memset above already put them there. */
}

static int memories_differ(const am_memory_t *a, const am_memory_t *b)
{
    if (a->overlay != b->overlay) {
        return 1;
    }
    if (memcmp(a->chip, b->chip, sizeof(a->chip)) != 0) {
        return 1;
    }
    if (memcmp(a->rom, b->rom, sizeof(a->rom)) != 0) {
        return 1;
    }
    if (memcmp(a->slow, b->slow, sizeof(a->slow)) != 0) {
        return 1;
    }
    return 0;
}

/* One paired execution: identical start state, both engines, full
 * comparison. Returns 0 when the two agree in every observable byte. */
static int run_pair(uint32_t pc, uint16_t opcode,
                    am_cpu_t *out_cpu, am_status_t *out_status)
{
    am_cpu_t cpu_reference;
    am_cpu_t cpu_index;
    am_status_t status_reference;
    am_status_t status_index;

    fixture_seed_memory(&g_mem_reference, PC_BASE, opcode);
    fixture_seed_memory(&g_mem_index, PC_BASE, opcode);
    fixture_reset_cpu(&cpu_reference, pc);
    fixture_reset_cpu(&cpu_index, pc);

    status_reference = reference_execute_instruction(&cpu_reference, &g_mem_reference);
    status_index = am_cpu_execute_instruction(&cpu_index, &g_mem_index);

    if (out_cpu != NULL) {
        *out_cpu = cpu_index;
    }
    if (out_status != NULL) {
        *out_status = status_index;
    }

    if (status_reference != status_index) {
        return 1;
    }
    if (memcmp(&cpu_reference, &cpu_index, sizeof(cpu_reference)) != 0) {
        return 1;
    }
    if (memories_differ(&g_mem_reference, &g_mem_index)) {
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 1. Full-opcode-space identity                                      */
/* ------------------------------------------------------------------ */

static void test_identity_over_the_whole_opcode_space(void)
{
    long opcode;
    long mismatches = 0;
    long first_mismatch = -1;
    long implemented = 0;

    printf("test_identity_over_the_whole_opcode_space\n");

    am_memory_init(&g_mem_reference);
    am_memory_init(&g_mem_index);

    for (opcode = 0; opcode < 65536; opcode++) {
        am_status_t status = AM_OK;

        if (run_pair(PC_BASE, (uint16_t)opcode, NULL, &status) != 0) {
            if (first_mismatch < 0) {
                first_mismatch = opcode;
            }
            mismatches++;
        }
        /* R0402 / ADR-0021: the dispatcher no longer reports coverage
         * through its status - every opcode executes. Coverage is
         * counted from k_opcode_table's own masks instead, which is
         * where it was always defined; the identity check above is what
         * still ties the two engines together. */
        (void)status;
        {
            size_t r;
            for (r = 0; r < sizeof(k_opcode_table) / sizeof(k_opcode_table[0]); r++) {
                if ((uint16_t)((uint16_t)opcode & k_opcode_table[r].mask)
                        == k_opcode_table[r].match) {
                    implemented++;
                    break;
                }
            }
        }
    }

    if (mismatches != 0) {
        printf("    first divergence at opcode 0x%04lX\n", first_mismatch);
    }
    printf("    %ld of 65,536 opcodes dispatch to a row; %ld have no row and "
           "raise Illegal Instruction\n", implemented, 65536 - implemented);

    CHECK(mismatches == 0,
          "*** IDENTITY: over all 65,536 opcodes the indexed dispatcher and a "
          "first-match linear scan of k_opcode_table agree in the returned "
          "am_status_t, in every byte of am_cpu_t, and in every byte of chip, "
          "ROM and slow storage");
    CHECK(implemented == 54024,
          "the dispatcher implements exactly 54,024 opcodes - the same 54,024 "
          "ADR-0018 Decision 4 computes as the index's total write count");
    CHECK(65536 - implemented == 11512,
          "and exactly 11,512 opcodes have no row and raise Illegal Instruction "
          "(ADR-0018 Decision 1)");
}

/*
 * R0391 - this test outlived its subject, and says so rather than
 * being deleted or quietly weakened.
 *
 * It existed because exactly one dispatch row carried
 * publishes_timing == 0 - MOVE.L (d16,PC),(xxx).L, whose Table 8-3
 * cell was withheld under ADR-0014 Decision 5 - which gave the
 * dispatcher's UNAVAILABLE write a test population of exactly one.
 * R0391 resolved that cell by page image, so NO row is gated off any
 * more and the population is zero.
 *
 * The gate mechanism itself is not gone and is still required by
 * ADR-0014 Decision 3, so what is asserted now is the honest state:
 * the count is zero, that opcode dispatches identically under the
 * index and the linear scan, and it publishes the page-verified cell
 * instead of an absence. If a future release withholds a cell again,
 * the count becomes one and the assertion below fails loudly - which
 * is the right way for this test to come back to life.
 */
static void test_no_row_is_gated_off_any_more(void)
{
    am_cpu_t cpu;
    am_status_t status = AM_OK;
    int differ;
    size_t rows = sizeof(k_opcode_table) / sizeof(k_opcode_table[0]);
    size_t i;
    int gated_rows = 0;

    printf("test_no_row_is_gated_off_any_more\n");

    for (i = 0; i < rows; i++) {
        if (k_opcode_table[i].publishes_timing == 0u) {
            gated_rows++;
        }
    }
    CHECK(gated_rows == 0,
          "*** NO row of the table carries publishes_timing == 0 any more: R0391 "
          "resolved the last withheld cell by page image, so the dispatcher's "
          "UNAVAILABLE write now has a test population of zero. A future release "
          "that withholds a cell again makes this fail, which is how this test "
          "comes back to life rather than rotting");

    differ = run_pair(PC_BASE, 0x23FAu, &cpu, &status);
    CHECK(differ == 0,
          "*** opcode 0x23FA: indexed dispatch and the linear scan agree "
          "byte for byte - the opcode that used to be the gated one");
    CHECK(status == AM_OK, "0x23FA still executes successfully");
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "and it publishes the page-verified EXACT 32(5/2), not a disclosed "
          "absence - Table 8-3's own printed cell, confirmed 2026-08-26");
}

static void test_the_odd_pc_address_error_path(void)
{
    am_cpu_t cpu;
    am_status_t status = AM_OK;
    int differ;

    printf("test_the_odd_pc_address_error_path\n");

    /* NOP at an ODD pc: the fault is the odd pc itself, so the Address
     * Error is raised BEFORE the opcode read is even attempted - which
     * means this path never reaches the table lookup at all, and R0365
     * must leave it exactly where it was. */
    differ = run_pair(PC_BASE + 1u, 0x4E71u, &cpu, &status);
    CHECK(differ == 0,
          "*** an odd pc raises the instruction-fetch Address Error identically "
          "under both dispatchers - byte for byte in cpu and in memory, "
          "including the Group-0 stack frame");
    CHECK(status == AM_OK,
          "the Address Error entry itself completed (R0310/ADR-0010)");
    CHECK(cpu.pc != PC_BASE + 1u,
          "and the CPU left the faulting pc - the exception was actually "
          "taken, not merely reported");
}

static void test_an_uncovered_opcode(void)
{
    am_cpu_t cpu;
    am_cpu_t pristine;
    am_status_t status = AM_OK;
    long opcode;
    long uncovered = -1;
    size_t rows = sizeof(k_opcode_table) / sizeof(k_opcode_table[0]);
    size_t i;
    int differ;

    printf("test_an_uncovered_opcode\n");

    /* Found rather than assumed: the lowest opcode no row matches. */
    for (opcode = 0; opcode < 65536 && uncovered < 0; opcode++) {
        int matched = 0;
        for (i = 0; i < rows && matched == 0; i++) {
            if ((uint16_t)((uint16_t)opcode & k_opcode_table[i].mask) ==
                k_opcode_table[i].match) {
                matched = 1;
            }
        }
        if (matched == 0) {
            uncovered = opcode;
        }
    }
    printf("    lowest opcode matched by no row: 0x%04lX\n", uncovered);
    CHECK(uncovered >= 0, "the table does not cover the whole opcode space");

    differ = run_pair(PC_BASE, (uint16_t)uncovered, &cpu, &status);
    CHECK(differ == 0,
          "*** an uncovered opcode behaves identically under both dispatchers - "
          "the index's 0 entry is the same disclosed absence the scan produced "
          "by falling off the end of the table");
    /* R0402 / ADR-0021: an uncovered opcode raises Illegal Instruction
     * through both engines. The identity check above is the one that
     * matters - it proves the fallback is in BOTH, not just the index. */
    CHECK(status == AM_OK,
          "*** and it EXECUTES - ADR-0021 makes an opcode with no row raise "
          "Illegal Instruction rather than refusing to advance, and it does so "
          "identically under the index and under the linear scan");

    /*
     * R0402 / ADR-0021. This asserted the CPU was BIT-FOR-BIT untouched
     * with pc not advanced - the untouched-on-failure contract. That
     * contract has not gone away, but this is no longer a failure path:
     * the opcode now raises Illegal Instruction, so pc, sr and ssp must
     * change. What survives, and is what this assertion was really
     * protecting, is that no DATA or ADDRESS register moved - the
     * opcode was not misdecoded into something that would have written
     * one. The untouched-on-failure contract itself is asserted on a
     * path that still fails, in test_cpu_timing_exposure.c's injected
     * memory failure.
     */
    fixture_reset_cpu(&pristine, PC_BASE);
    CHECK(memcmp(cpu.d, pristine.d, sizeof(cpu.d)) == 0
              && memcmp(cpu.a, pristine.a, sizeof(cpu.a)) == 0,
          "*** with no data or address register touched - an uncovered opcode is "
          "not misdecoded into something that writes one");
}

/* ------------------------------------------------------------------ */
/* 2. Whole-table disjointness and the match-outside-mask guard        */
/* ------------------------------------------------------------------ */

static void test_the_table_is_well_formed_and_disjoint(void)
{
    size_t rows = sizeof(k_opcode_table) / sizeof(k_opcode_table[0]);
    size_t i;
    long opcode;
    long stray_match_rows = 0;
    long first_stray_row = -1;
    long collisions = 0;
    long first_collision = -1;
    long covered_predicate = 0;
    long subset_writes = 0;
    long covered_subset = 0;
    long set_disagreements = 0;

    printf("test_the_table_is_well_formed_and_disjoint\n");

    printf("    the table holds %zu rows\n", rows);
    CHECK(rows == 1514u,
          "k_opcode_table holds 1,514 rows - the count ADR-0018's arithmetic "
          "is computed over");
    CHECK(rows <= 65535u,
          "and it stays within the row+1 sentinel's own bound: 65,535 rows is "
          "the most a uint16_t index entry can name (ADR-0018 Decision 1)");

    /* (a) The match-outside-mask guard, ADR-0018 Decision 6. This is
     * the ONE input class where the scan and the index genuinely
     * disagree: such a row is unreachable under (op & mask) == match
     * and reachable under subset enumeration, so it would go from dead
     * code to live dispatch, silently. */
    for (i = 0; i < rows; i++) {
        if ((uint16_t)(k_opcode_table[i].match &
                       (uint16_t)~k_opcode_table[i].mask) != 0u) {
            if (first_stray_row < 0) {
                first_stray_row = (long)i;
            }
            stray_match_rows++;
        }
    }
    if (stray_match_rows != 0) {
        printf("    first row with match bits outside its mask: %ld\n",
               first_stray_row);
    }
    CHECK(stray_match_rows == 0,
          "*** no row has `match` bits outside its `mask`. Such a row is DEAD "
          "under a linear scan and LIVE under the index's subset enumeration - "
          "the one way the two structures could disagree (ADR-0018 Decision 6). "
          "The build skips such a row; this check is what keeps its absence a "
          "fact rather than a coincidence");

    /* (b) Disjointness, by the mask/match PREDICATE - the naive
     * 1,514 x 65,536 double loop, deliberately NOT the subset idiom
     * the builder uses, so that (c) below compares two genuinely
     * different methods. */
    memset(g_cover_predicate, 0, sizeof(g_cover_predicate));
    for (i = 0; i < rows; i++) {
        uint16_t mask = k_opcode_table[i].mask;
        uint16_t match = k_opcode_table[i].match;
        for (opcode = 0; opcode < 65536; opcode++) {
            if ((uint16_t)((uint16_t)opcode & mask) == match) {
                if (g_cover_predicate[opcode] != 0u) {
                    if (first_collision < 0) {
                        first_collision = opcode;
                    }
                    collisions++;
                } else {
                    g_cover_predicate[opcode] = 1u;
                    covered_predicate++;
                }
            }
        }
    }
    if (collisions != 0) {
        printf("    first colliding opcode: 0x%04lX\n", first_collision);
    }
    CHECK(collisions == 0,
          "*** DISJOINTNESS: no two rows match the same 16-bit opcode. Under "
          "the linear scan this was a safety property; ADR-0018 PROMOTES it to "
          "the dispatcher's correctness premise, because first-match-wins in "
          "the builder is the only thing standing between a future overlap and "
          "a changed dispatch decision");

    /* (c) The builder's own enumeration, reproduced independently:
     * free-bit subset iteration, sub = (sub - free) & free. Its write
     * count IS the index's write count, and its covered set must equal
     * the predicate's - which is exactly what (a) guarantees. */
    memset(g_cover_subset, 0, sizeof(g_cover_subset));
    for (i = 0; i < rows; i++) {
        uint16_t free_bits = (uint16_t)~k_opcode_table[i].mask;
        uint16_t sub = 0u;
        do {
            uint16_t op = (uint16_t)(k_opcode_table[i].match | sub);
            subset_writes++;
            if (g_cover_subset[op] == 0u) {
                g_cover_subset[op] = 1u;
                covered_subset++;
            }
            sub = (uint16_t)((sub - free_bits) & free_bits);
        } while (sub != 0u);
    }
    for (opcode = 0; opcode < 65536; opcode++) {
        if (g_cover_predicate[opcode] != g_cover_subset[opcode]) {
            set_disagreements++;
        }
    }
    printf("    predicate covers %ld opcodes; subset enumeration performs %ld "
           "writes covering %ld\n",
           covered_predicate, subset_writes, covered_subset);
    CHECK(set_disagreements == 0,
          "*** the subset enumeration the builder uses covers EXACTLY the set "
          "the (op & mask) == match predicate covers - the equivalence the "
          "whole change rests on, checked over all 65,536 opcodes rather than "
          "argued");
    CHECK(subset_writes == 54024 && covered_subset == 54024 &&
          covered_predicate == 54024,
          "and the enumeration costs 54,024 writes for 54,024 covered opcodes: "
          "sum over rows of 2^popcount(~mask), with no write wasted - not the "
          "99,221,504 operations the naive double loop above just performed");
}

/* ------------------------------------------------------------------ */

int main(void)
{
    printf("=== R0365 CPU Direct Dispatch Index test suite ===\n\n");

    test_the_table_is_well_formed_and_disjoint();
    printf("\n");
    test_identity_over_the_whole_opcode_space();
    printf("\n");
    test_no_row_is_gated_off_any_more();
    printf("\n");
    test_the_odd_pc_address_error_path();
    printf("\n");
    test_an_uncovered_opcode();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
