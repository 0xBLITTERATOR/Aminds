/*
 * test_cores_merge.c - R0541 T-MERGE, the boundary merge on the cores schedule (specs/denise_core1_host.md 3.5; ADR-0080 D8.3, D5,
 * RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutants 17, 18). Linked with aminds_machine_cores.
 *
 * The collision programme of R0518's suite and R0520's T9 (releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c:49-70,
 * reproduced here: the 68000 in BRA.S * at $0F00, RESET ; BRA.S * at $0F10, an empty Copper list, sprites 0 and 2 armed at the same
 * position, then sprite 4 instead of 2), run for three fields with a RESET instruction executed mid-line in field 1 (N8: the record
 * that holds the RESET_INSTR is S + k - 1 at the next merge). A serial logged run is the reference; the cores schedule runs with a
 * SCRIPTED WORKER inside core 0's waits (the test's clock hook, single-threaded), in three policies:
 *   STOP2   at the merge's wait the worker replays up to S + k - 2 and then STOPS (no further replay until the wait has ended; the
 *           wrap wait may replay): a merge that waited for S + k - 1 (mutant 17) never ends - the hook's deadline names it;
 *   AT1     at the merge's wait the worker replays everything published, S + k - 1 included: the merge runs with Denise one record ahead;
 *   ONLY    the worker replays one record per poll, inside any wait only: without the merge's wait (mutant 18) Denise lags at the merge.
 * [R0555 / ADR-0085 D2 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."), D11's in-place list: the merge is no longer at the step's
 * boundary but at a CLXDAT read, bound den_serial - 2, so the 68000 at $0F00 now READS CLXDAT in a loop (move.w $DFF00E,d0 ; bra.s) and
 * the policies act at the read's wait, its bound den_serial - 2 in place of S + k - 2; the residual accumulators are compared at each
 * wrapping step after the test (the worker's thread here) has replayed every closed record - the wrap wait that guaranteed it is gone
 * (D3). Amended where it lives. Was: a parked 68000 (BRA.S *), the boundary merge, the comparison at the wrap wait.]
 * After EVERY step the live CLXDAT and the accumulated clx_merged equal the serial run's; at the end of every wrapping step (both
 * schedules have replayed every closed record there) Denise's residual accumulators (clx_due, due_key, clx_last, last_key,
 * last_serial) equal the serial run's. A differential test, not a restatement.
 */
#include "cores_harness.h"
#include "aminds/am_cores.h"

#define NSTEP_MAX 400000u
static am_machine_t M;
static am_present_log_t LOG;
static hx_rec_t R;
typedef struct { uint16_t clxdat, merged; } st_t;
typedef struct { uint16_t due, last; am_den_key_t due_key[16], last_key[16]; uint64_t last_serial; uint64_t step; } acc_t;
static st_t SER_ST[NSTEP_MAX];
static acc_t SER_ACC[64]; static unsigned SER_NACC;
static uint64_t SER_STEPS, RESET_STEP;

static void mw16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
static void sprite(am_machine_t *m, unsigned n, uint16_t pos, int arm)
{
    uint16_t b = (uint16_t)(0x140 + 8u * n);
    reg(m, (uint16_t)(b + 2u), 0u);
    if (!arm) return;
    reg(m, b, pos); reg(m, (uint16_t)(b + 6u), 0xFFFFu); reg(m, (uint16_t)(b + 4u), 0xFFFFu);
}
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&m->memory, 0);
    mw16(m, 0x0F00u, 0x3039u); mw16(m, 0x0F02u, 0x00DFu); mw16(m, 0x0F04u, 0xF00Eu); mw16(m, 0x0F06u, 0x60F8u);   /* [R0555] L: move.w $DFF00E,d0 ; bra.s L */
    mw16(m, 0x0F10u, 0x4E70u); mw16(m, 0x0F12u, 0x60FEu);
    mw16(m, 0x2F00u, 0xFFFFu); mw16(m, 0x2F02u, 0xFFFEu);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    m->cpu.pc = 0x0F00u;
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2's sort; ADR-0037 A3 C-DN13/C-DN15 and the ADR-0039 annotation N2, RATIFIED 2026-12-04; Gate 3 finding
     * G3-F2: this file is not in RE-10.2's named list): was no DIWSTRT write, the reset window (DIWSTRT = DIWSTOP = 0), OPEN under the old interval and
     * CLOSED under the flip-flop (HSTART 0 never matches Denise's counter 2..455), so the sprites' collisions this programme merges never registered
     * (C-CX1: only inside the window). HSTART = AM_DEN_PICTURE_END_P with DIWSTOP still 0: the old span from the picture end to 256, lines 0..255. */
    reg(m, 0x08E, (uint16_t)AM_DEN_PICTURE_END_P);
    sprite(m, 0u, 0x3040u, 1); sprite(m, 2u, 0x3040u, 1);
    return 1;
}
static void acc_take(acc_t *a, const am_denise_t *d, uint64_t step)
{
    a->due = d->clx_due; a->last = d->clx_last; a->last_serial = d->last_serial; a->step = step;
    memcpy(a->due_key, d->due_key, sizeof a->due_key); memcpy(a->last_key, d->last_key, sizeof a->last_key);
}
static int acc_eq(const acc_t *a, const acc_t *b)
{
    return a->due == b->due && a->last == b->last && a->last_serial == b->last_serial && a->step == b->step &&
           memcmp(a->due_key, b->due_key, sizeof a->due_key) == 0 && memcmp(a->last_key, b->last_key, sizeof a->last_key) == 0;
}

enum { POL_STOP2 = 1, POL_AT1 = 2, POL_ONLY = 3 };
static struct { int policy; uint64_t ticks; int stopped_in_merge; uint64_t merges_at_sk2, merges_ahead; } SC;
static void replay_one(void)
{
    uint64_t r = atomic_load_explicit(&M.denise.replayed_serial, memory_order_acquire);
    const am_den_record_t *rec;
    if (r >= atomic_load_explicit(&M.cores.P.pub, memory_order_acquire)) return;
    rec = &M.cores.pool[r % M.cores.pool_n];
    if (rec->reset_only) am_denise_process_reset_only(&M.denise, rec); else (void)am_denise_replay(&M.denise, rec);
}
static uint64_t scripted_now(void *ctx)
{
    (void)ctx;
    SC.ticks++;
    if (M.bus.wait_active == AM_CORES_W_MERGE) {
        uint64_t upto = M.bus.den_serial - 2u;   /* [R0555 / ADR-0085 D2.2: the read's bound; was S + k - 2] */
        uint64_t r = atomic_load_explicit(&M.denise.replayed_serial, memory_order_acquire);
        if (SC.policy == POL_STOP2) { while (r < upto) { replay_one(); r = atomic_load_explicit(&M.denise.replayed_serial, memory_order_acquire); } SC.merges_at_sk2++; }
        else if (SC.policy == POL_AT1) { (void)am_cores_worker_run(&M.cores); SC.merges_ahead++; }
        else replay_one();
    } else if (M.bus.wait_active != AM_CORES_W_NONE) {
        if (SC.policy == POL_ONLY) replay_one(); else (void)am_cores_worker_run(&M.cores);
    }
    return SC.ticks;
}

/* one run: the serial reference (cores = 0) or a cores run with a policy; returns 0 on a failed step */
static int run(int cores, int policy, unsigned *bad_st, unsigned *bad_acc, unsigned *nacc)
{
    am_cores_clock_t clk;
    uint64_t steps = 0, fc0;
    unsigned na = 0;
    hx_rec_init(&R, 0);
    if (!setup(&M) || !hx_attach(&M, &R, &LOG)) return 0;
    if (cores) {
        memset(&SC, 0, sizeof SC); SC.policy = policy;
        memset(&clk, 0, sizeof clk); clk.now = scripted_now; clk.delta = 100000u; clk.delta_lock = 100000u;   /* a merge that waits for what the worker will not replay stalls */
        if (am_machine_cores_start(&M, &clk) != AM_OK) { puts("  am_machine_cores_start refused"); return 0; }
    }
    *bad_st = 0; *bad_acc = 0;
    while (M.bus.fields_closed < 3u && steps < NSTEP_MAX) {
        am_status_t st;
        if (M.bus.fields_closed == 1u && M.timing.vpos == 0x40u && M.timing.hpos >= 100u && RESET_STEP == 0u && !cores) RESET_STEP = steps;
        if (steps == RESET_STEP && RESET_STEP != 0u) M.cpu.pc = 0x0F10u;                     /* RESET ; BRA.S * (R0520 T9): a RESET_INSTR mid-line */
        if (steps == RESET_STEP + 200u && RESET_STEP != 0u) { (void)am_memory_set_overlay(&M.memory, 0); sprite(&M, 2u, 0u, 0); sprite(&M, 4u, 0x3040u, 1);
                                                               sprite(&M, 0u, 0x3040u, 1); M.cpu.pc = 0x0F00u; reg(&M, 0x080, 0u); reg(&M, 0x082, 0x2F00u); reg(&M, 0x088, 0u); }
        fc0 = M.bus.fields_closed;
        R.step = steps;
        st = am_machine_step(&M);
        if (st != AM_OK) { printf("  step %llu returned %d (stall record: wait %s awaited %llu replayed %llu)\n", (unsigned long long)steps, (int)st,
                                  am_cores_wait_name(cores ? M.bus.stall.name : 0u), (unsigned long long)(cores ? M.bus.stall.awaited : 0u),
                                  (unsigned long long)(cores ? M.bus.stall.replayed : 0u)); return 0; }
        hx_after_step(&R);
        if (!cores) { SER_ST[steps].clxdat = M.chipset.clxdat; SER_ST[steps].merged = M.chipset.clx_merged; }
        else if (steps < SER_STEPS && (SER_ST[steps].clxdat != M.chipset.clxdat || SER_ST[steps].merged != M.chipset.clx_merged)) {
            if (*bad_st < 3u) printf("    step %llu: clxdat %04x merged %04x, serial %04x %04x\n", (unsigned long long)steps, M.chipset.clxdat, M.chipset.clx_merged,
                                     SER_ST[steps].clxdat, SER_ST[steps].merged);
            (*bad_st)++;
        }
        if (M.bus.fields_closed != fc0 && na < 64u) {   /* a wrapping step: every closed record replayed on both schedules */
            acc_t a;
            if (cores) (void)am_cores_worker_run(&M.cores);   /* [R0555 / ADR-0085 D3: no wrap wait - the worker (this thread) catches up first] */
            acc_take(&a, &M.denise, steps);
            if (!cores) SER_ACC[na] = a; else if (na >= SER_NACC || !acc_eq(&a, &SER_ACC[na])) (*bad_acc)++;
            na++;
        }
        steps++;
    }
    if (!cores) { SER_STEPS = steps; SER_NACC = na; }
    else if (steps != SER_STEPS) (*bad_st)++;
    *nacc = na;
    if (cores && am_machine_cores_stop(&M) != AM_OK) return 0;
    return 1;
}

int main(void)
{
    static const char *pn[4] = { "", "STOP2 (the worker stopped at S+k-2 in the merge's wait)", "AT1 (the worker at S+k-1 at the merge)", "ONLY (the worker runs only inside a wait, one record a poll)" };
    unsigned bs, ba, na, nz = 0, i;
    int p;
    printf("=== R0541 T-MERGE: the boundary merge on the cores schedule (library: %s) ===\n", R0541_LIB_FLAGS);
    HX_CHECK(run(0, 0, &bs, &ba, &na) && RESET_STEP != 0u, "the serial logged reference ran %llu steps over three fields, a RESET instruction executed at step %llu, %u wrapping steps",
             (unsigned long long)SER_STEPS, (unsigned long long)RESET_STEP, na);
    for (i = 0; i < SER_STEPS; i++) if (SER_ST[i].merged != 0u) nz++;
    HX_CHECK(nz > 1000u, "the programme collides: clx_merged is non-zero after %u of the %llu steps", nz, (unsigned long long)SER_STEPS);
    for (p = POL_STOP2; p <= POL_ONLY; p++) {
        int ok = run(1, p, &bs, &ba, &na);
        HX_CHECK(ok && bs == 0u, "%s: after every one of the %llu steps CLXDAT and clx_merged equal the serial run's (%u differ)", pn[p], (unsigned long long)SER_STEPS, bs);
        HX_CHECK(ok && ba == 0u && na == SER_NACC, "%s: at each of the %u wrapping steps the residual accumulators equal the serial run's", pn[p], na);
        if (p == POL_STOP2) HX_CHECK(ok && SC.merges_at_sk2 > 0u, "%s: %llu merges ran with Denise stopped at S+k-2", pn[p], (unsigned long long)SC.merges_at_sk2);
        if (p == POL_AT1) HX_CHECK(ok && SC.merges_ahead > 0u, "%s: %llu merges ran with Denise at S+k-1 (the RESET_INSTR record among them, N8)", pn[p], (unsigned long long)SC.merges_ahead);
        if (p == POL_ONLY) HX_CHECK(ok && M.bus.mw > 900u, "%s: %llu merge waits had to wait (three fields, about one a closed line)", pn[p], (unsigned long long)M.bus.mw);
    }
    return hx_finish("T-MERGE");
}
