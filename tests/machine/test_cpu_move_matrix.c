/*
 * test_cpu_move_matrix.c
 *
 * Host-Side Automated Validation for R0361 - the Generic
 * Effective-Address Layer. Same tiny dependency-free [PASS]/[FAIL]
 * style as every other test file in this project.
 *
 * WHY THIS FILE EXISTS, in one number: before R0361 the MOVE matrix
 * had 62 of its 280 legal cells implemented, each by its own handler
 * with its own tests. R0361 replaces all 62 handlers with ONE, over a
 * layer that 280 dispatch rows share - so a defect in that layer is
 * systemic rather than local, and 218 of the cells it now serves had
 * no test of any kind. This file is the acceptance evidence ADR-0017
 * requires for exactly that risk. It implements
 * releases/R0361_CPU_Generic_Effective_Address_Layer/specs/
 * move_matrix_semantics.md Sec 6, items 1-7:
 *
 *   1. THE 280-CELL SWEEP - every legal cell executes (never
 *      NOT_IMPLEMENTED), moves the right value to the right place,
 *      advances pc by 2 + ext(src) + ext(dst), and publishes the
 *      printed timing cell EXACT (the one quarantined cell excepted).
 *   2. H-EA1's untested combinations - MOVE.L -(An),(An),
 *      MOVE.L (An)+,-(An), MOVE.L -(An),-(An) same register, and a
 *      destination-write failure with a consuming source at each of
 *      (An)+ and -(An).
 *   3. The field-order trap - destination REGISTER is bits 11-9 while
 *      the source's register is bits 2-0.
 *   4. Masked-preserve and widen-for-flags-only at byte and word.
 *   5. (xxx).W sign extension, and the byte immediate's full word.
 *   6. Address Error on an odd destination, with the instruction's OWN
 *      pc in the Group-0 frame.
 *   7. The three timing cross-checks, and the dispatch-table
 *      disjointness assertion.
 *
 * THE TIMING FIGURES BELOW ARE AN INDEPENDENT TRANSCRIPTION of Tables
 * 8-2 and 8-3 of the M68000 User's Manual - typed here from the
 * printed tables reproduced in the Release's own Gate 1 evidence
 * (docs/timing_tables_evidence.md), NOT copied from k_timing_move_bw /
 * k_timing_move_l in am_cpu.c. That double entry is ADR-0014
 * Decision 4's two-independent-records rule, which R0361 must keep for
 * 280 cells rather than the 62 the frozen constants covered.
 *
 * THE ONE QUARANTINED CELL. MOVE.L (d16,PC),(xxx).L is printed
 * 32(5/2) while the tables' own structure requires 32(6/2) - research
 * finding F-10, quarantined by ADR-0014 Decision 5. R0361 adopts
 * NEITHER value. Its dispatch row publishes nothing, so the machine
 * reports UNAVAILABLE, and this file asserts that rather than a
 * number. See test_cpu_timing_move.c for the dedicated assertion.
 *
 * ONE HONEST LIMIT, stated rather than left implicit (Manifest
 * Sec 7.2). The disjointness assertion needs the dispatch table's own
 * (mask, match) pairs, and k_opcode_table is file-static in am_cpu.c:
 * exposing it would mean new public API, which a Gate 3 does not add
 * unilaterally (Manifest Sec 6.3). This file therefore PARSES the
 * table and the header's opcode constants out of the repository
 * sources at run time, and then proves the parse faithful by executing
 * all 65,536 opcodes and requiring "some parsed row matches" and "the
 * dispatcher implements it" to agree exactly. A stale or partial parse
 * cannot pass that second check, so the disjointness result is a
 * statement about the real table.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include <stdio.h>
#include <string.h>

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

typedef struct cell {
    uint16_t n;
    uint16_t r;
    uint16_t w;
} cell_t;

/* ------------------------------------------------------------------ */
/* The printed tables, transcribed here independently of am_cpu.c      */
/* ------------------------------------------------------------------ */

/* Table 8-2 as PRINTED, all NINE columns: Dn, An, (An), (An)+, -(An),
 * (d16,An), (d8,An,Xn), (xxx).W, (xxx).L. { 0, 0, 0 } is the ONE
 * withheld cell, never a timing value. */
static const cell_t k_printed_bw[12][9] = {
    /* Dn         */ { {  4u, 1u, 0u }, {  4u, 1u, 0u }, {  8u, 1u, 1u },
                       {  8u, 1u, 1u }, {  8u, 1u, 1u }, { 12u, 2u, 1u },
                       { 14u, 2u, 1u }, { 12u, 2u, 1u }, { 16u, 3u, 1u } },
    /* An         */ { {  4u, 1u, 0u }, {  4u, 1u, 0u }, {  8u, 1u, 1u },
                       {  8u, 1u, 1u }, {  8u, 1u, 1u }, { 12u, 2u, 1u },
                       { 14u, 2u, 1u }, { 12u, 2u, 1u }, { 16u, 3u, 1u } },
    /* (An)       */ { {  8u, 2u, 0u }, {  8u, 2u, 0u }, { 12u, 2u, 1u },
                       { 12u, 2u, 1u }, { 12u, 2u, 1u }, { 16u, 3u, 1u },
                       { 18u, 3u, 1u }, { 16u, 3u, 1u }, { 20u, 4u, 1u } },
    /* (An)+      */ { {  8u, 2u, 0u }, {  8u, 2u, 0u }, { 12u, 2u, 1u },
                       { 12u, 2u, 1u }, { 12u, 2u, 1u }, { 16u, 3u, 1u },
                       { 18u, 3u, 1u }, { 16u, 3u, 1u }, { 20u, 4u, 1u } },
    /* -(An)      */ { { 10u, 2u, 0u }, { 10u, 2u, 0u }, { 14u, 2u, 1u },
                       { 14u, 2u, 1u }, { 14u, 2u, 1u }, { 18u, 3u, 1u },
                       { 20u, 3u, 1u }, { 18u, 3u, 1u }, { 22u, 4u, 1u } },
    /* (d16,An)   */ { { 12u, 3u, 0u }, { 12u, 3u, 0u }, { 16u, 3u, 1u },
                       { 16u, 3u, 1u }, { 16u, 3u, 1u }, { 20u, 4u, 1u },
                       { 22u, 4u, 1u }, { 20u, 4u, 1u }, { 24u, 5u, 1u } },
    /* (d8,An,Xn) */ { { 14u, 3u, 0u }, { 14u, 3u, 0u }, { 18u, 3u, 1u },
                       { 18u, 3u, 1u }, { 18u, 3u, 1u }, { 22u, 4u, 1u },
                       { 24u, 4u, 1u }, { 22u, 4u, 1u }, { 26u, 5u, 1u } },
    /* (xxx).W    */ { { 12u, 3u, 0u }, { 12u, 3u, 0u }, { 16u, 3u, 1u },
                       { 16u, 3u, 1u }, { 16u, 3u, 1u }, { 20u, 4u, 1u },
                       { 22u, 4u, 1u }, { 20u, 4u, 1u }, { 24u, 5u, 1u } },
    /* (xxx).L    */ { { 16u, 4u, 0u }, { 16u, 4u, 0u }, { 20u, 4u, 1u },
                       { 20u, 4u, 1u }, { 20u, 4u, 1u }, { 24u, 5u, 1u },
                       { 26u, 5u, 1u }, { 24u, 5u, 1u }, { 28u, 6u, 1u } },
    /* (d16,PC)   */ { { 12u, 3u, 0u }, { 12u, 3u, 0u }, { 16u, 3u, 1u },
                       { 16u, 3u, 1u }, { 16u, 3u, 1u }, { 20u, 4u, 1u },
                       { 22u, 4u, 1u }, { 20u, 4u, 1u }, { 24u, 5u, 1u } },
    /* (d8,PC,Xn) */ { { 14u, 3u, 0u }, { 14u, 3u, 0u }, { 18u, 3u, 1u },
                       { 18u, 3u, 1u }, { 18u, 3u, 1u }, { 22u, 4u, 1u },
                       { 24u, 4u, 1u }, { 22u, 4u, 1u }, { 26u, 5u, 1u } },
    /* #imm       */ { {  8u, 2u, 0u }, {  8u, 2u, 0u }, { 12u, 2u, 1u },
                       { 12u, 2u, 1u }, { 12u, 2u, 1u }, { 16u, 3u, 1u },
                       { 18u, 3u, 1u }, { 16u, 3u, 1u }, { 20u, 4u, 1u } },
};

/* Table 8-3 as PRINTED, all NINE columns: Dn, An, (An), (An)+, -(An),
 * (d16,An), (d8,An,Xn), (xxx).W, (xxx).L. { 0, 0, 0 } is the ONE
 * withheld cell, never a timing value. */
static const cell_t k_printed_l[12][9] = {
    /* Dn         */ { {  4u, 1u, 0u }, {  4u, 1u, 0u }, { 12u, 1u, 2u },
                       { 12u, 1u, 2u }, { 12u, 1u, 2u }, { 16u, 2u, 2u },
                       { 18u, 2u, 2u }, { 16u, 2u, 2u }, { 20u, 3u, 2u } },
    /* An         */ { {  4u, 1u, 0u }, {  4u, 1u, 0u }, { 12u, 1u, 2u },
                       { 12u, 1u, 2u }, { 12u, 1u, 2u }, { 16u, 2u, 2u },
                       { 18u, 2u, 2u }, { 16u, 2u, 2u }, { 20u, 3u, 2u } },
    /* (An)       */ { { 12u, 3u, 0u }, { 12u, 3u, 0u }, { 20u, 3u, 2u },
                       { 20u, 3u, 2u }, { 20u, 3u, 2u }, { 24u, 4u, 2u },
                       { 26u, 4u, 2u }, { 24u, 4u, 2u }, { 28u, 5u, 2u } },
    /* (An)+      */ { { 12u, 3u, 0u }, { 12u, 3u, 0u }, { 20u, 3u, 2u },
                       { 20u, 3u, 2u }, { 20u, 3u, 2u }, { 24u, 4u, 2u },
                       { 26u, 4u, 2u }, { 24u, 4u, 2u }, { 28u, 5u, 2u } },
    /* -(An)      */ { { 14u, 3u, 0u }, { 14u, 3u, 0u }, { 22u, 3u, 2u },
                       { 22u, 3u, 2u }, { 22u, 3u, 2u }, { 26u, 4u, 2u },
                       { 28u, 4u, 2u }, { 26u, 4u, 2u }, { 30u, 5u, 2u } },
    /* (d16,An)   */ { { 16u, 4u, 0u }, { 16u, 4u, 0u }, { 24u, 4u, 2u },
                       { 24u, 4u, 2u }, { 24u, 4u, 2u }, { 28u, 5u, 2u },
                       { 30u, 5u, 2u }, { 28u, 5u, 2u }, { 32u, 6u, 2u } },
    /* (d8,An,Xn) */ { { 18u, 4u, 0u }, { 18u, 4u, 0u }, { 26u, 4u, 2u },
                       { 26u, 4u, 2u }, { 26u, 4u, 2u }, { 30u, 5u, 2u },
                       { 32u, 5u, 2u }, { 30u, 5u, 2u }, { 34u, 6u, 2u } },
    /* (xxx).W    */ { { 16u, 4u, 0u }, { 16u, 4u, 0u }, { 24u, 4u, 2u },
                       { 24u, 4u, 2u }, { 24u, 4u, 2u }, { 28u, 5u, 2u },
                       { 30u, 5u, 2u }, { 28u, 5u, 2u }, { 32u, 6u, 2u } },
    /* (xxx).L    */ { { 20u, 5u, 0u }, { 20u, 5u, 0u }, { 28u, 5u, 2u },
                       { 28u, 5u, 2u }, { 28u, 5u, 2u }, { 32u, 6u, 2u },
                       { 34u, 6u, 2u }, { 32u, 6u, 2u }, { 36u, 7u, 2u } },
    /* (d16,PC)   */ { { 16u, 4u, 0u }, { 16u, 4u, 0u }, { 24u, 4u, 2u },
                       { 24u, 4u, 2u }, { 24u, 4u, 2u }, { 28u, 5u, 2u },
                       { 30u, 5u, 2u }, { 28u, 5u, 2u }, { 32u, 5u, 2u } },
    /* (d8,PC,Xn) */ { { 18u, 4u, 0u }, { 18u, 4u, 0u }, { 26u, 4u, 2u },
                       { 26u, 4u, 2u }, { 26u, 4u, 2u }, { 30u, 5u, 2u },
                       { 32u, 5u, 2u }, { 30u, 5u, 2u }, { 34u, 6u, 2u } },
    /* #imm       */ { { 12u, 3u, 0u }, { 12u, 3u, 0u }, { 20u, 3u, 2u },
                       { 20u, 3u, 2u }, { 20u, 3u, 2u }, { 24u, 4u, 2u },
                       { 26u, 4u, 2u }, { 24u, 4u, 2u }, { 28u, 5u, 2u } },
};

/* The 62 timing constants that stood in am_cpu.c from R0326 to R0360,
 * one per hand-written MOVE handler, extracted from the source at
 * git HEAD before R0361 retired them. Columns: operand size in bytes,
 * canonical source index, MOVE destination index (the canonical index
 * with the An column removed), n, r, w. Cross-check (a) of ADR-0017
 * Decision 7 executes every one of them. */
static const uint8_t k_frozen_move_cells[62][6] = {
    { 1u,  0u,  0u,  4u,  1u,  0u },  /* MOVE.B DN,DN */
    { 1u,  0u,  1u,  8u,  1u,  1u },  /* MOVE.B DN,AI */
    { 1u,  0u,  2u,  8u,  1u,  1u },  /* MOVE.B DN,PI */
    { 1u,  0u,  3u,  8u,  1u,  1u },  /* MOVE.B DN,PD */
    { 1u,  0u,  4u, 12u,  2u,  1u },  /* MOVE.B DN,DI */
    { 1u,  0u,  5u, 14u,  2u,  1u },  /* MOVE.B DN,IX */
    { 1u,  0u,  6u, 12u,  2u,  1u },  /* MOVE.B DN,AW */
    { 1u,  0u,  7u, 16u,  3u,  1u },  /* MOVE.B DN,AL */
    { 1u,  2u,  0u,  8u,  2u,  0u },  /* MOVE.B AI,DN */
    { 1u,  3u,  0u,  8u,  2u,  0u },  /* MOVE.B PI,DN */
    { 1u,  4u,  0u, 10u,  2u,  0u },  /* MOVE.B PD,DN */
    { 1u,  5u,  0u, 12u,  3u,  0u },  /* MOVE.B DI,DN */
    { 1u,  6u,  0u, 14u,  3u,  0u },  /* MOVE.B IX,DN */
    { 1u,  7u,  0u, 12u,  3u,  0u },  /* MOVE.B AW,DN */
    { 1u,  8u,  0u, 16u,  4u,  0u },  /* MOVE.B AL,DN */
    { 1u,  9u,  0u, 12u,  3u,  0u },  /* MOVE.B PCDI,DN */
    { 1u, 10u,  0u, 14u,  3u,  0u },  /* MOVE.B PCIX,DN */
    { 1u, 11u,  0u,  8u,  2u,  0u },  /* MOVE.B IMM,DN */
    { 1u, 11u,  5u, 18u,  3u,  1u },  /* MOVE.B IMM,IX */
    { 2u,  0u,  0u,  4u,  1u,  0u },  /* MOVE.W DN,DN */
    { 2u,  0u,  1u,  8u,  1u,  1u },  /* MOVE.W DN,AI */
    { 2u,  0u,  2u,  8u,  1u,  1u },  /* MOVE.W DN,PI */
    { 2u,  0u,  3u,  8u,  1u,  1u },  /* MOVE.W DN,PD */
    { 2u,  0u,  4u, 12u,  2u,  1u },  /* MOVE.W DN,DI */
    { 2u,  0u,  5u, 14u,  2u,  1u },  /* MOVE.W DN,IX */
    { 2u,  0u,  6u, 12u,  2u,  1u },  /* MOVE.W DN,AW */
    { 2u,  0u,  7u, 16u,  3u,  1u },  /* MOVE.W DN,AL */
    { 2u,  2u,  0u,  8u,  2u,  0u },  /* MOVE.W AI,DN */
    { 2u,  3u,  0u,  8u,  2u,  0u },  /* MOVE.W PI,DN */
    { 2u,  4u,  0u, 10u,  2u,  0u },  /* MOVE.W PD,DN */
    { 2u,  5u,  0u, 12u,  3u,  0u },  /* MOVE.W DI,DN */
    { 2u,  6u,  0u, 14u,  3u,  0u },  /* MOVE.W IX,DN */
    { 2u,  7u,  0u, 12u,  3u,  0u },  /* MOVE.W AW,DN */
    { 2u,  8u,  0u, 16u,  4u,  0u },  /* MOVE.W AL,DN */
    { 2u,  9u,  0u, 12u,  3u,  0u },  /* MOVE.W PCDI,DN */
    { 2u, 10u,  0u, 14u,  3u,  0u },  /* MOVE.W PCIX,DN */
    { 2u, 11u,  0u,  8u,  2u,  0u },  /* MOVE.W IMM,DN */
    { 4u,  0u,  0u,  4u,  1u,  0u },  /* MOVE.L DN,DN */
    { 4u,  0u,  1u, 12u,  1u,  2u },  /* MOVE.L DN,AI */
    { 4u,  0u,  2u, 12u,  1u,  2u },  /* MOVE.L DN,PI */
    { 4u,  0u,  3u, 12u,  1u,  2u },  /* MOVE.L DN,PD */
    { 4u,  0u,  4u, 16u,  2u,  2u },  /* MOVE.L DN,DI */
    { 4u,  0u,  5u, 18u,  2u,  2u },  /* MOVE.L DN,IX */
    { 4u,  0u,  6u, 16u,  2u,  2u },  /* MOVE.L DN,AW */
    { 4u,  0u,  7u, 20u,  3u,  2u },  /* MOVE.L DN,AL */
    { 4u,  1u,  0u,  4u,  1u,  0u },  /* MOVE.L AN,DN */
    { 4u,  1u,  3u, 12u,  1u,  2u },  /* MOVE.L AN,PD */
    { 4u,  2u,  0u, 12u,  3u,  0u },  /* MOVE.L AI,DN */
    { 4u,  3u,  0u, 12u,  3u,  0u },  /* MOVE.L PI,DN */
    { 4u,  3u,  2u, 20u,  3u,  2u },  /* MOVE.L PI,PI */
    { 4u,  4u,  0u, 14u,  3u,  0u },  /* MOVE.L PD,DN */
    { 4u,  5u,  0u, 16u,  4u,  0u },  /* MOVE.L DI,DN */
    { 4u,  5u,  3u, 24u,  4u,  2u },  /* MOVE.L DI,PD */
    { 4u,  6u,  0u, 18u,  4u,  0u },  /* MOVE.L IX,DN */
    { 4u,  7u,  0u, 16u,  4u,  0u },  /* MOVE.L AW,DN */
    { 4u,  8u,  0u, 20u,  5u,  0u },  /* MOVE.L AL,DN */
    { 4u,  8u,  3u, 28u,  5u,  2u },  /* MOVE.L AL,PD */
    { 4u,  9u,  0u, 16u,  4u,  0u },  /* MOVE.L PCDI,DN */
    { 4u, 10u,  0u, 18u,  4u,  0u },  /* MOVE.L PCIX,DN */
    { 4u, 11u,  0u, 12u,  3u,  0u },  /* MOVE.L IMM,DN */
    { 4u, 11u,  3u, 20u,  3u,  2u },  /* MOVE.L IMM,PD */
    { 4u, 11u,  6u, 24u,  4u,  2u },  /* MOVE.L IMM,AW */
};

/* ------------------------------------------------------------------ */
/* Encoding, re-derived here rather than shared with the model         */
/* ------------------------------------------------------------------ */

/* The canonical EA index order, which is the 68000's own mode/register
 * encoding order and the printed tables' own row order. */
typedef struct ea_spec {
    const char *name;
    uint8_t mode;
    uint8_t reg; /* the sub-mode selector when mode == 7 */
} ea_spec_t;

static const ea_spec_t k_sources[12] = {
    { "Dn",         0u, 0u }, { "An",         1u, 0u },
    { "(An)",       2u, 0u }, { "(An)+",      3u, 0u },
    { "-(An)",      4u, 0u }, { "(d16,An)",   5u, 0u },
    { "(d8,An,Xn)", 6u, 0u }, { "(xxx).W",    7u, 0u },
    { "(xxx).L",    7u, 1u }, { "(d16,PC)",   7u, 2u },
    { "(d8,PC,Xn)", 7u, 3u }, { "#imm",       7u, 4u },
};

/* The eight MOVE destinations: the printed columns less An, which is
 * MOVEA's. Index i here is printed column (i == 0 ? 0 : i + 1). */
static const ea_spec_t k_destinations[8] = {
    { "Dn",         0u, 0u }, { "(An)",       2u, 0u },
    { "(An)+",      3u, 0u }, { "-(An)",      4u, 0u },
    { "(d16,An)",   5u, 0u }, { "(d8,An,Xn)", 6u, 0u },
    { "(xxx).W",    7u, 0u }, { "(xxx).L",    7u, 1u },
};

/* Size field (bits 13-12): 01 byte, 11 word, 10 long. */
static uint16_t size_field_of(uint8_t size)
{
    if (size == 1u) {
        return 1u;
    }
    return (size == 2u) ? 3u : 2u;
}

/* Destination REGISTER is bits 11-9 and destination MODE is bits 8-6 -
 * register BEFORE mode, the reverse of the source's mode-then-register
 * order. Getting this backwards is the classic MOVE bug. */
static uint16_t move_opcode(uint8_t size, const ea_spec_t *src, uint8_t src_reg,
                            const ea_spec_t *dst, uint8_t dst_reg)
{
    uint16_t src_r = (src->mode == 7u) ? src->reg : src_reg;
    uint16_t dst_r = (dst->mode == 7u) ? dst->reg : dst_reg;
    return (uint16_t)((size_field_of(size) << 12) | (dst_r << 9)
                      | ((uint16_t)dst->mode << 6) | ((uint16_t)src->mode << 3)
                      | src_r);
}

/* Extension bytes per operand, re-derived from the encoding rather
 * than read out of am_cpu.c. Note the byte immediate: a FULL word. */
static uint32_t ext_bytes_of(const ea_spec_t *ea, uint8_t size)
{
    if (ea->mode == 5u || ea->mode == 6u) {
        return 2u;
    }
    if (ea->mode != 7u) {
        return 0u;
    }
    switch (ea->reg) {
    case 0u: case 2u: case 3u:
        return 2u;
    case 1u:
        return 4u;
    default: /* #<data>: 2 at byte AND word, 4 at long */
        return (size == 4u) ? 4u : 2u;
    }
}

/* ------------------------------------------------------------------ */
/* 1. The 280-cell sweep                                               */
/* ------------------------------------------------------------------ */

/* R0402 - an odd address, so no handler can occupy it; purely a marker
 * that vector 4 was taken. See the parse-faithfulness loop below. */
#define MATRIX_VECFOUR_SENTINEL 0x00BADD01u

#define PC_BASE   0x00001000u
#define SRC_ADDR  0x00002000u
#define DST_ADDR  0x00003000u
#define SRC_LONG  0x89ABCDEFu
#define IMM_WORD  0x89ABu
#define DST_SEED  0x11111111u

/* Index register conventions: D2 indexes the An-based brief format
 * (value 0, so the address is the base register itself); D3 indexes
 * the PC-based brief format (value chosen so the address is SRC_ADDR).
 * Brief word = (A/D << 15) | (reg << 12) | (long << 11) | disp8. */
#define BRIEF_AN  ((uint16_t)0x2000u) /* index D2, word, disp 0 */
#define BRIEF_PC  ((uint16_t)0x3800u) /* index D3, long, disp 0 */

static void write_operand_extension(am_memory_t *memory, uint32_t at,
                                    const ea_spec_t *ea, uint8_t size,
                                    uint32_t base_for_pc)
{
    switch (ea->mode) {
    case 5u: /* (d16,An): displacement 0 - the address IS the base register */
        am_memory_write16(memory, at, 0x0000u);
        return;
    case 6u: /* (d8,An,Xn) */
        am_memory_write16(memory, at, BRIEF_AN);
        return;
    case 7u:
        switch (ea->reg) {
        case 0u: /* (xxx).W */
            am_memory_write16(memory, at, (uint16_t)(SRC_ADDR & 0xFFFFu));
            return;
        case 1u: /* (xxx).L */
            am_memory_write32(memory, at, SRC_ADDR);
            return;
        case 2u: /* (d16,PC): base is the extension word's OWN address */
            am_memory_write16(memory, at,
                              (uint16_t)((SRC_ADDR - base_for_pc) & 0xFFFFu));
            return;
        case 3u: /* (d8,PC,Xn) */
            am_memory_write16(memory, at, BRIEF_PC);
            return;
        default: /* #<data> */
            if (size == 4u) {
                am_memory_write32(memory, at, SRC_LONG);
            } else {
                am_memory_write16(memory, at, (uint16_t)IMM_WORD);
            }
            return;
        }
    default:
        return;
    }
}

static void write_destination_extension(am_memory_t *memory, uint32_t at,
                                        const ea_spec_t *ea)
{
    switch (ea->mode) {
    case 5u:
        am_memory_write16(memory, at, 0x0000u);
        return;
    case 6u:
        am_memory_write16(memory, at, BRIEF_AN);
        return;
    case 7u:
        if (ea->reg == 0u) {
            am_memory_write16(memory, at, (uint16_t)(DST_ADDR & 0xFFFFu));
        } else {
            am_memory_write32(memory, at, DST_ADDR);
        }
        return;
    default:
        return;
    }
}

/* What the cell should have moved, by source class and size. */
static uint32_t expected_value(const ea_spec_t *src, uint8_t size)
{
    if (src->mode == 0u || src->mode == 1u) { /* Dn / An hold SRC_LONG */
        if (size == 1u) {
            return SRC_LONG & 0x000000FFu;
        }
        return (size == 2u) ? (SRC_LONG & 0x0000FFFFu) : SRC_LONG;
    }
    if (src->mode == 7u && src->reg == 4u) { /* #<data> */
        if (size == 1u) {
            return IMM_WORD & 0x00FFu;
        }
        return (size == 2u) ? IMM_WORD : SRC_LONG;
    }
    /* A memory source reads the HIGH end of the long at SRC_ADDR. */
    if (size == 1u) {
        return (SRC_LONG >> 24) & 0xFFu;
    }
    return (size == 2u) ? ((SRC_LONG >> 16) & 0xFFFFu) : SRC_LONG;
}

static void test_the_280_cell_sweep(void)
{
    static am_memory_t memory;
    uint8_t sizes[3] = { 1u, 2u, 4u };
    int size_i;
    int si;
    int di;
    int executed = 0;
    int published_exact = 0;
    int published_unavailable = 0;

    printf("test_the_280_cell_sweep\n");
    am_memory_init(&memory);

    for (size_i = 0; size_i < 3; size_i++) {
        uint8_t size = sizes[size_i];
        const cell_t (*printed)[9] = (size == 4u) ? k_printed_l : k_printed_bw;

        for (si = 0; si < 12; si++) {
            const ea_spec_t *src = &k_sources[si];

            /* An is illegal as a source at byte size: those 8 cells are
             * why the matrix is 280 and not 288. */
            if (size == 1u && src->mode == 1u) {
                continue;
            }

            for (di = 0; di < 8; di++) {
                const ea_spec_t *dst = &k_destinations[di];
                am_cpu_t cpu = {0};
                uint16_t opcode;
                uint32_t src_ext;
                uint32_t dst_ext;
                uint32_t expected_pc;
                uint32_t value = expected_value(src, size);
                uint32_t got = 0u;
                cell_t want;
                int quarantined;
                char message[192];

                src_ext = ext_bytes_of(src, size);
                dst_ext = ext_bytes_of(dst, size);
                expected_pc = PC_BASE + 2u + src_ext + dst_ext;
                opcode = move_opcode(size, src, 0u, dst, 1u);
                want = printed[si][(di == 0) ? 0 : (di + 1)];
                quarantined = (want.n == 0u);

                am_cpu_init(&cpu);
                am_memory_write16(&memory, PC_BASE, opcode);
                write_operand_extension(&memory, PC_BASE + 2u, src, size,
                                        PC_BASE + 2u);
                write_destination_extension(&memory, PC_BASE + 2u + src_ext, dst);
                am_memory_write32(&memory, SRC_ADDR, SRC_LONG);
                am_memory_write32(&memory, DST_ADDR, DST_SEED);

                cpu.pc = PC_BASE;
                cpu.d[0] = SRC_LONG;                    /* the Dn source */
                cpu.d[1] = DST_SEED;                    /* the Dn destination */
                cpu.d[2] = 0u;                          /* An-based brief index */
                cpu.d[3] = SRC_ADDR - (PC_BASE + 2u);   /* PC-based brief index */
                /* A predecrement operand is set one operand-width high, so
                 * that every cell's effective address is the same whatever
                 * its mode: source SRC_ADDR, destination DST_ADDR. */
                cpu.a[0] = (src->mode == 1u) ? SRC_LONG
                         : ((src->mode == 4u) ? (SRC_ADDR + size) : SRC_ADDR);
                cpu.a[1] = (dst->mode == 4u) ? (DST_ADDR + size) : DST_ADDR;

                snprintf(message, sizeof(message),
                         "MOVE.%c %s,%s executes",
                         (size == 1u) ? 'B' : ((size == 2u) ? 'W' : 'L'),
                         src->name, dst->name);
                if (am_cpu_execute_instruction(&cpu, &memory) == AM_OK) {
                    executed++;
                    CHECK(1, message);
                } else {
                    CHECK(0, message);
                    continue;
                }

                snprintf(message, sizeof(message),
                         "MOVE.%c %s,%s advances pc by %u",
                         (size == 1u) ? 'B' : ((size == 2u) ? 'W' : 'L'),
                         src->name, dst->name,
                         (unsigned)(2u + src_ext + dst_ext));
                CHECK(cpu.pc == expected_pc, message);

                if (dst->mode == 0u) {
                    /* A register destination is masked-preserve: only the
                     * operand's own width is overwritten, so the check is
                     * against the seeded register with that field replaced. */
                    uint32_t want_register;
                    if (size == 1u) {
                        want_register = (DST_SEED & 0xFFFFFF00u) | (value & 0xFFu);
                    } else if (size == 2u) {
                        want_register = (DST_SEED & 0xFFFF0000u) | (value & 0xFFFFu);
                    } else {
                        want_register = value;
                    }
                    got = (cpu.d[1] == want_register) ? value : cpu.d[1];
                } else if (size == 1u) {
                    uint8_t byte_value = 0u;
                    am_memory_read8(&memory, DST_ADDR, &byte_value);
                    got = byte_value;
                } else if (size == 2u) {
                    uint16_t word_value = 0u;
                    am_memory_read16(&memory, DST_ADDR, &word_value);
                    got = word_value;
                } else {
                    am_memory_read32(&memory, DST_ADDR, &got);
                }
                snprintf(message, sizeof(message),
                         "MOVE.%c %s,%s lands 0x%08lX at its destination",
                         (size == 1u) ? 'B' : ((size == 2u) ? 'W' : 'L'),
                         src->name, dst->name, (unsigned long)value);
                CHECK(got == value, message);

                if (quarantined) {
                    published_unavailable++;
                    snprintf(message, sizeof(message),
                             "MOVE.%c %s,%s publishes UNAVAILABLE - the ADR-0014 "
                             "Decision 5 quarantine, no value adopted",
                             (size == 1u) ? 'B' : ((size == 2u) ? 'W' : 'L'),
                             src->name, dst->name);
                    CHECK(cpu.last_instruction_timing.kind
                              == (uint16_t)AM_CPU_TIMING_KIND_UNAVAILABLE &&
                          cpu.last_instruction_timing.n == 0u &&
                          cpu.last_instruction_timing.r == 0u &&
                          cpu.last_instruction_timing.w == 0u, message);
                } else {
                    published_exact++;
                    snprintf(message, sizeof(message),
                             "MOVE.%c %s,%s publishes its printed cell %u(%u/%u)",
                             (size == 1u) ? 'B' : ((size == 2u) ? 'W' : 'L'),
                             src->name, dst->name,
                             (unsigned)want.n, (unsigned)want.r, (unsigned)want.w);
                    CHECK(cpu.last_instruction_timing.kind
                              == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
                          cpu.last_instruction_timing.n == want.n &&
                          cpu.last_instruction_timing.r == want.r &&
                          cpu.last_instruction_timing.w == want.w, message);
                }
            }
        }
    }

    CHECK(executed == 280,
          "*** all 280 legal MOVE cells execute - the matrix is closed");
    CHECK(published_exact == 280 && published_unavailable == 0,
          "*** 279 cells publish EXACT and exactly ONE publishes UNAVAILABLE");
}

/* The eight cells that are NOT legal: An as a source at byte size. */
static void test_the_eight_illegal_byte_an_source_cells_stay_rejected(void)
{
    static am_memory_t memory;
    int di;
    int rejected = 0;

    printf("test_the_eight_illegal_byte_an_source_cells_stay_rejected\n");
    am_memory_init(&memory);

    for (di = 0; di < 8; di++) {
        am_cpu_t cpu = {0};
        am_cpu_t before;
        uint16_t opcode = move_opcode(1u, &k_sources[1], 0u, &k_destinations[di], 1u);
        char message[160];

        am_cpu_init(&cpu);
        am_memory_write16(&memory, PC_BASE, opcode);
        am_memory_write32(&memory, 0x00000010u, MATRIX_VECFOUR_SENTINEL);
        cpu.pc = PC_BASE;
        cpu.ssp = 0x00003000u;
        cpu.sr = AM_CPU_SR_SUPERVISOR;
        before = cpu;

        /* R0402 / ADR-0021: "still NOT_IMPLEMENTED" became "raises
         * Illegal Instruction". The property is unchanged and sharper:
         * MOVE.B with an An SOURCE is illegal because address registers
         * do not support byte-sized operands, and what matters is that
         * it does not execute as something else. */
        snprintf(message, sizeof(message),
                 "MOVE.B An,%s (0x%04X) raises Illegal Instruction - An cannot hold "
                 "a byte, so this encoding is genuinely illegal",
                 k_destinations[di].name, (unsigned)opcode);
        if (am_cpu_execute_instruction(&cpu, &memory) == AM_OK
            && cpu.pc == MATRIX_VECFOUR_SENTINEL
            && cpu.ssp == before.ssp - 6u
            && memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0
            && memcmp(before.a, cpu.a, sizeof(cpu.a)) == 0) {
            rejected++;
            CHECK(1, message);
        } else {
            CHECK(0, message);
        }
    }
    CHECK(rejected == 8, "*** 288 - 8 = 280: the eight illegal cells stay illegal");
}

/* ------------------------------------------------------------------ */
/* 2. H-EA1: the side-effect combinations that had no witness          */
/* ------------------------------------------------------------------ */

static void test_move_l_pd_ai_same_register_reads_the_decremented_address(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_move_l_pd_ai_same_register_reads_the_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L -(A3),(A3): source predecrement commits BEFORE the
     * destination's effective address is computed, so the write lands at
     * the decremented address - the value is copied onto itself. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[4], 3u,
                                                    &k_destinations[1], 3u));
    am_memory_write32(&memory, 0x00002000u, 0xAABBCCDDu);
    am_memory_write32(&memory, 0x00002004u, 0x55667788u);
    cpu.pc = PC_BASE;
    cpu.a[3] = 0x00002004u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L -(A3),(A3) executes");
    CHECK(cpu.a[3] == 0x00002000u,
          "A3 nets -4: the source predecrement is committed, the destination "
          "(A3) has no side effect of its own");
    am_memory_read32(&memory, 0x00002000u, &stored);
    CHECK(stored == 0xAABBCCDDu,
          "*** the destination address was computed AFTER the source's side "
          "effect: the write landed at the DECREMENTED A3, not at the original");
    am_memory_read32(&memory, 0x00002004u, &stored);
    CHECK(stored == 0x55667788u,
          "...and nothing was written at the original A3");
}

static void test_move_l_pi_pd_same_register_nets_zero(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_move_l_pi_pd_same_register_nets_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L (A3)+,-(A3): +4 then -4, and the write lands back at the
     * address the read came from. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[3], 3u,
                                                    &k_destinations[3], 3u));
    am_memory_write32(&memory, 0x00002000u, 0x0F0F0F0Fu);
    cpu.pc = PC_BASE;
    cpu.a[3] = 0x00002000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L (A3)+,-(A3) executes");
    CHECK(cpu.a[3] == 0x00002000u,
          "*** A3 nets zero: +4 from the source postincrement, then -4 from the "
          "destination predecrement computed on the ALREADY-incremented A3");
    am_memory_read32(&memory, 0x00002000u, &stored);
    CHECK(stored == 0x0F0F0F0Fu, "the long was copied onto itself");
}

static void test_move_l_pd_pd_same_register_nets_eight(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_move_l_pd_pd_same_register_nets_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L -(A3),-(A3): the mirror of R0360's frozen (A3)+,(A3)+ case. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[4], 3u,
                                                    &k_destinations[3], 3u));
    am_memory_write32(&memory, 0x00002004u, 0xDEADBEEFu);
    am_memory_write32(&memory, 0x00002000u, 0u);
    cpu.pc = PC_BASE;
    cpu.a[3] = 0x00002008u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L -(A3),-(A3) executes");
    CHECK(cpu.a[3] == 0x00002000u,
          "*** A3 nets -8: the source decrement is committed before the "
          "destination's own address is computed");
    am_memory_read32(&memory, 0x00002000u, &stored);
    CHECK(stored == 0xDEADBEEFu,
          "the value read from A3-4 was written to A3-8");
}

static void test_pi_source_increment_stands_when_the_destination_write_fails(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_pi_source_increment_stands_when_the_destination_write_fails\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L (A3)+,(A4) with the destination write faulted. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[3], 3u,
                                                    &k_destinations[1], 4u));
    am_memory_write32(&memory, 0x00002000u, 0x12345678u);
    am_memory_write32(&memory, 0x00004000u, 0u);
    cpu.pc = PC_BASE;
    cpu.a[3] = 0x00002000u;
    cpu.a[4] = 0x00004000u;

    memfault_fail_address(0x00004000u);
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination write at the injected fault fails");
    memfault_reset();

    CHECK(cpu.a[3] == 0x00002004u,
          "*** PER-OPERAND COMMIT: the source postincrement STANDS - it is never "
          "rolled back by a later failure in the same instruction");
    CHECK(cpu.pc == PC_BASE,
          "pc did NOT advance: it moves only after BOTH operands have succeeded");
    am_memory_read32(&memory, 0x00004000u, &stored);
    CHECK(stored == 0u, "and nothing was written at the destination");
}

static void test_pd_source_decrement_stands_when_the_destination_write_fails(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_pd_source_decrement_stands_when_the_destination_write_fails\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L -(A3),(A4) with the destination write faulted. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[4], 3u,
                                                    &k_destinations[1], 4u));
    am_memory_write32(&memory, 0x00002000u, 0x12345678u);
    cpu.pc = PC_BASE;
    cpu.a[3] = 0x00002004u;
    cpu.a[4] = 0x00004000u;

    memfault_fail_address(0x00004000u);
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination write at the injected fault fails");
    memfault_reset();

    CHECK(cpu.a[3] == 0x00002000u,
          "*** PER-OPERAND COMMIT: the source predecrement STANDS after a failing "
          "destination write - the opposite of the ADDX/ABCD family's convention, "
          "which R0361 deliberately does not touch");
    CHECK(cpu.pc == PC_BASE, "pc did NOT advance");
}

static void test_a_failing_source_read_leaves_its_own_register_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    static am_memory_t memory;

    printf("test_a_failing_source_read_leaves_its_own_register_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[3], 3u,
                                                    &k_destinations[1], 4u));
    cpu.pc = PC_BASE;
    cpu.a[3] = 0x00002000u;
    cpu.a[4] = 0x00004000u;
    before = cpu;

    memfault_fail_address(0x00002000u);
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read at the injected fault fails");
    memfault_reset();
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "*** a failure BEFORE the access leaves the register untouched: A3 was "
          "NOT incremented, and the cpu is byte-for-byte unchanged");
}

/* ------------------------------------------------------------------ */
/* 3. The field-order trap                                             */
/* ------------------------------------------------------------------ */

static void test_the_destination_register_is_bits_eleven_to_nine(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint16_t opcode;

    printf("test_the_destination_register_is_bits_eleven_to_nine\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L D2,D5: source register 2 in bits 2-0, destination register
     * 5 in bits 11-9. Reversing the destination's reg/mode order - the
     * classic MOVE bug - would decode this as something else entirely. */
    opcode = move_opcode(4u, &k_sources[0], 2u, &k_destinations[0], 5u);
    CHECK(opcode == 0x2A02u,
          "MOVE.L D2,D5 encodes as 0x2A02 - dst REGISTER 5 in bits 11-9, dst MODE "
          "000 in bits 8-6, src mode 000 in bits 5-3, src REGISTER 2 in bits 2-0");
    am_memory_write16(&memory, PC_BASE, opcode);
    cpu.pc = PC_BASE;
    cpu.d[2] = 0xCAFEBABEu;
    cpu.d[5] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D2,D5 executes");
    CHECK(cpu.d[5] == 0xCAFEBABEu && cpu.d[2] == 0xCAFEBABEu,
          "*** D5 received D2's value: the destination register came from bits "
          "11-9 and the source register from bits 2-0, not the reverse");
}

static void test_the_destination_mode_is_bits_eight_to_six(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_the_destination_mode_is_bits_eight_to_six\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L D1,(A6): destination mode 010 in bits 8-6, destination
     * register 6 in bits 11-9. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[0], 1u,
                                                    &k_destinations[1], 6u));
    cpu.pc = PC_BASE;
    cpu.d[1] = 0x0BADF00Du;
    cpu.a[6] = 0x00003000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D1,(A6) executes");
    am_memory_read32(&memory, 0x00003000u, &stored);
    CHECK(stored == 0x0BADF00Du,
          "*** the destination MODE came from bits 8-6 (010, memory indirect) and "
          "its base register from bits 11-9 (A6)");
}

/* ------------------------------------------------------------------ */
/* 4. Masked-preserve and widen-for-flags-only                         */
/* ------------------------------------------------------------------ */

static void test_byte_destination_register_preserves_its_upper_bits(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_byte_destination_register_preserves_its_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(1u, &k_sources[0], 0u,
                                                    &k_destinations[0], 1u));
    cpu.pc = PC_BASE;
    cpu.d[0] = 0x1234567Fu;
    cpu.d[1] = 0xAABBCCDDu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,D1 executes");
    CHECK(cpu.d[1] == 0xAABBCC7Fu,
          "*** MASKED-PRESERVE: only D1's low BYTE is overwritten; bits 31-8 "
          "survive untouched, and the stored value is not zero- or sign-extended");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u && (cpu.sr & AM_CPU_SR_Z) == 0u,
          "N and Z come from the BYTE 0x7F, not from the stored 0xAABBCC7F");
}

static void test_word_destination_register_preserves_its_upper_bits(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_word_destination_register_preserves_its_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(2u, &k_sources[0], 0u,
                                                    &k_destinations[0], 1u));
    cpu.pc = PC_BASE;
    cpu.d[0] = 0x12347FFFu;
    cpu.d[1] = 0xAABBCCDDu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D0,D1 executes");
    CHECK(cpu.d[1] == 0xAABB7FFFu,
          "*** MASKED-PRESERVE at word size: only D1's low 16 bits are overwritten");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u,
          "N comes from the WORD 0x7FFF, not from the stored 0xAABB7FFF whose "
          "bit 31 is set");
}

static void test_widen_for_flags_only_sets_n_from_the_operands_own_width(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_widen_for_flags_only_sets_n_from_the_operands_own_width\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(1u, &k_sources[0], 0u,
                                                    &k_destinations[0], 1u));
    cpu.pc = PC_BASE;
    cpu.d[0] = 0x00000080u; /* byte 0x80: NEGATIVE at byte width */
    cpu.d[1] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D0,D1 executes");
    CHECK(cpu.d[1] == 0x00000080u,
          "the STORED value is the plain byte - never sign-extended");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "*** WIDEN-FOR-FLAGS-ONLY: N is set because the BYTE 0x80 is negative, "
          "even though the stored 32-bit value 0x00000080 is positive");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u && (cpu.sr & AM_CPU_SR_V) == 0u &&
          (cpu.sr & AM_CPU_SR_C) == 0u,
          "Z clear, V and C unconditionally cleared");
}

static void test_move_from_an_sets_flags_where_movea_would_not(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_move_from_an_sets_flags_where_movea_would_not\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(2u, &k_sources[1], 4u,
                                                    &k_destinations[0], 1u));
    cpu.pc = PC_BASE;
    cpu.a[4] = 0x00008000u; /* low word 0x8000: negative at WORD width */
    cpu.d[1] = 0x11110000u;
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_X);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W A4,D1 executes");
    CHECK(cpu.d[1] == 0x11118000u, "A4's LOW WORD only, D1's upper bits preserved");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u,
          "*** MOVE from an address register SETS N/Z (only MOVEA suppresses them) "
          "and leaves X untouched");
}

/* ------------------------------------------------------------------ */
/* 5. (xxx).W sign extension, and the byte immediate's full word       */
/* ------------------------------------------------------------------ */

static void test_absolute_short_is_sign_extended_not_zero_extended(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_absolute_short_is_sign_extended_not_zero_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.W D0,(0x8010).W. Sign-extended the address is 0xFFFF8010,
     * which the historical map decodes into the ROM window; zero-extended
     * it would be 0x00008010, inside chip RAM. Asserting that chip RAM is
     * NOT touched proves the sign extension without depending on where
     * the sign-extended address lands. */
    am_memory_write16(&memory, PC_BASE, move_opcode(2u, &k_sources[0], 0u,
                                                    &k_destinations[6], 0u));
    am_memory_write16(&memory, PC_BASE + 2u, 0x8010u);
    am_memory_write32(&memory, 0x00008010u, 0x00000000u);
    cpu.pc = PC_BASE;
    cpu.d[0] = 0x0000FACEu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.W D0,(0x8010).W executes");
    am_memory_read32(&memory, 0x00008010u, &stored);
    CHECK(stored == 0x00000000u,
          "*** (xxx).W is SIGN-extended: 0x8010 addressed 0xFFFF8010, NOT the "
          "zero-extended 0x00008010 - which is still untouched");
}

static void test_absolute_short_source_reads_the_sign_extended_address(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_absolute_short_source_reads_the_sign_extended_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(2u, &k_sources[7], 0u,
                                                    &k_destinations[0], 1u));
    am_memory_write16(&memory, PC_BASE + 2u, 0x7000u); /* positive: 0x00007000 */
    am_memory_write16(&memory, 0x00007000u, 0xBEEFu);
    cpu.pc = PC_BASE;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.W (0x7000).W,D1 executes");
    CHECK((cpu.d[1] & 0xFFFFu) == 0xBEEFu && cpu.pc == PC_BASE + 4u,
          "a POSITIVE absolute-short address sign-extends to itself, and the "
          "instruction is 4 bytes long");
}

static void test_byte_immediate_consumes_a_full_extension_word(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;

    printf("test_byte_immediate_consumes_a_full_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(1u, &k_sources[11], 0u,
                                                    &k_destinations[0], 1u));
    am_memory_write16(&memory, PC_BASE + 2u, 0xFF42u); /* high byte is junk */
    cpu.pc = PC_BASE;
    cpu.d[1] = 0xAAAAAAAAu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B #imm,D1 executes");
    CHECK(cpu.d[1] == 0xAAAAAA42u,
          "*** the byte immediate is the LOW BYTE of a full extension word: 0x42, "
          "and the high byte 0xFF is discarded, not moved");
    CHECK(cpu.pc == PC_BASE + 4u,
          "*** pc advances by FOUR, not three: a byte immediate occupies a whole "
          "16-bit extension word (the R0057 rule)");
}

static void test_long_immediate_to_absolute_long_is_ten_bytes(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t stored = 0u;

    printf("test_long_immediate_to_absolute_long_is_ten_bytes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* The matrix's longest instruction: 2 + 4 + 4 = 10 bytes, and the
     * proof that the SOURCE's extension words precede the
     * DESTINATION's. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[11], 0u,
                                                    &k_destinations[7], 0u));
    am_memory_write32(&memory, PC_BASE + 2u, 0x13579BDFu);
    am_memory_write32(&memory, PC_BASE + 6u, 0x00003100u);
    cpu.pc = PC_BASE;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L #imm,(xxx).L executes");
    am_memory_read32(&memory, 0x00003100u, &stored);
    CHECK(stored == 0x13579BDFu,
          "*** the SOURCE's two immediate words sit at pc+2 and the DESTINATION's "
          "two address words at pc+6 - source extension words come first");
    CHECK(cpu.pc == PC_BASE + 10u,
          "*** pc advances by 10, the matrix's maximum instruction length");
}

/* ------------------------------------------------------------------ */
/* 6. Address Error on an odd destination                              */
/* ------------------------------------------------------------------ */

static void test_odd_destination_raises_address_error_with_the_instructions_own_pc(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t pushed_pc = 0u;
    uint32_t fault_address = 0u;

    printf("test_odd_destination_raises_address_error_with_the_instructions_own_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    /* MOVE.L (A0)+,(A1) with A1 odd: the source postincrement succeeds
     * and commits, THEN the destination write traps. */
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[3], 0u,
                                                    &k_destinations[1], 1u));
    am_memory_write32(&memory, SRC_ADDR, 0x11223344u);
    cpu.pc = PC_BASE;
    cpu.a[0] = SRC_ADDR;
    cpu.a[1] = 0x00003001u; /* odd */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "the Address Error trap itself succeeds, so the instruction returns AM_OK");
    am_memory_read32(&memory, cpu.ssp + 10u, &pushed_pc);
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_address);
    /* R0565 ADR-0011 A1 (CC-47, RATIFIED 2026-11-22): amended where it lives. MOVE.L (A0)+,(A1) has no extension words, so the
     * destination fault stacks X + 2. Was: the instruction's own address (+0). The pc itself still advances only after both operands
     * succeed - the stacked value is computed from X and the executing opcode. */
    CHECK(pushed_pc == PC_BASE + 2u,
          "*** the Group-0 frame carries X + 2 + E (R0565 ADR-0011 A1, CC-47) - pc is advanced "
          "only after BOTH operands succeed, never between them, so the frame is computed from X");
    CHECK(fault_address == 0x00003001u,
          "the frame's fault address is the odd destination address");
    CHECK(cpu.a[0] == SRC_ADDR + 4u,
          "and the source postincrement, which succeeded first, still stands");
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_CONVENTION,
          "the trap published its OWN cell - the instruction's cell was not "
          "published over it");
}

static void test_odd_source_raises_address_error_before_any_side_effect(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint32_t pushed_pc = 0u;

    printf("test_odd_source_raises_address_error_before_any_side_effect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, PC_BASE, move_opcode(4u, &k_sources[3], 0u,
                                                    &k_destinations[1], 1u));
    cpu.pc = PC_BASE;
    cpu.a[0] = 0x00002001u; /* odd source */
    cpu.a[1] = 0x00003000u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "the Address Error trap on the SOURCE succeeds");
    am_memory_read32(&memory, cpu.ssp + 10u, &pushed_pc);
    /* R0565 ADR-0011 A1 (CC-47): amended where it lives - a source fault of MOVE.L (A0)+,(A1) stacks X + 2. Was: +0. */
    CHECK(pushed_pc == PC_BASE + 2u, "the frame carries X + 2 (R0565 ADR-0011 A1, CC-47; was the instruction's own pc)");
    CHECK(cpu.a[0] == 0x00002001u,
          "*** a trap BEFORE the access leaves the register untouched: A0 was NOT "
          "incremented");
}

static void test_byte_accesses_never_raise_address_error(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint8_t stored = 0u;

    printf("test_byte_accesses_never_raise_address_error\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, PC_BASE, move_opcode(1u, &k_sources[2], 0u,
                                                    &k_destinations[1], 1u));
    am_memory_write8(&memory, 0x00002001u, 0x5Au);
    cpu.pc = PC_BASE;
    cpu.a[0] = 0x00002001u; /* odd - legal for a BYTE access */
    cpu.a[1] = 0x00003001u; /* odd - legal for a BYTE access */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B (A0),(A1) executes");
    am_memory_read8(&memory, 0x00003001u, &stored);
    CHECK(stored == 0x5Au && cpu.pc == PC_BASE + 2u,
          "*** byte accesses at ODD addresses complete normally on both sides - "
          "hardware imposes no byte alignment (ADR-0011)");
}

/* ------------------------------------------------------------------ */
/* 7a. The three timing cross-checks (ADR-0017 Decision 7)             */
/* ------------------------------------------------------------------ */

/* Executes one MOVE cell in a clean environment and reports what it
 * published. Returns 0 if the cell did not execute. */
static int run_move_cell(uint8_t size, int si, int di,
                         am_cpu_instruction_timing_t *out)
{
    static am_memory_t memory;
    const ea_spec_t *src = &k_sources[si];
    const ea_spec_t *dst = &k_destinations[di];
    am_cpu_t cpu = {0};
    uint32_t src_ext = ext_bytes_of(src, size);

    am_memory_init(&memory);
    am_cpu_init(&cpu);
    am_memory_write16(&memory, PC_BASE, move_opcode(size, src, 0u, dst, 1u));
    write_operand_extension(&memory, PC_BASE + 2u, src, size, PC_BASE + 2u);
    write_destination_extension(&memory, PC_BASE + 2u + src_ext, dst);
    am_memory_write32(&memory, SRC_ADDR, SRC_LONG);
    cpu.pc = PC_BASE;
    cpu.d[0] = SRC_LONG;
    cpu.d[2] = 0u;
    cpu.d[3] = SRC_ADDR - (PC_BASE + 2u);
    cpu.a[0] = (src->mode == 1u) ? SRC_LONG
             : ((src->mode == 4u) ? (SRC_ADDR + size) : SRC_ADDR);
    cpu.a[1] = (dst->mode == 4u) ? (DST_ADDR + size) : DST_ADDR;

    if (am_cpu_execute_instruction(&cpu, &memory) != AM_OK) {
        return 0;
    }
    *out = cpu.last_instruction_timing;
    return 1;
}

/* MOVEA: destination mode 001, the printed tables' ninth column. Word
 * and long only. */
static int run_movea_cell(uint8_t size, int si, am_cpu_instruction_timing_t *out)
{
    static am_memory_t memory;
    const ea_spec_t *src = &k_sources[si];
    am_cpu_t cpu = {0};
    uint16_t opcode;
    uint16_t src_r = (src->mode == 7u) ? src->reg : 0u;

    am_memory_init(&memory);
    am_cpu_init(&cpu);
    opcode = (uint16_t)((size_field_of(size) << 12) | (1u << 9) | (1u << 6)
                        | ((uint16_t)src->mode << 3) | src_r);
    am_memory_write16(&memory, PC_BASE, opcode);
    write_operand_extension(&memory, PC_BASE + 2u, src, size, PC_BASE + 2u);
    am_memory_write32(&memory, SRC_ADDR, SRC_LONG);
    cpu.pc = PC_BASE;
    cpu.d[0] = SRC_LONG;
    cpu.d[2] = 0u;
    cpu.d[3] = SRC_ADDR - (PC_BASE + 2u);
    cpu.a[0] = (src->mode == 1u) ? SRC_LONG
             : ((src->mode == 4u) ? (SRC_ADDR + size) : SRC_ADDR);

    if (am_cpu_execute_instruction(&cpu, &memory) != AM_OK) {
        return 0;
    }
    *out = cpu.last_instruction_timing;
    return 1;
}

static void test_cross_check_a_the_sixty_two_frozen_constants(void)
{
    int i;
    int matches = 0;

    printf("test_cross_check_a_the_sixty_two_frozen_constants\n");
    for (i = 0; i < 62; i++) {
        am_cpu_instruction_timing_t got;
        uint8_t size = k_frozen_move_cells[i][0];
        if (run_move_cell(size, (int)k_frozen_move_cells[i][1],
                          (int)k_frozen_move_cells[i][2], &got) &&
            got.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
            got.n == k_frozen_move_cells[i][3] &&
            got.r == k_frozen_move_cells[i][4] &&
            got.w == k_frozen_move_cells[i][5]) {
            matches++;
        }
    }
    CHECK(matches == 62,
          "*** CROSS-CHECK (a): all 62 timing constants that R0008-R0360 "
          "transcribed by hand, one per retired MOVE handler, are reproduced by "
          "the tables that replaced them - 62/62, 0 mismatches");
}

static void test_cross_check_b_moveas_twenty_four_constants(void)
{
    int si;
    int matches = 0;
    int attempted = 0;

    printf("test_cross_check_b_moveas_twenty_four_constants\n");
    for (si = 0; si < 12; si++) {
        int pass;
        for (pass = 0; pass < 2; pass++) {
            uint8_t size = (pass == 0) ? 2u : 4u;
            const cell_t *want = (size == 4u) ? &k_printed_l[si][1]
                                              : &k_printed_bw[si][1];
            am_cpu_instruction_timing_t got;
            attempted++;
            if (run_movea_cell(size, si, &got) &&
                got.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
                got.n == want->n && got.r == want->r && got.w == want->w) {
                matches++;
            }
        }
    }
    CHECK(attempted == 24 && matches == 24,
          "*** CROSS-CHECK (b): MOVEA's 24 frozen constants reproduce the An "
          "COLUMN of this file's own transcription - 24/24, 0 mismatches. That "
          "column pins a part of Tables 8-2/8-3 no MOVE cell can ever reach");
}

static void test_cross_check_c_the_additive_structural_invariant(void)
{
    /* n = 4 + s[src] + d[dst], r = 1 + sr[src] + dext[dst],
     * w = 0 for a register destination, else 1 at byte/word and 2 at
     * long. The vectors are read off the printed tables' own first row
     * and first column - the decomposition, not a second copy of the
     * cells. */
    static const uint8_t s_bw[12]  = { 0u, 0u, 4u, 4u, 6u, 8u, 10u, 8u, 12u, 8u, 10u, 4u };
    static const uint8_t d_bw[9]   = { 0u, 0u, 4u, 4u, 4u, 8u, 10u, 8u, 12u };
    static const uint8_t sr_bw[12] = { 0u, 0u, 1u, 1u, 1u, 2u, 2u, 2u, 3u, 2u, 2u, 1u };
    static const uint8_t s_l[12]   = { 0u, 0u, 8u, 8u, 10u, 12u, 14u, 12u, 16u, 12u, 14u, 8u };
    static const uint8_t d_l[9]    = { 0u, 0u, 8u, 8u, 8u, 12u, 14u, 12u, 16u };
    static const uint8_t sr_l[12]  = { 0u, 0u, 2u, 2u, 2u, 3u, 3u, 3u, 4u, 3u, 3u, 2u };
    static const uint8_t dext[9]   = { 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 2u };
    int pass;
    int si;
    int di;
    int consistent = 0;
    int violations = 0;
    int withheld = 0;
    int withheld_is_the_quarantined_cell = 0;

    printf("test_cross_check_c_the_additive_structural_invariant\n");
    for (pass = 0; pass < 2; pass++) {
        const cell_t (*table)[9] = (pass == 0) ? k_printed_bw : k_printed_l;
        const uint8_t *s = (pass == 0) ? s_bw : s_l;
        const uint8_t *d = (pass == 0) ? d_bw : d_l;
        const uint8_t *sr = (pass == 0) ? sr_bw : sr_l;
        uint16_t memory_w = (pass == 0) ? 1u : 2u;

        for (si = 0; si < 12; si++) {
            for (di = 0; di < 9; di++) {
                const cell_t *c = &table[si][di];
                uint16_t want_n;
                uint16_t want_r;
                uint16_t want_w;

                if (c->n == 0u) { /* a withheld cell carries no value */
                    withheld++;
                    continue;
                }
                want_n = (uint16_t)(4u + s[si] + d[di]);
                want_r = (uint16_t)(1u + sr[si] + dext[di]);
                want_w = (di <= 1) ? 0u : memory_w;
                if (c->n == want_n && c->r == want_r && c->w == want_w) {
                    consistent++;
                } else {
                    violations++;
                    if (pass == 1 && si == 9 && di == 8) {
                        withheld_is_the_quarantined_cell = 1; /* the F-10 cell */
                    }
                    printf("    additive violation: table %s row %d col %d "
                           "printed %u(%u/%u) model %u(%u/%u)\n",
                           (pass == 0) ? "8-2" : "8-3", si, di,
                           (unsigned)c->n, (unsigned)c->r, (unsigned)c->w,
                           (unsigned)want_n, (unsigned)want_r, (unsigned)want_w);
                }
            }
        }
    }

    CHECK(consistent == 215 && withheld == 0,
          "*** CROSS-CHECK (c): the additive structural invariant reproduces 215 "
          "of the 216 cells of Tables 8-2/8-3 exactly - the second, "
          "differently-shaped record ADR-0014 Decision 4 requires - and NO cell "
          "is withheld any more, R0391 having resolved the last one by page image");
    CHECK(violations == 1 && withheld_is_the_quarantined_cell == 1,
          "*** the exception list still has EXACTLY ONE entry, and it is finding "
          "F-10: Table 8-3, row (d16,PC), column (xxx).L. What changed at R0391 is "
          "its NATURE - it was a cell whose value was withheld, and it is now a "
          "cell whose printed value is page-verified and disagrees with the "
          "structure. Verified, not regularised: r/w hold the DOCUMENTED counts "
          "(ADR-0014 Decision 1), so the page's 5 stands against the structure's 6");
}

/* ------------------------------------------------------------------ */
/* 7b. Dispatch-table disjointness                                     */
/* ------------------------------------------------------------------ */

#ifndef AM_SOURCE_DIR
#define AM_SOURCE_DIR "."
#endif

#define MAX_CONSTANTS 4096
#define MAX_ROWS      4096

typedef struct named_constant {
    char name[64];
    uint16_t value;
} named_constant_t;

static named_constant_t g_constants[MAX_CONSTANTS];
static int g_constant_count = 0;
static uint16_t g_row_mask[MAX_ROWS];
static uint16_t g_row_match[MAX_ROWS];
static int g_row_count = 0;
static unsigned char g_hits[65536];
static unsigned char g_implemented[65536];

static int parse_hex_u16(const char *text, uint16_t *out)
{
    unsigned long value = 0u;
    int digits = 0;
    if (text[0] != '0' || (text[1] != 'x' && text[1] != 'X')) {
        return 0;
    }
    text += 2;
    while (*text != '\0') {
        int digit;
        if (*text >= '0' && *text <= '9') {
            digit = *text - '0';
        } else if (*text >= 'a' && *text <= 'f') {
            digit = *text - 'a' + 10;
        } else if (*text >= 'A' && *text <= 'F') {
            digit = *text - 'A' + 10;
        } else {
            break;
        }
        value = (value << 4) | (unsigned long)digit;
        digits++;
        text++;
    }
    if (digits == 0 || value > 0xFFFFu) {
        return 0;
    }
    *out = (uint16_t)value;
    return 1;
}

static int lookup_constant(const char *name, uint16_t *out)
{
    int i;
    for (i = 0; i < g_constant_count; i++) {
        if (strcmp(g_constants[i].name, name) == 0) {
            *out = g_constants[i].value;
            return 1;
        }
    }
    return 0;
}

/* Reads every "#define AM_CPU_OPCODE_... ((uint16_t)0x....u)" out of
 * the public header. */
static int load_opcode_constants(void)
{
    FILE *file = fopen(AM_SOURCE_DIR "/include/aminds/am_cpu.h", "r");
    char line[512];
    if (file == NULL) {
        return 0;
    }
    while (fgets(line, (int)sizeof(line), file) != NULL) {
        char name[64];
        unsigned value;
        if (sscanf(line, "#define %63s ((uint16_t)0x%Xu)", name, &value) == 2 &&
            strncmp(name, "AM_CPU_OPCODE_", 14) == 0 && value <= 0xFFFFu &&
            g_constant_count < MAX_CONSTANTS) {
            /* R0364: memcpy of a length the parse has already bounded,
             * instead of strncpy. The `%63s` conversion above cannot
             * produce more than 63 characters plus its NUL, so the copy
             * is exact and cannot truncate - but GCC 14 at -O3 cannot
             * see that through sscanf and rejects the strncpy form under
             * -Werror=stringop-truncation, which broke the Release build
             * while `verify` (a Debug build) stayed green. */
            {
                size_t name_length = strlen(name);
                if (name_length >= sizeof(g_constants[0].name)) {
                    continue; /* unreachable via %63s; explicit, not assumed */
                }
                memcpy(g_constants[g_constant_count].name, name, name_length + 1u);
            }
            g_constants[g_constant_count].value = (uint16_t)value;
            g_constant_count++;
        }
    }
    fclose(file);
    return g_constant_count;
}

/* Reads every row of k_opcode_table out of am_cpu.c, resolving each
 * mask/match token as either a hex literal or a header constant. */
static int load_dispatch_rows(int *out_unresolved)
{
    FILE *file = fopen(AM_SOURCE_DIR "/src/machine/am_cpu.c", "r");
    char line[512];
    int inside = 0;
    *out_unresolved = 0;
    if (file == NULL) {
        return 0;
    }
    while (fgets(line, (int)sizeof(line), file) != NULL) {
        char mask_token[64];
        char match_token[64];
        if (!inside) {
            if (strncmp(line, "static const am_cpu_opcode_entry_t k_opcode_table[]",
                        51) == 0) {
                inside = 1;
            }
            continue;
        }
        if (line[0] == '}') {
            break;
        }
        if (sscanf(line, " { %63[^,], %63[^,],", mask_token, match_token) != 2) {
            continue; /* a comment line inside the table */
        }
        if (g_row_count >= MAX_ROWS) {
            break;
        }
        if (!parse_hex_u16(mask_token, &g_row_mask[g_row_count]) &&
            !lookup_constant(mask_token, &g_row_mask[g_row_count])) {
            (*out_unresolved)++;
            continue;
        }
        if (!parse_hex_u16(match_token, &g_row_match[g_row_count]) &&
            !lookup_constant(match_token, &g_row_match[g_row_count])) {
            (*out_unresolved)++;
            continue;
        }
        g_row_count++;
    }
    fclose(file);
    return g_row_count;
}

static void test_the_dispatch_table_is_disjoint(void)
{
    static am_memory_t memory;
    int unresolved = 0;
    int i;
    long opcode;
    long collisions = 0;
    long first_collision = -1;
    long parsed_covered = 0;
    long dispatcher_covered = 0;
    long disagreements = 0;
    long first_disagreement = -1;

    printf("test_the_dispatch_table_is_disjoint\n");

    CHECK(load_opcode_constants() > 1000,
          "the public header's opcode constants were read from source");
    CHECK(load_dispatch_rows(&unresolved) > 1000 && unresolved == 0,
          "every row of k_opcode_table was read from source and every mask/match "
          "token resolved");
    printf("    parsed %d opcode constants and %d dispatch rows\n",
           g_constant_count, g_row_count);

    memset(g_hits, 0, sizeof(g_hits));
    for (i = 0; i < g_row_count; i++) {
        uint16_t mask = g_row_mask[i];
        uint16_t match = g_row_match[i];
        for (opcode = 0; opcode < 65536; opcode++) {
            if ((uint16_t)((uint16_t)opcode & mask) == match) {
                if (g_hits[opcode] != 0u) {
                    if (first_collision < 0) {
                        first_collision = opcode;
                    }
                    collisions++;
                } else {
                    g_hits[opcode] = 1u;
                    parsed_covered++;
                }
            }
        }
    }
    if (collisions != 0) {
        printf("    first colliding opcode: 0x%04lX\n", first_collision);
    }
    CHECK(collisions == 0,
          "*** DISJOINTNESS: no two rows of the dispatch table match the same "
          "16-bit opcode. First-match-wins would have hidden an overlap, and "
          "R0361 moves 280 rows to the FRONT of the table - which is a no-op for "
          "every dispatch decision precisely because this holds");

    /*
     * Prove the parse faithful: the set of opcodes the parsed rows
     * cover must be exactly the set the real dispatcher implements.
     *
     * R0402 - HOW "THE DISPATCHER IMPLEMENTS IT" IS NOW OBSERVED.
     *
     * This loop used to read `status == AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
     * ADR-0021 makes every opcode execute, so that observable is gone,
     * and Gate 2 identified this check as the one thing the change made
     * genuinely INEXPRESSIBLE rather than merely broken - the double
     * entry between a source-text parse and the running dispatcher,
     * which am_cpu.c names as deliberate.
     *
     * It is recovered by seeding vector 4 with a sentinel and testing
     * where the PC landed. That says "no row" exactly, LESS the finite
     * set of opcodes that legitimately own a vector-4 row - which is
     * exactly {0x4AFC}, ISA-reserved, so it is a constant that cannot
     * rot. Nothing else in the table dispatches to vector 4: Line A and
     * Line F take vectors 10 and 11.
     *
     * This is what makes ADR-0021 Decision 4's retained 0x4AFC row
     * load-bearing rather than merely documentary.
     */
    am_memory_init(&memory);
    for (opcode = 0; opcode < 65536; opcode++) {
        am_cpu_t cpu = {0};
        am_status_t status;
        int took_vector_four;
        am_cpu_init(&cpu);
        am_memory_set_overlay(&memory, 0);
        am_memory_write16(&memory, PC_BASE, (uint16_t)opcode);
        am_memory_write32(&memory, 0x00000010u, MATRIX_VECFOUR_SENTINEL);
        cpu.pc = PC_BASE;
        cpu.ssp = 0x00003000u;
        cpu.usp = 0x00003000u;
        cpu.sr = AM_CPU_SR_SUPERVISOR;
        cpu.a[0] = 0x00002000u;
        cpu.a[1] = 0x00002000u;
        status = am_cpu_execute_instruction(&cpu, &memory);
        (void)status;
        took_vector_four = (cpu.pc == MATRIX_VECFOUR_SENTINEL);
        g_implemented[opcode] =
            (took_vector_four && opcode != AM_CPU_OPCODE_ILLEGAL_MATCH) ? 0u : 1u;
        if (g_implemented[opcode] != 0u) {
            dispatcher_covered++;
        }
        if (g_implemented[opcode] != g_hits[opcode]) {
            if (first_disagreement < 0) {
                first_disagreement = opcode;
            }
            disagreements++;
        }
    }
    if (disagreements != 0) {
        printf("    first disagreement at opcode 0x%04lX\n", first_disagreement);
    }
    printf("    %ld opcodes covered by the parsed rows, %ld implemented by the "
           "dispatcher\n", parsed_covered, dispatcher_covered);
    CHECK(disagreements == 0,
          "*** and the parse is FAITHFUL: over all 65,536 opcodes, \"a parsed row "
          "matches\" and \"the dispatcher implements it\" agree exactly, so the "
          "disjointness result above is a statement about the real table");
}

static void test_the_move_rows_cover_exactly_the_legal_move_encodings(void)
{
    long opcode;
    long move_covered = 0;
    long mismatches = 0;

    printf("test_the_move_rows_cover_exactly_the_legal_move_encodings\n");
    /* g_implemented was filled by the disjointness test above. */
    for (opcode = 0; opcode < 65536; opcode++) {
        uint16_t op = (uint16_t)opcode;
        unsigned size_field = (unsigned)((op >> 12) & 0x03u);
        unsigned dst_mode = (unsigned)((op >> 6) & 0x07u);
        unsigned dst_reg = (unsigned)((op >> 9) & 0x07u);
        unsigned src_mode = (unsigned)((op >> 3) & 0x07u);
        unsigned src_reg = (unsigned)(op & 0x07u);
        int legal_move;

        if ((op & 0xC000u) != 0u) {
            continue; /* not the 00 prefix at all */
        }
        legal_move = (size_field != 0u) && (dst_mode != 1u) &&
                     !(dst_mode == 7u && dst_reg > 1u) &&
                     !(src_mode == 7u && src_reg > 4u) &&
                     !(size_field == 1u && src_mode == 1u);
        if (legal_move) {
            move_covered++;
        }
        if (legal_move && g_implemented[opcode] == 0u) {
            mismatches++;
        }
    }
    CHECK(mismatches == 0,
          "*** every legal MOVE ENCODING - not just the 280 cells, but every "
          "register combination of every one of them - is implemented");
    printf("    %ld legal MOVE encodings, all implemented\n", move_covered);
}

static void test_the_move_rows_do_not_shadow_movea(void)
{
    am_cpu_t cpu = {0};
    static am_memory_t memory;
    uint16_t sr_before;

    printf("test_the_move_rows_do_not_shadow_movea\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVEA.L D0,A1 (0x2240): destination mode 001, which no MOVE row
     * carries. If a generated row had, MOVEA would be shadowed and the
     * flags would change - MOVE sets N/Z, MOVEA sets nothing. */
    am_memory_write16(&memory, PC_BASE, 0x2240u);
    cpu.pc = PC_BASE;
    cpu.d[0] = 0x80000000u; /* would set N if this executed as MOVE */
    cpu.sr = 0x0000u;
    sr_before = cpu.sr;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L D0,A1 executes");
    CHECK(cpu.a[1] == 0x80000000u && cpu.sr == sr_before,
          "*** it executed as MOVEA, not MOVE: A1 took the value and NO condition "
          "code changed - the 280 front-placed MOVE rows do not shadow MOVEA");

    /* And the byte-size destination-mode-001 encoding, which is neither
     * MOVE nor MOVEA, stays undecoded. */
    am_cpu_init(&cpu);
    am_memory_write16(&memory, PC_BASE, 0x1240u);
    cpu.pc = PC_BASE;
    cpu.ssp = 0x00003000u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == 0x00003000u - 6u,
          "and MOVEA.B does not exist: destination mode 001 at byte size is still "
          "rejected");
}

/* ------------------------------------------------------------------ */

int main(void)
{
    printf("=== R0361 CPU Generic Effective-Address Layer - MOVE matrix ===\n\n");

    test_the_280_cell_sweep();
    test_the_eight_illegal_byte_an_source_cells_stay_rejected();

    test_move_l_pd_ai_same_register_reads_the_decremented_address();
    test_move_l_pi_pd_same_register_nets_zero();
    test_move_l_pd_pd_same_register_nets_eight();
    test_pi_source_increment_stands_when_the_destination_write_fails();
    test_pd_source_decrement_stands_when_the_destination_write_fails();
    test_a_failing_source_read_leaves_its_own_register_untouched();

    test_the_destination_register_is_bits_eleven_to_nine();
    test_the_destination_mode_is_bits_eight_to_six();

    test_byte_destination_register_preserves_its_upper_bits();
    test_word_destination_register_preserves_its_upper_bits();
    test_widen_for_flags_only_sets_n_from_the_operands_own_width();
    test_move_from_an_sets_flags_where_movea_would_not();

    test_absolute_short_is_sign_extended_not_zero_extended();
    test_absolute_short_source_reads_the_sign_extended_address();
    test_byte_immediate_consumes_a_full_extension_word();
    test_long_immediate_to_absolute_long_is_ten_bytes();

    test_odd_destination_raises_address_error_with_the_instructions_own_pc();
    test_odd_source_raises_address_error_before_any_side_effect();
    test_byte_accesses_never_raise_address_error();

    test_cross_check_a_the_sixty_two_frozen_constants();
    test_cross_check_b_moveas_twenty_four_constants();
    test_cross_check_c_the_additive_structural_invariant();

    test_the_dispatch_table_is_disjoint();
    test_the_move_rows_cover_exactly_the_legal_move_encodings();
    test_the_move_rows_do_not_shadow_movea();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
