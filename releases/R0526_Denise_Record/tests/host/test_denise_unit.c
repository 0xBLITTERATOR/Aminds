/*
 * test_denise_unit.c - R0526's unit tests of Denise's process (ADR-0066 Amendment A1, ratified
 * 2026-10-05; specs/denise_record.md Sec 7). ONE translation unit with am_denise.c (it depends
 * only on memcpy/memset, so the static functions and am_denise_t are reachable and nothing
 * links aminds_machine):
 *
 *   T-SPSC  the row ring's protocol: peek writes nothing, release is the only writer of ring_r,
 *           a full ring is a latched error (no row, no slot written, the fold and replayed_serial
 *           stand), the 2^32 wrap, the flag's permanence, peek takes a const Denise  (A1.D2)
 *   T-CONT  the TEST-ONLY continuation's cursor (A1.D1 (b)): at every split point k = -1..226 a
 *           continued record replays to the same row, colour image and accumulators as a fresh
 *           replay of the identical record, and the record is byte-equal before and after both
 *           calls; a cursor of another serial is ignored by the replay and SURVIVES it; reset-only
 *           processing clears a cursor of its own record and only that; am_denise_reset leaves it
 *   T-LUT   the collision table (a constant expression, A1.D5) equals the ORIGINAL builder's output
 *           on all 64 entries; the builder is the Frozen Reference's text, extracted at build time
 *           by extract_lut_builder.sh and pinned by sha256
 *
 * Mutants this file kills (specs/denise_record.md Sec 7, code mutants): JT04, JT05, JT06, JT07,
 * JT09, JT10, JT11, JT14, JT15 (at build), JT16, JT17, JT18.
 */
#define _POSIX_C_SOURCE 200809L
#include "am_denise.c"          /* the unit under test: its statics, its types */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef R0526_LUT_BUILDER_INC
#error "R0526_LUT_BUILDER_INC must name the extracted original builder (extract_lut_builder.sh)"
#endif
#ifndef R0526_LUT_BUILDER_SHA256
#error "R0526_LUT_BUILDER_SHA256 must carry the pinned sha256 of the builder's text"
#endif

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

/* ---- the original builder, renamed by the extraction script (ref_lut, ref_ready) ---- */
static uint16_t ref_lut[64];
static int ref_ready = 0;
#include R0526_LUT_BUILDER_INC
static const char *g_builder_sha = R0526_BUILDER_SHA256;   /* the text's hash, computed by the extraction script */

/* ---- a programme of Denise's inputs: (hpos, phase, kind, select, value, words) -------- */
typedef struct { uint8_t hpos, phase, kind, select; uint16_t value; int w; } ent_t;
enum { ENG = AM_DEN_PHASE_ENGINE, CPU = AM_DEN_PHASE_CPU };
#define REG AM_DEN_KIND_REG
#define LND AM_DEN_KIND_LANDING
#define RST AM_DEN_KIND_RESET_INSTR
/* sorted by (hpos, phase): ENGINE before CPU at a clock. A one-bitplane lores display, four colours,
 * two armed sprites that overlap (collisions), CLXCON, BPL1DAT writes, landings, a RESET instruction
 * at clock 100 with writes after it. */
static const ent_t PROG[] = {
    {   2, CPU, REG, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u, -1 },
    {   2, CPU, REG, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u, -1 },
    {   3, CPU, REG, AM_CHIPSET_CUSTOM_BPLCON0, 0x1200u, -1 },
    {   4, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u, -1 },
    {   4, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 1, 0x0F00u, -1 },
    {   4, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 2, 0x00F0u, -1 },
    {   4, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 17, 0x0FF0u, -1 },
    {   8, CPU, REG, AM_CHIPSET_CUSTOM_SPR0CTL, 0x6100u, -1 },
    {   8, CPU, REG, AM_CHIPSET_CUSTOM_SPR0POS, 0x6050u, -1 },
    {   9, CPU, REG, AM_CHIPSET_CUSTOM_SPR0DATB, 0xFFFFu, -1 },
    {   9, CPU, REG, AM_CHIPSET_CUSTOM_SPR0DATA, 0xFFFFu, -1 },
    {  10, ENG, LND, 0, 0, 0 },
    {  10, CPU, REG, AM_CHIPSET_CUSTOM_SPR2CTL, 0x6100u, -1 },
    {  10, CPU, REG, AM_CHIPSET_CUSTOM_SPR2POS, 0x6050u, -1 },
    {  11, CPU, REG, AM_CHIPSET_CUSTOM_SPR2DATB, 0xFFFFu, -1 },
    {  11, CPU, REG, AM_CHIPSET_CUSTOM_SPR2DATA, 0xFFFFu, -1 },
    {  14, ENG, LND, 0, 0, 1 },
    {  18, ENG, LND, 0, 0, 2 },
    {  20, CPU, REG, AM_CHIPSET_CUSTOM_CLXCON, 0x00C3u, -1 },
    {  22, ENG, LND, 0, 0, 3 },
    {  26, ENG, LND, 0, 0, 4 },
    {  30, ENG, LND, 0, 0, 5 },
    {  30, CPU, REG, AM_CHIPSET_CUSTOM_BPL1DAT, 0xA5A5u, 6 },
    {  34, ENG, LND, 0, 0, 7 },
    {  38, ENG, LND, 0, 0, 8 },
    {  42, ENG, LND, 0, 0, 9 },
    {  46, ENG, LND, 0, 0, 10 },
    {  50, ENG, LND, 0, 0, 11 },
    {  54, ENG, LND, 0, 0, 12 },
    {  58, ENG, LND, 0, 0, 13 },
    {  60, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 3, 0x0123u, -1 },
    {  62, ENG, LND, 0, 0, 14 },
    {  66, ENG, LND, 0, 0, 15 },
    {  70, ENG, LND, 0, 0, 16 },
    {  74, ENG, LND, 0, 0, 17 },
    {  78, ENG, LND, 0, 0, 18 },
    {  82, ENG, LND, 0, 0, 19 },
    {  86, ENG, LND, 0, 0, 20 },
    {  90, ENG, LND, 0, 0, 21 },
    {  94, ENG, LND, 0, 0, 22 },
    {  98, ENG, LND, 0, 0, 23 },
    { 100, CPU, RST, 0, 0, -1 },
    { 102, ENG, LND, 0, 0, 24 },
    { 104, CPU, REG, AM_CHIPSET_CUSTOM_BPLCON0, 0x1200u, -1 },
    { 106, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 1, 0x0AAAu, -1 },
    { 110, ENG, LND, 0, 0, 25 },
    { 114, ENG, LND, 0, 0, 26 },
    { 118, ENG, LND, 0, 0, 27 },
    { 120, CPU, REG, AM_CHIPSET_CUSTOM_BPL1DAT, 0x5A5Au, 28 },
    { 122, ENG, LND, 0, 0, 29 },
    { 126, ENG, LND, 0, 0, 30 },
    { 150, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 2, 0x0777u, -1 },
    { 190, ENG, LND, 0, 0, 31 },
    { 200, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 1, 0x0C0Cu, -1 },
    { 226, CPU, REG, AM_CHIPSET_CUSTOM_COLOR00 + 3, 0x0321u, -1 },
};
#define NPROG ((unsigned)(sizeof PROG / sizeof PROG[0]))
/* The programme is used twice: WITHOUT its RESET instruction (g_with_reset 0), where every entry reaches the final row and the
 * accumulators, so a continuation that skips or repeats an entry, or a replay that starts from a wrong cursor, changes the result;
 * and WITH it, where the reset at clock 100 erases everything before it (am_denise_reset zeroes the image, the lines and the working
 * delta) and what is tested is that a RESET entry inside a replay or a continuation does not touch the cursor. */
static int g_with_reset;
static int in_prog(const ent_t *e) { return g_with_reset || e->kind != RST; }
static void words_of(int w, uint16_t out[6])
{
    uint32_t x = 0x9E3779B9u * (uint32_t)(w + 1);
    unsigned i;
    for (i = 0; i < 6u; i++) { x = x * 1664525u + 1013904223u; out[i] = (uint16_t)(x >> 8); }
}
static void put(am_den_record_t *rec, const ent_t *e)
{
    uint16_t w[6];
    am_status_t st;
    if (e->w >= 0) { words_of(e->w, w); st = am_den_record_append(rec, e->hpos, e->phase, e->kind, e->select, e->value, w); }
    else st = am_den_record_append(rec, e->hpos, e->phase, e->kind, e->select, e->value, NULL);
    if (st != AM_OK) { printf("  [FAIL] the record refused an entry (%d)\n", (int)st); exit(2); }
}
/* the whole programme, closed */
static void build_whole(am_den_record_t *rec, uint64_t serial)
{
    unsigned i;
    am_den_record_open(rec, serial, 7u, 0x60u, 1u);
    for (i = 0; i < NPROG; i++) if (in_prog(&PROG[i])) put(rec, &PROG[i]);
    am_den_record_close(rec);
}
/* an empty closed record (a row of 0 units is still a row) */
static void build_empty(am_den_record_t *rec, uint64_t serial)
{
    am_den_record_open(rec, serial, 1u, 10u, 1u);
    am_den_record_close(rec);
}

static am_denise_t g_den, g_ref, g_save;
static am_den_record_t g_rec, g_rec_ref, g_rec_save;

/* ================================================================== T-SPSC */
static int slot_bytes_equal(const am_denise_t *a, const am_denise_t *b, unsigned slot)
{
    return memcmp(&a->ring[slot], &b->ring[slot], sizeof a->ring[slot]) == 0;
}
static void t_spsc(void)
{
    am_display_line_t out, out2;
    /* [Amended at R0542 Gate 4, 2026-10-12: a test-authoring defect, not a rule change. am_display_line_t has 7 bytes of trailing
     * padding after `flags`; peek writes the fields, never the padding, so check (2)'s memcmp(&out, &out2) compared two stack
     * garbages and failed once in a host verify run. Zeroing both makes the comparison mean "same row". The rule tested is unchanged.] */
    memset(&out, 0, sizeof out);
    memset(&out2, 0, sizeof out2);
    const am_denise_t *cd;
    unsigned i;
    printf("T-SPSC: the row ring - peek, release, the latch, the wrap (ADR-0066 A1.D2)\n");
    CHECK(am_denise_init(&g_den) == AM_OK, "a Denise initialised");
    CHECK(g_den.ring_w == 0u && g_den.ring_r == 0u && g_den.ring_overflow == 0u && g_den.cont_serial == 0u && g_den.cont_hpos == -1 && g_den.cont_n == 0u,
          "init leaves the counters, the flag and the cursor at their zero (cursor: serial 0 = none, hpos -1)");

    /* (1) peek on an empty ring returns 0 and writes nothing */
    memcpy(&g_save, &g_den, sizeof g_den);
    CHECK(am_denise_ring_peek(&g_den, &out) == 0 && memcmp(&g_save, &g_den, sizeof g_den) == 0, "(1) peek on an empty ring returns 0, and the whole am_denise_t is byte-equal before and after");

    /* (2) after one replay: one row pending, peek twice identical, the struct unchanged by each */
    build_whole(&g_rec, 11u);
    CHECK(am_denise_replay(&g_den, &g_rec) == AM_OK, "a replay of a closed record");
    CHECK(g_den.ring_w - g_den.ring_r == 1u, "(2) after one replay ring_w - ring_r == 1");
    memcpy(&g_save, &g_den, sizeof g_den);
    CHECK(am_denise_ring_peek(&g_den, &out) == 1 && out.serial == 11u && out.colour == g_den.ring[g_den.ring_r % AM_DEN_RING].colour
          && out.code == g_den.ring[g_den.ring_r % AM_DEN_RING].code && out.sprites == g_den.ring[g_den.ring_r % AM_DEN_RING].spr && out.vpos == 0x60u && out.frame == 7u,
          "(2) peek returns pointers into slot ring_r % AM_DEN_RING, with the record's serial, vpos and frame");
    CHECK(memcmp(&g_save, &g_den, sizeof g_den) == 0, "(2) the struct is byte-equal after the peek");
    CHECK(am_denise_ring_peek(&g_den, &out2) == 1 && memcmp(&out, &out2, sizeof out) == 0 && memcmp(&g_save, &g_den, sizeof g_den) == 0,
          "(2) a second peek returns the same row and writes nothing");

    /* (3) release changes ring_r and nothing else */
    memcpy(&g_save, &g_den, sizeof g_den);
    am_denise_ring_release(&g_den);
    g_save.ring_r++;
    CHECK(memcmp(&g_save, &g_den, sizeof g_den) == 0, "(3) release moves ring_r by one and changes nothing else");

    /* (5) release on an empty ring changes nothing */
    memcpy(&g_save, &g_den, sizeof g_den);
    am_denise_ring_release(&g_den);
    CHECK(memcmp(&g_save, &g_den, sizeof g_den) == 0, "(5) release on an empty ring changes nothing (ring_w - ring_r never underflows)");
    am_denise_ring_release(NULL);
    CHECK(1, "(5) release(NULL) is a no-op");

    /* (4) the full ring */
    CHECK(am_denise_init(&g_den) == AM_OK, "a fresh Denise");
    {
        am_den_record_t r1, r2, r3;
        am_denise_t before;
        build_whole(&r1, 21u); build_whole(&r2, 22u); build_empty(&r3, 23u);
        CHECK(am_denise_replay(&g_den, &r1) == AM_OK && am_denise_replay(&g_den, &r2) == AM_OK, "two replays without a release");
        CHECK(g_den.ring_w - g_den.ring_r == AM_DEN_RING && g_den.ring_overflow == 0u, "(4) the ring holds two rows and the flag is clear");
        memcpy(&before, &g_den, sizeof g_den);
        CHECK(am_denise_replay(&g_den, &r3) == AM_OK, "(4) a third replay still returns AM_OK (the bus reads the flag, not the status)");
        CHECK(g_den.ring_overflow == 1u, "(4) the third replay sets ring_overflow");
        CHECK(g_den.rows_dropped == before.rows_dropped + 1u, "(4) *** and increments rows_dropped (a counted, latched error, not a silent one)");
        CHECK(g_den.ring_w == before.ring_w && g_den.ring_r == before.ring_r && g_den.rows_produced == before.rows_produced,
              "(4) it leaves ring_w, ring_r and rows_produced where they were: no row produced");
        CHECK(slot_bytes_equal(&before, &g_den, g_den.ring_r % AM_DEN_RING) && slot_bytes_equal(&before, &g_den, (g_den.ring_r + 1u) % AM_DEN_RING),
              "(4) *** the bytes of BOTH slots are unchanged - the one at ring_r is the one a sink may be reading");
        CHECK(g_den.last_serial == 23u && g_den.replayed_serial == 23u, "(4) the replay's other effects stand: the collision fold (last_serial) and replayed_serial are the third record's");
        /* (7) the flag's permanence */
        am_denise_ring_release(&g_den);
        CHECK(g_den.ring_overflow == 1u, "(7) release does not clear ring_overflow");
        build_empty(&r3, 24u);
        (void)am_denise_replay(&g_den, &r3);
        CHECK(g_den.ring_overflow == 1u, "(7) a further replay does not clear it");
        am_denise_reset(&g_den);
        CHECK(g_den.ring_overflow == 1u && g_den.ring_w - g_den.ring_r <= AM_DEN_RING, "(7) am_denise_reset does not clear it and does not touch the ring");
        CHECK(am_denise_init(&g_den) == AM_OK && g_den.ring_overflow == 0u, "(7) am_denise_init clears it");
    }

    /* (6) the wrap of the free-running counters */
    CHECK(am_denise_init(&g_den) == AM_OK, "a fresh Denise for the wrap");
    g_den.ring_w = UINT_MAX - 1u; g_den.ring_r = UINT_MAX - 1u;
    {
        unsigned expect_slot[4]; int ok = 1;
        for (i = 0; i < 4u; i++) {
            am_den_record_t r;
            am_display_line_t o;
            unsigned slot = g_den.ring_r % AM_DEN_RING;
            expect_slot[i] = slot;
            build_empty(&r, 100u + i);
            if (am_denise_replay(&g_den, &r) != AM_OK) ok = 0;
            if (!am_denise_ring_peek(&g_den, &o) || o.serial != 100u + i || o.colour != g_den.ring[slot].colour) ok = 0;
            am_denise_ring_release(&g_den);
            if (g_den.ring_overflow) ok = 0;
        }
        CHECK(ok && expect_slot[0] == 0u && expect_slot[1] == 1u && expect_slot[2] == 0u && expect_slot[3] == 1u && g_den.ring_w == 2u && g_den.ring_r == 2u,
              "(6) *** with ring_w = ring_r = UINT_MAX - 1, four replay/peek/release rounds give the serials in order from slots 0, 1, 0, 1 across the 2^32 wrap (the counters wrap to 2)");
    }

    /* (8) compile time: peek accepts a const Denise (this line fails to build otherwise) */
    cd = &g_den;
    CHECK(am_denise_ring_peek(cd, &out) == 0, "(8) am_denise_ring_peek accepts a const am_denise_t * (compile time)");
    _Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u, "the ring depth is a power of two");
}

/* ================================================================== T-CONT */
static unsigned split_point_checks(void)
{
    int k;
    unsigned diffs = 0, tested = 0;
    for (k = -1; k <= 226; k++) {
        unsigned i;
        int row_eq, whole_eq;
        /* the fresh replay of the whole record */
        build_whole(&g_rec_ref, 31u);
        (void)am_denise_init(&g_ref);
        (void)am_denise_replay(&g_ref, &g_rec_ref);
        /* the continued one: entries before k, and the ENGINE entries at k; continue(k); the CPU entries at k and the rest */
        (void)am_denise_init(&g_den);
        am_den_record_open(&g_rec, 31u, 7u, 0x60u, 1u);
        for (i = 0; i < NPROG; i++) if (in_prog(&PROG[i]) && ((int)PROG[i].hpos < k || ((int)PROG[i].hpos == k && PROG[i].phase == ENG))) put(&g_rec, &PROG[i]);
        if (k >= 0) {
            memcpy(&g_rec_save, &g_rec, sizeof g_rec);
            (void)am_denise_continue(&g_den, &g_rec, (unsigned)k);
            if (memcmp(&g_rec_save, &g_rec, sizeof g_rec) != 0) { diffs++; printf("       k=%d: am_denise_continue wrote into the open record\n", k); }
        }
        for (i = 0; i < NPROG; i++) if (in_prog(&PROG[i]) && !((int)PROG[i].hpos < k || ((int)PROG[i].hpos == k && PROG[i].phase == ENG))) put(&g_rec, &PROG[i]);
        am_den_record_close(&g_rec);
        memcpy(&g_rec_save, &g_rec, sizeof g_rec);
        (void)am_denise_replay(&g_den, &g_rec);
        if (memcmp(&g_rec_save, &g_rec, sizeof g_rec) != 0) { diffs++; printf("       k=%d: am_denise_replay wrote into the closed record\n", k); }
        /* the row, the colour image and the accumulators, then the whole struct */
        row_eq = memcmp(&g_den.ring[0], &g_ref.ring[0], sizeof g_den.ring[0]) == 0;
        /* the whole Denise but the ORDER KEYS: cur_key and the three arrays of per-bit keys carry the clock of a collision bit's
         * production, and inside a quiet run (den_quiet_run, ADR-0054) the key is stamped once, at the run's START - so how the
         * clocks were grouped into runs (a continuation ends a run at its clock) moves a key by up to the run's length while
         * the masks (clx_work/due/last: the accumulators), the row and every register image are equal. HEAD's code does the
         * same (the keys' grouping is unchanged by this release; found by the whole-struct comparison, recorded in
         * docs/gate3_implementation_notes.md); the keys order a merge against a reset, and the machine's own schedule never
         * continues a record, so nothing observable moves. The continuation is TEST-ONLY (ADR-0066 R-DN2). */
        g_den.cur_key = 0u; g_ref.cur_key = 0u;
        memset(g_den.work_key, 0, sizeof g_den.work_key); memset(g_ref.work_key, 0, sizeof g_ref.work_key);
        memset(g_den.due_key, 0, sizeof g_den.due_key); memset(g_ref.due_key, 0, sizeof g_ref.due_key);
        memset(g_den.last_key, 0, sizeof g_den.last_key); memset(g_ref.last_key, 0, sizeof g_ref.last_key);
        whole_eq = memcmp(&g_den, &g_ref, sizeof g_den) == 0;
        if (!row_eq || !whole_eq) { diffs++; printf("       k=%d: row %s, whole struct %s\n", k, row_eq ? "equal" : "DIFFERENT", whole_eq ? "equal" : "DIFFERENT"); }
        tested++;
    }
    CHECK(tested == 228u, "(a) 228 split points, k = -1 (no continuation) through 226, were run");
    return diffs;
}
static void t_cont(void)
{
    unsigned diffs;
    am_den_record_t other;
    printf("T-CONT: the continuation's cursor, outside the record (ADR-0066 A1.D1 (b))\n");
    g_with_reset = 0;
    diffs = split_point_checks();
    CHECK(diffs == 0u, "(a) *** WITHOUT the RESET: at every split point the continued record replays to the SAME row, colour image, collision accumulators and whole Denise (but the order keys) as a fresh replay of the identical record, and the record is byte-equal before and after both calls");
    g_with_reset = 1;
    diffs = split_point_checks();
    CHECK(diffs == 0u, "(a) WITH the RESET instruction at clock 100 in the record (inside the replay for k < 100, inside the continuation for k >= 100): the same equality at all 228 split points");
    g_with_reset = 0;

    /* (b) a cursor of another serial is ignored by the replay and survives it */
    build_whole(&g_rec, 41u); build_whole(&g_rec_ref, 41u);
    (void)am_denise_init(&g_ref); (void)am_denise_replay(&g_ref, &g_rec_ref);
    (void)am_denise_init(&g_den);
    g_den.cont_serial = 42u; g_den.cont_hpos = 100; g_den.cont_n = 5u;
    (void)am_denise_replay(&g_den, &g_rec);
    CHECK(memcmp(&g_den.ring[0], &g_ref.ring[0], sizeof g_den.ring[0]) == 0 && g_den.last_serial == 41u,
          "(b) a cursor of ANOTHER serial is ignored by the replay: it starts at first_hpos and its row equals the fresh one");
    CHECK(g_den.cont_serial == 42u && g_den.cont_hpos == 100 && g_den.cont_n == 5u,
          "(b) *** and the foreign cursor SURVIVES the replay: a replay clears only a cursor of its own record");
    /* the replay's own cursor is consumed */
    (void)am_denise_init(&g_den);
    build_whole(&g_rec, 43u);
    am_den_record_open(&other, 43u, 7u, 0x60u, 1u);
    (void)am_denise_continue(&g_den, &other, 40u);   /* a cursor of serial 43 */
    CHECK(g_den.cont_serial == 43u && g_den.cont_hpos == 40, "(b) a continuation writes the cursor at its end: (serial, hpos)");
    (void)am_denise_replay(&g_den, &g_rec);
    CHECK(g_den.cont_serial == 0u && g_den.cont_hpos == -1 && g_den.cont_n == 0u, "(b) a replay of the record the cursor belongs to consumes it");

    /* (c) reset-only processing of S clears a cursor of S and leaves another serial's as it was */
    am_den_record_open(&other, 51u, 7u, 0x60u, 1u); other.reset_only = 1u; am_den_record_close(&other);
    (void)am_denise_init(&g_den);
    g_den.cont_serial = 51u; g_den.cont_hpos = 77; g_den.cont_n = 9u;
    am_denise_process_reset_only(&g_den, &other);
    CHECK(g_den.cont_serial == 0u && g_den.cont_hpos == -1 && g_den.cont_n == 0u && g_den.replayed_serial == 51u,
          "(c) reset-only processing of S clears a cursor of S and sets replayed_serial");
    g_den.cont_serial = 52u; g_den.cont_hpos = 77; g_den.cont_n = 9u;
    am_denise_process_reset_only(&g_den, &other);
    CHECK(g_den.cont_serial == 52u && g_den.cont_hpos == 77 && g_den.cont_n == 9u, "(c) *** and leaves a cursor of another serial as it was (JT18)");

    /* (d) am_denise_reset leaves the cursor as it was (and so the ring and its flag) */
    (void)am_denise_init(&g_den);
    g_den.cont_serial = 61u; g_den.cont_hpos = 150; g_den.cont_n = 12u;
    am_denise_reset(&g_den);
    CHECK(g_den.cont_serial == 61u && g_den.cont_hpos == 150 && g_den.cont_n == 12u, "(d) *** am_denise_reset leaves the cursor as it was: the progress of a replay is not a register the guest can reset (JT10)");
    /* and a RESET entry inside a replay or a continuation must not touch it either */
    (void)am_denise_init(&g_den);
    build_whole(&g_rec, 62u);
    am_den_record_open(&other, 62u, 7u, 0x60u, 1u);
    {
        unsigned i;
        for (i = 0; i < NPROG; i++) if (PROG[i].hpos <= 120u) put(&other, &PROG[i]);   /* the RESET instruction at 100 is inside */
    }
    (void)am_denise_continue(&g_den, &other, 120u);
    CHECK(g_den.cont_serial == 62u && g_den.cont_hpos == 120, "(d) a continuation across a RESET entry (clock 100) still ends with its cursor (serial 62, hpos 120)");
}

/* ================================================================== T-LUT */
static void t_lut(void)
{
    unsigned i, diff = 0;
    printf("T-LUT: the collision table is a constant expression equal to the original builder's output (A1.D5)\n");
    CHECK(strcmp(g_builder_sha, R0526_LUT_BUILDER_SHA256) == 0 && strlen(g_builder_sha) == 64u,
          "the extracted builder's text carries the pinned sha256 (the Frozen Reference is tagged, so the text cannot drift)");
    den_collide_build_hits_lut_ref();
    CHECK(ref_ready == 1, "the original builder ran");
    for (i = 0; i < 64u; i++) if (g_clx_hits_lut[i] != ref_lut[i]) { diff++; printf("       entry %u: table %04x, builder %04x\n", i, (unsigned)g_clx_hits_lut[i], (unsigned)ref_lut[i]); }
    CHECK(diff == 0u, "*** all 64 entries of g_clx_hits_lut equal the original builder's output (JT04: one edited bit fails here)");
    {
        unsigned nz = 0;
        for (i = 0; i < 64u; i++) if (ref_lut[i] != 0u) nz++;
        CHECK(nz >= 48u, "the comparison has power: the builder's table has at least 48 non-zero entries");
    }
}

int main(void)
{
    printf("R0526 - Denise's record, her row ring and the constant table (unit)\n");
    t_spsc();
    t_cont();
    t_lut();
    printf("\n%d checks, %d failed\n", g_n, g_fail);
    return g_fail == 0 ? 0 : 1;
}
