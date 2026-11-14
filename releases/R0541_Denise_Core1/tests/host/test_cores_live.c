/*
 * test_cores_live.c - R0541 T-LIVE, the pthread liveness proof (specs/denise_core1_host.md 3.8; ADR-0080 D11 (6), D9 P1-P3, RATIFIED by
 * Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; ADR-0079 D2.6 (f) (6); mutants 1, 5, 6, 13, 14, 20). The real src/machine
 * code, a worker thread (tools/refexport/rx_cores.c) running am_cores_worker_run between waits on &cores->P.pub (the R0536 monitor
 * protocol in inline assembly), the two threads pinned to distinct CPUs (fewer than two: INVALID), THE DEADLINE DISABLED (delta 0: never),
 * every run under the progress watchdog (60 s without progress, classified by D10.6 (d)), and - with aminds_machine_cores_check - P1 and
 * P2 asserted at every wait entry and poll and the worker's slot assertion at every replay (a violation aborts: the run fails).
 *   T-LIVE-1  seeded delays before each replay (seeds 1..16, the distribution printed by rx_cores), the first 1,500 fields of State of the
 *             Art (odd seeds) and Capricorn One (even seeds);
 *   T-LIVE-2  R0522's 585-line step (run B), the worker held without bound relative to any deadline (it replays only on a grant from a
 *             core-0 wait): at least FQ_FLOOR(585) = 165 forced full-queue waits [Gate 4: was 330];
 *   T-LIVE-3  run F, a step of at least 1,155 lines (asserted before counting; a test size, not a bound): at least FQ_FLOOR(lines) forced waits (450 at 1,155) [Gate 4: was 900];
 *   T-LIVE-4  every delay 0; and a delay of one whole step (the worker released only when core 0 has closed the step, or inside a wait);
 *   LITMUS    (mutant 13) a worker thread replays 200,000 empty records while core 0 reads replayed_serial then ring_w, each with acquire:
 *             the rows produced never trail the records replayed;
 * each run's output - every F line (frame hash, lines, per-row hashes, samples, step), the rows and the samples - equals the serial
 * schedule's; its seed, CPUs, counters (fqw, ww, mw, spins, the longest wait) and rcm (the worker's largest per-replay CPU time; above
 * 100 us is a FINDING, printed) are printed.
 * Usage: test_cores_live [full|quick]. `quick` (T-LIVE-2, -3, seed 1 on run B, the litmus) is what the variants run: the outline-atomics
 * check library (test_cores_live_outline), the un-instrumented library (test_cores_live_plain, output equality only) and ThreadSanitizer
 * (test_cores_live_tsan, T-LIVE-5).
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include <pthread.h>
#include <sched.h>

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_disk_medium_t MED;
static hx_rec_t COR;
static hx_rec_t REF[5];   /* 0 run B, 1 run F, 2 run S, 3 SotA, 4 Capricorn */
static _Atomic int IN_STEP, HOLD_STEP, LSTOP;
static unsigned g_findings;

/* [Gate 4: the bound of the forced full-queue waits, derived from the mechanism and not from the lines alone.] A step that opens L records
 * needs L - (N - 1) of them to wait for a replay (255 fit in the 256-deep pool with nothing replayed), N = AM_DEN_POOL. The held worker is
 * granted by core 0's clock hook: one grant at the wait's entry and, at most, one more when a 64th-spin read of the hook happens after the
 * first replay is done and before the loop reloads replayed_serial (cores_spin, am_bus.c; rx_now_grant, rx_cores.c: at most one grant
 * outstanding until its replay is done, and the loop exits at the next reload). A wait therefore yields one replay, or two on that race, never
 * more; one more replay may be carried in from the previous step's last wait. So waits >= ceil((L - (N - 1) - 1) / 2). Gate 3's 330 (and 900)
 * assumed one replay a wait and sat one above the one-replay floor L - N (329; measured 329 once in verify, 330 once in 80 runs). */
#define FQ_FLOOR(L) ((((uint64_t)(L)) - (AM_DEN_POOL - 1u)) / 2u)   /* = ceil((L - (N - 1) - 1) / 2) */
static void pre_whole_step(void *ctx)
{
    (void)ctx;   /* T-LIVE-4: "a whole step" - the worker waits while core 0 is inside a step and not inside a wait */
    while (atomic_load(&HOLD_STEP) && atomic_load(&IN_STEP) && __atomic_load_n(&M.bus.wait_active, __ATOMIC_RELAXED) == AM_CORES_W_NONE) sched_yield();
}
static int boot_input(int in)
{
    if (in == 0) rom_run_b(ROM); else if (in == 1) rom_run_f(ROM); else if (in == 2) rom_run_s(ROM);
    if (in <= 2) return hx_boot(&M, ROM, sizeof ROM, NULL);
    return hx_load_adf(in - 3, &MED) && hx_boot(&M, hx_rom, hx_rom_len, &MED);
}
static uint64_t fields_of(int in) { return in == 0 || in == 2 ? 12u : in == 1 ? 6u : 1500u; }
static int run(hx_rec_t *r, int in, int cores, int mode, uint64_t seed, uint64_t *maxlines)
{
    rx_cores_cfg_t cfg; uint64_t steps = 0; int ok = 1;
    hx_rec_init(r, 0); if (maxlines) *maxlines = 0;
    if (!boot_input(in) || !hx_attach(&M, r, &LOG)) return 0;
    if (cores) {
        hx_cfg(&cfg, mode, seed);
        if (mode == RX_DELAY_HOOK) { cfg.pre_replay = pre_whole_step; }
        if (!hx_cores_begin(&M, &cfg)) return 0;
    }
    while (M.bus.fields_closed < fields_of(in) && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial; am_status_t st;
        r->step = steps;
        atomic_store(&IN_STEP, 1);
        st = am_machine_step(&M);
        atomic_store(&IN_STEP, 0);
        if (st != AM_OK) { printf("  step %llu returned %d\n", (unsigned long long)steps, (int)st); ok = 0; break; }
        hx_after_step(r);
        if (maxlines && M.bus.den_serial - s0 > *maxlines) *maxlines = M.bus.den_serial - s0;
        steps++;
    }
    if (M.bus.fields_closed < fields_of(in)) ok = 0;
    if (cores) {
        uint64_t rcm = rx_cores_rcm_ns();
        printf("    run: input %d mode %d seed %llu cpus %d/%d: fqw %llu ww %llu mw %llu spins %llu longest-wait %llu, delays %llu (max %llu ns), rcm %llu ns%s\n", in, mode,
               (unsigned long long)seed, rx_cores_core0_cpu(), rx_cores_worker_cpu(), (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.ww,
               (unsigned long long)M.bus.mw, (unsigned long long)M.bus.spins, (unsigned long long)M.bus.wait_max, (unsigned long long)rx_cores_delays(),
               (unsigned long long)rx_cores_delay_max_ns(), (unsigned long long)rcm, rcm > 100000u ? "  FINDING: a largest replay above 100 us (D10.6)" : "");
        if (rcm > 100000u) g_findings++;
        ok = hx_cores_end(&M) && ok;
    } else ok = hx_detach(&M) && ok;
    return ok;
}
static int same(const hx_rec_t *a, const hx_rec_t *b) { return hx_fl_prefix(a, b) < 0 &&   /* [R0555 / ADR-0085 D10.2: content, not step; was hx_fl_diff(a, b, 1)] */
                                                      a->chain == b->chain && a->n_line == b->n_line && a->n_sample == b->n_sample; }
/* [R0555 / ADR-0085 D4.7: run F's 1,170-line step is R-EXP-INLINE's construct - its F partition is timing-dependent by the ratified exception
 * to D1.2; every row and sample is still compared, by the chain and the counts] */
static int same_rows(const hx_rec_t *a, const hx_rec_t *b) { return a->chain == b->chain && a->n_line == b->n_line && a->n_sample == b->n_sample; }
static int ref_of(int in) { return in; }

/* LITMUS (mutant 13): records without entries, replayed by a pthread; core 0 reads replayed_serial, then ring_w */
static am_denise_t LDEN;
static am_den_record_t LREC[64];
#define LN 200000u
static void *litmus_worker(void *arg)
{
    uint64_t s;
    (void)arg;
    for (s = 1; s <= LN && !atomic_load(&LSTOP); s++) {
        am_den_record_t *rec = &LREC[s % 64u];
        while (atomic_load_explicit(&LDEN.ring_w, memory_order_relaxed) - atomic_load_explicit(&LDEN.ring_r, memory_order_acquire) >= 256u && !atomic_load(&LSTOP)) sched_yield();
        am_den_record_open(rec, s, 0u, (uint16_t)(s % 300u), 1u);
        am_den_record_close(rec);
        (void)am_denise_replay(&LDEN, rec);
    }
    return NULL;
}
static int litmus(uint64_t *checked)
{
    pthread_t t; uint64_t bad = 0, n = 0, r, w;
    if (am_denise_init(&LDEN) != AM_OK) return 0;
    atomic_store(&LSTOP, 0);
    pthread_create(&t, NULL, litmus_worker, NULL);
    do {
        r = atomic_load_explicit(&LDEN.replayed_serial, memory_order_acquire);
        w = atomic_load_explicit(&LDEN.ring_w, memory_order_acquire);
        if (w < r) bad++;                                  /* every record replayed has produced its row (empty records: one row each) */
        while (atomic_load_explicit(&LDEN.ring_r, memory_order_relaxed) != w) am_denise_ring_release(&LDEN);
        n++;
    } while (r < LN);
    atomic_store(&LSTOP, 1);
    pthread_join(t, NULL);
    *checked = n;
    return bad == 0u && atomic_load(&LDEN.ring_overflow) == 0u;
}

int main(int argc, char **argv)
{
    int full = !(argc > 1 && !strcmp(argv[1], "quick")), i;
    uint64_t ml = 0, nlit = 0;
    printf("=== R0541 T-LIVE: the pthread liveness proof, %s (library: %s) ===\n", full ? "full" : "quick", R0541_LIB_FLAGS);
    for (i = 0; i < 3; i++) HX_CHECK(run(&REF[i], i, 0, 0, 0, NULL), "the serial reference of %s", i == 0 ? "run B" : i == 1 ? "run F" : "run S");
    /* T-LIVE-2, -3 */
    HX_CHECK(run(&COR, 0, 1, RX_DELAY_LOCKSTEP, 0, &ml) && ml == 585u && M.bus.fqw >= FQ_FLOOR(ml) && same(&REF[0], &COR),
             "T-LIVE-2: run B's 585-line step (%llu lines) with the worker held without bound: %llu forced full-queue waits (at least %llu [Gate 4: the mechanism's floor]), P1-P3 held, output equal",
             (unsigned long long)ml, (unsigned long long)M.bus.fqw, (unsigned long long)FQ_FLOOR(ml));
    HX_CHECK(run(&COR, 1, 1, RX_DELAY_LOCKSTEP, 0, &ml) && ml >= 1155u && M.bus.fqw >= FQ_FLOOR(ml) && same_rows(&REF[1], &COR),   /* [R0555: same_rows, D4.7] */
             "T-LIVE-3: run F's step of %llu lines (at least 1,155, asserted before the count) with the worker held: %llu forced waits (at least %llu [Gate 4: the mechanism's floor]), output equal",
             (unsigned long long)ml, (unsigned long long)M.bus.fqw, (unsigned long long)FQ_FLOOR(ml));
    /* T-LIVE-4 */
    HX_CHECK(run(&COR, 0, 1, RX_DELAY_NONE, 0, NULL) && same(&REF[0], &COR), "T-LIVE-4: run B with every delay 0: output equal");
    atomic_store(&HOLD_STEP, 1);
    /* [R0555 / ADR-0085 D2: run S reads no CLXDAT, so no merge wait exists to release the worker (was: && M.bus.mw > 0u)] */
    HX_CHECK(run(&COR, 2, 1, RX_DELAY_HOOK, 0, NULL) && same(&REF[2], &COR), "T-LIVE-4: run S with a delay of a whole step (the worker released when core 0 has closed the step or waits): output equal");
    atomic_store(&HOLD_STEP, 0);
    HX_CHECK(run(&COR, 0, 1, RX_DELAY_LIVE, 1u, NULL) && same(&REF[0], &COR), "seeded delays (seed 1) on run B: output equal");
    HX_CHECK(litmus(&nlit), "LITMUS: %u empty records replayed by a pthread while core 0 read replayed_serial then ring_w %llu times: the rows never trailed the records", LN,
             (unsigned long long)nlit);
    if (full) {
        uint64_t seed;
        if (!hx_load_rom()) { HX_CHECK(0, "the Kickstart ROM is required for T-LIVE-1 (a missing input fails)"); return hx_finish("T-LIVE"); }
        HX_CHECK(run(&REF[3], 3, 0, 0, 0, NULL) && run(&REF[4], 4, 0, 0, 0, NULL), "the serial references of State of the Art and Capricorn One, 1,500 fields each");
        for (seed = 1; seed <= 16u; seed++) {
            int in = (seed & 1u) ? 3 : 4;
            HX_CHECK(run(&COR, in, 1, RX_DELAY_LIVE, seed, NULL) && same(&REF[ref_of(in)], &COR), "T-LIVE-1 seed %llu: %s, 1,500 fields with seeded delays: output equal (%llu delays)",
                     (unsigned long long)seed, in == 3 ? "State of the Art" : "Capricorn One", (unsigned long long)rx_cores_delays());
        }
    }
    printf("T-LIVE: rcm findings (a largest replay above 100 us): %u\n", g_findings);
    return hx_finish("T-LIVE");
}
