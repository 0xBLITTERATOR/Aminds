/*
 * test_denise_record_machine.c - R0526's machine-level tests (ADR-0066 Amendment A1, ratified
 * 2026-10-05; specs/denise_record.md Sec 7). Linked against the new machine (aminds_machine).
 *
 *   T-IMM   on the DEFERRED schedule (pools of 64 and of 8; a RESET instruction; a reset from
 *           on_frame): each newly closed record is snapshotted at the step boundary, BEFORE either
 *           consumer has passed it; after am_bus_den_wait runs both consumers every snapshotted
 *           record still in the pool is byte-equal to its snapshot (A1.D1: immutable from its
 *           close). Also: the TEST-ONLY continuation writes nothing into the open record.
 *   T-SLOT  (a) the Denise half of the slot-return predicate (A1.D3): over a 4-record pool driven
 *           without waiting (Paula kept ahead by am_bus_paula_sync), the clock at which the open
 *           would take a pending record's slot is AM_ERROR_CAPACITY, den_closed_overflow is set,
 *           and every pending record is byte-equal to its snapshot (never overwritten).
 *           (b) the Paula half is R0519's frozen T6 (d), unedited.
 *   T-LEND  the release point seen white-box (A1.D2 (c)): a probe inside on_line and on_frame reads
 *           ring_w - ring_r and sees 1 (the row is lent: not yet released) and 0 (released before
 *           on_frame), on the host schedule and on the deferred one.
 *   T-FULL  a full ring at a line close is a latched error the bus raises at the clock of the close
 *           (A1.D2 (d), A1.D4 (3)): AM_ERROR_CAPACITY, no row delivered for that line, every later
 *           step and a machine reset fail too - the permanence A1.D6 states, pinned as a
 *           characterisation (register R-DN-FLAG).
 *
 * Built with -DR0526_AGAINST_HEAD against the HEAD archive (b0e17550), only T-IMM, T-SLOT and T-LEND
 * compile (the others name members HEAD does not have), and T-IMM and T-LEND must FAIL there
 * (controls C-IMM, C-LEND: HEAD's replay writes the closed record, HEAD's pop releases before the
 * call), T-SLOT must PASS (a pin of existing behaviour).
 *
 * Mutants this file kills: JT01 (T-IMM), JT02, JT03 (T-LEND), JT08 (T-FULL), JT12 (T-SLOT).
 */
#define _POSIX_C_SOURCE 200809L
#include "r0526_common.h"
#include <stddef.h>

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

static am_machine_t g_m;
static am_den_record_t g_pool64[64], g_pool8[8], g_pool4[4];

static am_den_record_t *pool_find(am_den_record_t *pool, unsigned n, uint64_t serial)
{
    unsigned i;
    for (i = 0; i < n; i++) if (pool[i].serial == serial) return &pool[i];
    return NULL;
}
/* the record's defined region: the header, the entries, the words, Paula's list */
static int defined_equal(const am_den_record_t *a, const am_den_record_t *b)
{
    if (memcmp(a, b, offsetof(am_den_record_t, e)) != 0) return 0;
    if (a->n != b->n || a->n_words != b->n_words || a->pa_n != b->pa_n) return 0;
    if (memcmp(a->e, b->e, (size_t)a->n * sizeof a->e[0]) != 0) return 0;
    if (memcmp(a->words, b->words, (size_t)a->n_words * sizeof a->words[0]) != 0) return 0;
    if (memcmp(a->pa, b->pa, (size_t)a->pa_n * sizeof a->pa[0]) != 0) return 0;
    return 1;
}
typedef struct { uint64_t serial; am_den_record_t copy; } snap_t;
static snap_t g_snap[256];
static unsigned g_nsnap;
static void snap_take(const am_den_record_t *rec)
{
    if (g_nsnap < sizeof g_snap / sizeof g_snap[0]) { g_snap[g_nsnap].serial = rec->serial; memcpy(&g_snap[g_nsnap].copy, rec, sizeof *rec); g_nsnap++; }
}
/* compare every snapshot whose record is still in the pool; drop the snapshots of records the pool has since reused */
static unsigned snap_compare(am_den_record_t *pool, unsigned pool_n, unsigned long *compared)
{
    unsigned i, bad = 0, keep = 0;
    for (i = 0; i < g_nsnap; i++) {
        const am_den_record_t *live = pool_find(pool, pool_n, g_snap[i].serial);
        if (live == NULL) continue;              /* the slot was reused after both consumers passed it */
        (*compared)++;
        if (!defined_equal(&g_snap[i].copy, live)) bad++;
        if (keep != i) g_snap[keep] = g_snap[i];
        keep++;
    }
    g_nsnap = keep;
    return bad;
}

/* ================================================================== T-IMM */
typedef struct { am_machine_t *m; int armed, fired; am_status_t st; unsigned long frames; r26_rows_t rows; } imm_ctx_t;
static void imm_on_line(void *ctx, const am_display_line_t *l) { r26_on_line(&((imm_ctx_t *)ctx)->rows, l); }
static void imm_on_frame(void *ctx)
{
    imm_ctx_t *c = ctx;
    c->frames++;
    if (c->armed && c->frames >= 2u) { c->armed = 0; c->fired = 1; c->st = am_machine_reset(c->m); }
}
static void r26_resume(am_machine_t *m)
{
    (void)am_memory_set_overlay(&m->memory, 0);
    r26_reg(m, 0x080, 0u); r26_reg(m, 0x082, 0x2000u); r26_reg(m, 0x088, 0u);
    r26_reg(m, 0x096, 0x8380u);
    m->cpu.pc = 0x0F00u;
}
/* pool == NULL: the HOST schedule (the machine's own two-record pool: the replay runs inside the closing clock, so a snapshot can only be taken
 * after it - the limit the specification states; the record must still not change from then on) */
static int imm_run(am_den_record_t *pool, unsigned pool_n, int reset_from_frame, int with_reset_instr, unsigned long *n_cmp, unsigned long *n_bad, int *fired_out)
{
    static imm_ctx_t c;
    static am_display_sink_t sink;
    uint64_t seen;
    unsigned long step, cmp = 0, bad = 0;
    unsigned wait_at = pool_n >= 16u ? pool_n - 8u : pool_n - 3u;
    int cont_checked = 0, resumed = 0;
    if (!r26_programme(&g_m)) return 0;
    if (pool != NULL) { if (am_bus_den_defer(&g_m.bus, pool, pool_n) != AM_OK) return 0; }
    else { pool = g_m.bus.den_recs; pool_n = g_m.bus.den_n; wait_at = 0xFFFFFFFFu; }
    memset(&c, 0, sizeof c); c.m = &g_m; c.rows.h = 0xcbf29ce484222325ull; c.armed = reset_from_frame;
    sink.on_line = imm_on_line; sink.on_frame = imm_on_frame; sink.ctx = &c;
    (void)am_bus_display_attach(&g_m.bus, &sink);
    g_nsnap = 0;
    seen = g_m.bus.den_serial;
    for (step = 0; step < 60000ul && g_m.timing.frame < 4u; step++) {
        if (with_reset_instr && step == 3000ul && g_m.cpu.pc >= 0x0F00u && g_m.cpu.pc < 0x0F04u) g_m.cpu.pc = 0x0F10u;
        if (am_machine_step(&g_m) != AM_OK) { printf("       the step %lu failed\n", step); return 0; }
        if (c.fired && !resumed) { r26_resume(&g_m); resumed = 1; }
        while (seen < g_m.bus.den_serial) {            /* every newly closed record, before either consumer has passed it */
            am_den_record_t *rec = pool_find(pool, pool_n, seen);
            if (rec != NULL && rec->closed) snap_take(rec);
            seen++;
        }
        if (!cont_checked && step == 2000ul) {          /* the TEST-ONLY continuation writes nothing into the open record */
            am_den_record_t *open = &g_m.bus.den_recs[g_m.bus.den_open];
            am_den_record_t before;
            memcpy(&before, open, sizeof before);
            (void)am_machine_denise_continue(&g_m);
            if (!defined_equal(&before, open)) { bad++; printf("       the continuation wrote into the open record\n"); }
            cont_checked = 1;
        }
        if (wait_at == 0xFFFFFFFFu) bad += snap_compare(pool, pool_n, &cmp);   /* host schedule: every step */
        else if (g_m.bus.den_n_pending >= wait_at) {
            am_bus_den_wait(&g_m.bus, g_m.bus.den_serial - 1u);
            bad += snap_compare(pool, pool_n, &cmp);
        }
    }
    if (wait_at != 0xFFFFFFFFu) am_bus_den_wait(&g_m.bus, g_m.bus.den_serial - 1u);
    bad += snap_compare(pool, pool_n, &cmp);
    *n_cmp = cmp; *n_bad = bad; *fired_out = c.fired;
    return 1;
}
static void t_imm(void)
{
    unsigned long cmp, bad;
    int fired;
    printf("T-IMM: every closed record is byte-equal to its snapshot at the instant both consumers have passed it (A1.D1)\n");
    CHECK(imm_run(g_pool64, 64u, 0, 1, &cmp, &bad, &fired), "pool of 64, deferred schedule, a RESET instruction: the run completed");
    printf("       %lu records compared, %lu changed\n", cmp, bad);
    CHECK(cmp >= 400u, "at least 400 closed records were snapshotted and compared after the consumers passed them (a test that compared nothing proves nothing)");
    CHECK(bad == 0u, "*** pool of 64: every snapshotted record is byte-equal to its snapshot after both consumers have run (and the continuation wrote nothing into the open record)");
    CHECK(imm_run(g_pool8, 8u, 0, 1, &cmp, &bad, &fired), "pool of 8, deferred schedule, a RESET instruction: the run completed");
    printf("       %lu records compared, %lu changed\n", cmp, bad);
    CHECK(cmp >= 400u && bad == 0u, "*** pool of 8: at least 400 records compared, none changed (slots are reused: only records still resident are compared)");
    CHECK(imm_run(NULL, 0u, 1, 0, &cmp, &bad, &fired), "host schedule, a machine reset from on_frame (admitted, ADR-0067 D3 (iv)): the run completed");
    printf("       %lu records compared, %lu changed, reset from on_frame fired: %d\n", cmp, bad, fired);
    CHECK(fired && cmp >= 100u && bad == 0u, "*** the reset-closed records (processed by Denise 'reset-only') are byte-equal too, and the on_frame reset happened (host schedule: snapshots after the replay, the limit the specification states)");
    CHECK(imm_run(NULL, 0u, 0, 1, &cmp, &bad, &fired) && cmp >= 400u && bad == 0u, "host schedule with a RESET instruction: at least 400 records compared at the step boundary after their close, none changed");
}

/* ================================================================== T-SLOT */
static void t_slot(void)
{
    uint64_t seen, rs0;
    unsigned long clocks;
    unsigned i, bad = 0, pending;
    am_status_t st = AM_OK;
    printf("T-SLOT: the slot returns to the pool only when both consumers have passed it (A1.D3)\n");
    CHECK(r26_programme(&g_m), "the T5 programme set up");
    rs0 = g_m.denise.replayed_serial;
    CHECK(am_bus_den_defer(&g_m.bus, g_pool4, 4u) == AM_OK, "the deferred schedule over a 4-record pool");
    g_nsnap = 0;
    seen = g_m.bus.den_serial;
    for (clocks = 0; clocks < 5000ul; clocks++) {
        st = am_bus_elapse(&g_m.bus, 1u, &g_m.memory);
        am_bus_paula_sync(&g_m.bus);              /* Paula stays ahead: the Denise half alone is under test, and nobody waits for Denise */
        while (seen < g_m.bus.den_serial) {
            am_den_record_t *rec = pool_find(g_pool4, 4u, seen);
            if (rec != NULL && rec->closed) snap_take(rec);
            seen++;
        }
        if (st != AM_OK) break;
    }
    printf("       %lu clocks; the failing status %d; pending %u; den_serial %llu\n", clocks, (int)st, (unsigned)g_m.bus.den_n_pending, (unsigned long long)g_m.bus.den_serial);
    CHECK(st == AM_ERROR_CAPACITY, "*** the clock at which the open would take a pending record's slot returns AM_ERROR_CAPACITY");
    CHECK(g_m.bus.den_closed_overflow, "den_closed_overflow is set");
    pending = g_m.bus.den_n_pending;
    CHECK(pending == 4u, "all four pool slots hold a closed record Denise has not processed");
    /* the record whose close failed the clock is closed and unchanged: snapshot it now, then compare every pending record */
    {
        am_den_record_t *last = pool_find(g_pool4, 4u, g_m.bus.den_serial);
        if (last != NULL && last->closed && g_nsnap < sizeof g_snap / sizeof g_snap[0]) {
            int have = 0;
            for (i = 0; i < g_nsnap; i++) if (g_snap[i].serial == last->serial) have = 1;
            if (!have) snap_take(last);
        }
    }
    {
        unsigned long cmp = 0;
        bad = snap_compare(g_pool4, 4u, &cmp);
        printf("       %lu pending records compared, %u changed\n", cmp, bad);
        CHECK(cmp == 4u && bad == 0u, "*** every one of the four pending records is byte-equal to its snapshot: none was overwritten");
    }
    CHECK(g_m.denise.replayed_serial == rs0, "Denise has processed none of them (no wait was made: replayed_serial is where the deferral found it)");
}

/* ================================================================== T-LEND */
typedef struct { am_machine_t *m; unsigned long line_n, frame_n; unsigned long line_sum_ok, line_other, frame_other, frame_zero; unsigned seen_line[4], seen_frame[4]; } lend_t;
static void lend_on_line(void *ctx, const am_display_line_t *l)
{
    lend_t *t = ctx; unsigned d;
    (void)l;
    d = t->m->denise.ring_w - t->m->denise.ring_r;
    t->line_n++;
    if (d < 4u) t->seen_line[d]++;
    if (d != 1u) t->line_other++;
}
static void lend_on_frame(void *ctx)
{
    lend_t *t = ctx; unsigned d;
    d = t->m->denise.ring_w - t->m->denise.ring_r;
    t->frame_n++;
    if (d < 4u) t->seen_frame[d]++;
    if (d != 0u) t->frame_other++;
}
static void t_lend(void)
{
    static lend_t t;
    static am_display_sink_t sink;
    unsigned long step;
    printf("T-LEND: the release point seen white-box (A1.D2 (c)) - the one test that sees it on one core\n");
    /* the host schedule */
    CHECK(r26_programme(&g_m), "the T5 programme set up (host schedule)");
    memset(&t, 0, sizeof t); t.m = &g_m;
    sink.on_line = lend_on_line; sink.on_frame = lend_on_frame; sink.ctx = &t;
    (void)am_bus_display_attach(&g_m.bus, &sink);
    for (step = 0; step < 80000ul && g_m.timing.frame < 3u; step++) if (am_machine_step(&g_m) != AM_OK) break;
    printf("       host schedule: %lu on_line calls (ring depth seen 0/1/2/3: %u/%u/%u/%u), %lu on_frame calls (%u/%u/%u/%u)\n",
           t.line_n, t.seen_line[0], t.seen_line[1], t.seen_line[2], t.seen_line[3], t.frame_n, t.seen_frame[0], t.seen_frame[1], t.seen_frame[2], t.seen_frame[3]);
    CHECK(t.frame_n >= 1u && t.line_n >= 100u, "the probe ran: at least one on_frame and 100 on_line calls were observed (a probe that never ran proves nothing)");
    CHECK(t.line_other == 0u, "*** every on_line call sees ring_w - ring_r == 1: the row is LENT to the sink, not yet released (fails against HEAD, whose pop releases before the call: C-LEND)");
    CHECK(t.frame_other == 0u, "*** every on_frame call sees 0: the row was released before on_frame (JT03: a release after on_frame sees 1)");
    /* the deferred schedule: the wait delivers */
    CHECK(r26_programme(&g_m), "the T5 programme set up (deferred schedule)");
    CHECK(am_bus_den_defer(&g_m.bus, g_pool64, 64u) == AM_OK, "the deferred schedule over a 64-record pool");
    memset(&t, 0, sizeof t); t.m = &g_m;
    (void)am_bus_display_attach(&g_m.bus, &sink);
    for (step = 0; step < 80000ul && g_m.timing.frame < 3u; step++) {
        if (am_machine_step(&g_m) != AM_OK) break;
        if (g_m.bus.den_n_pending >= 40u) am_bus_den_wait(&g_m.bus, g_m.bus.den_serial - 1u);
    }
    am_bus_den_wait(&g_m.bus, g_m.bus.den_serial - 1u);
    printf("       deferred schedule: %lu on_line calls (%u/%u/%u/%u), %lu on_frame calls (%u/%u/%u/%u)\n",
           t.line_n, t.seen_line[0], t.seen_line[1], t.seen_line[2], t.seen_line[3], t.frame_n, t.seen_frame[0], t.seen_frame[1], t.seen_frame[2], t.seen_frame[3]);
    CHECK(t.line_n >= 100u, "the probe ran on the deferred schedule: at least 100 on_line calls");
    CHECK(t.line_other == 0u, "*** on the deferred schedule too, every on_line call sees 1");
    CHECK(t.frame_other == 0u, "and any on_frame call the wait made sees 0");
}

#ifndef R0526_AGAINST_HEAD
/* ================================================================== T-FULL */
typedef struct { unsigned long rows; } full_sink_t;
static void full_on_line(void *ctx, const am_display_line_t *l) { (void)l; ((full_sink_t *)ctx)->rows++; }
static void t_full(void)
{
    static full_sink_t fs;
    static am_display_sink_t sink;
    unsigned long step, rows_before, delivered_before;
    am_status_t st = AM_OK;
    int k;
    printf("T-FULL: a full ring at a line close is a latched error, raised at the clock of the close (A1.D2 (d), A1.D4 (3))\n");
    CHECK(r26_programme(&g_m), "the T5 programme set up (host schedule)");
    memset(&fs, 0, sizeof fs);
    sink.on_line = full_on_line; sink.on_frame = NULL; sink.ctx = &fs;
    (void)am_bus_display_attach(&g_m.bus, &sink);
    /* run into a line past its hpos-0 hook, then fill the ring white-box */
    for (step = 0; step < 4000ul && !(g_m.timing.vpos > 40u && g_m.timing.hpos >= 20u && g_m.timing.hpos < 100u); step++) (void)am_machine_step(&g_m);
    CHECK(g_m.timing.vpos > 40u && g_m.denise.ring_w == g_m.denise.ring_r && g_m.denise.ring_overflow == 0u, "a line is under way with the ring empty and the flag clear");
    rows_before = fs.rows; delivered_before = g_m.bus.den_rows_delivered;
    g_m.denise.ring_w = g_m.denise.ring_r + AM_DEN_RING;
    for (step = 0; step < 100ul; step++) { st = am_machine_step(&g_m); if (st != AM_OK) break; }
    CHECK(st == AM_ERROR_CAPACITY, "*** the closing clock returns AM_ERROR_CAPACITY (the bus read the flag at bus_den_process and raised den_record_overflow)");
    CHECK(g_m.denise.ring_overflow == 1u && g_m.denise.rows_dropped >= 1u && g_m.chipset.den_record_overflow, "the ring's latch is set, rows_dropped counts it and den_record_overflow is raised");
    CHECK(fs.rows == rows_before && g_m.bus.den_rows_delivered == delivered_before, "no row is delivered for that line (nor for the two injected slots: the clock failed before the delivery point)");
    for (k = 0; k < 3; k++) { st = am_machine_step(&g_m); if (st != AM_ERROR_CAPACITY) break; }
    CHECK(k == 3 && st == AM_ERROR_CAPACITY, "*** every later step also returns AM_ERROR_CAPACITY: the flag is never cleared (the permanence A1.D6 states; register R-DN-FLAG)");
    CHECK(am_machine_reset(&g_m) == AM_ERROR_CAPACITY, "am_machine_reset returns it too (am_machine.c:259): only a re-initialised machine runs again");
    CHECK(g_m.denise.ring_overflow == 1u, "and the machine's reset did not clear Denise's latch");
}
#endif

int main(void)
{
    printf("R0526 - Denise's record: immutability, the slot-return predicate, the lend, the latch (machine level)\n");
    t_imm();
    t_slot();
    t_lend();
#ifndef R0526_AGAINST_HEAD
    t_full();
#endif
    printf("\n%d checks, %d failed\n", g_n, g_fail);
    return g_fail == 0 ? 0 : 1;
}
