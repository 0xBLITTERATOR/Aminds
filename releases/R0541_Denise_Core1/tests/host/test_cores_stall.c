/*
 * test_cores_stall.c - R0541 T-STALL, the deadline (specs/denise_core1_host.md 3.9; ADR-0080 D10, D10.6, RATIFIED by Francesco 2026-10-11,
 * "A-Q2: (a); A-Q1: sì a tutti i gruppi."; ADR-0079 D2.6 (f) (8); mutants 8, 21). Linked with aminds_machine_cores_check (P1/P2 asserted)
 * and tools/refexport/rx_cores.c; the worker is a pthread whose replays the test controls through rx_cores' pre-replay hook.
 *
 * (a)-(f) THE INJECTED CLOCK: every call of the hook by core 0 is one tick; delta = 2,000 ticks, delta_lock = 200.
 *   (a)(f) a SLOW worker: each replay waits for 500 ticks of core 0's polls (below delta), so a wait that spans many replays - the
 *          wrapping step after run B's 585-line step needs some 255 - lasts far more than delta: no stall, F lines equal the serial run's
 *          (a per-step or per-wait deadline, mutant 8, stalls there);
 *   (b)    a STOPPED worker (it replays no serial above a limit the test sets): each wait returns AM_ERROR_WORKER_STALLED with the record
 *          {name, awaited, replayed, pub, bus_serial, paula_serial, pending, elapsed} - fq, merge, wrap, drain-reset, drain-sink, quiesce
 *          (drain-switch needs AM_CORES_SWITCH: T-SWITCH runs its stall case);
 *   (c)(d) stopped INSIDE the critical section (the lock word 2, the worker's): the merge returns the stall with name lock, holder 2,
 *          after delta_lock (not delta); the other waits after delta;
 *   (e)    the full-queue stall raises the capacity flag too, and the step returns the stall status before the capacity status.
 * [R0555 / ADR-0085 D2, D3, D9.1 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."), D11's in-place list: the merge's wait is a CLXDAT
 * read's (bound den_serial - 2) and the wrap wait is removed. So (b) merge and (c)(d) lock run on a guest that reads CLXDAT in a loop
 * (rom_clx_loop); (b) wrap is retired; (a)'s wait that spans many replays is the final display detach's drain-sink (the wrap wait it was is
 * gone); the hooks' merge target is den_serial - 2; (g1) asserts the full-queue waits only (run B reads no CLXDAT: no merge wait). Amended
 * where it lives. Was: the merge at the step's boundary, the wrap wait, mw > 0 in (g1).]
 * (g) THE HOST CLOCK (D10.6): the worker thread's CPU-time clock, scaled delta 50 ms and delta_lock 5 ms of worker CPU:
 *   (g1)   the worker pinned to a CPU it shares with a busy thread, replaying only while core 0 waits (so every wait waits): run B's
 *          585-line step with its forced full-queue waits and the merge waits: no FATAL, F lines equal;
 *   (g2)   a stub worker that spins inside a replay without completing it: the named stall after the scaled delta of ITS CPU time, the wall
 *          time elapsed at least that;
 *   (g3)   the watchdog's classification rx_classify over a table of injected samples (rules (1)-(8) of D10.6 (d)), and once live: a worker
 *          that has work and that harness code blocks is a HARNESS FAIL, never INVALID (in a child process: the watchdog ends it);
 *          (g3g) a failed clock read is the FAIL host-clock-read, the hook returns the last good value, the flag is sticky.
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include <sched.h>
#include <pthread.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t SER, COR;

#define DELTA 2000u
#define DELTA_LOCK 200u
static _Atomic uint64_t TICKS, LIMIT, SLOW_K;
static _Atomic int STOPPING, SPIN_FOREVER, ONLY_IN_WAIT, BLOCK_HARD, MERGE_WRAP_ONLY, MERGE_ONLY, BUSY_STOP;
/* THE INJECTED CLOCK, gated by the worker's heartbeat: a tick passes at a poll of core 0 only if the worker's harness loop has run since
 * the previous poll, so time flows while the worker could act (it runs, or it is held by the test and spins in the hook) and stands still
 * while the host does not schedule it - a test on a loaded host neither stalls spuriously nor passes vacuously. UNGATED (every poll a
 * tick) for the lock scenario, where the worker spins inside src/machine's lock, outside the hook. */
static _Atomic uint64_t HB, HB_SEEN; static _Atomic int UNGATED;
static uint64_t inj_now(void *ctx)
{
    uint64_t h = atomic_load(&HB);
    (void)ctx;
    if (atomic_load(&UNGATED) || h != atomic_load(&HB_SEEN)) { atomic_store(&HB_SEEN, h); return atomic_fetch_add(&TICKS, 1u) + 1u; }
    return atomic_load(&TICKS);
}
#define BEAT() atomic_fetch_add(&HB, 1u)
static void pre_replay(void *ctx)
{
    uint64_t next = atomic_load_explicit(&M.denise.replayed_serial, memory_order_acquire) + 1u;
    (void)ctx;
    BEAT();
    while (next > atomic_load(&LIMIT) && !atomic_load(&STOPPING)) { BEAT(); sched_yield(); }                  /* (b): stopped above the limit */
    if (atomic_load(&SLOW_K)) { uint64_t t0 = atomic_load(&TICKS); while (atomic_load(&TICKS) < t0 + atomic_load(&SLOW_K) && !atomic_load(&STOPPING)) { BEAT(); sched_yield(); } }
    if (atomic_load(&SPIN_FOREVER)) { volatile uint64_t x = 0; while (!atomic_load(&STOPPING)) { x++; BEAT(); } }  /* (g2): burns its CPU, no progress */
    /* a worker that replays only what a merge's (and a wrap's) wait needs - its target read from core 0's words, stable inside the wait;
     * without the target the worker can race past it before core 0 has left the wait, and the named wait is not the one that expires */
    if (atomic_load(&MERGE_WRAP_ONLY) || atomic_load(&MERGE_ONLY)) {
        for (;;) {
            unsigned w = __atomic_load_n(&M.bus.wait_active, __ATOMIC_RELAXED);
            uint64_t tgt = 0;
            if (w == AM_CORES_W_MERGE) tgt = __atomic_load_n(&M.bus.den_serial, __ATOMIC_RELAXED) - 2u;   /* [R0555: the read's bound] */
            if ((tgt != 0u && next <= tgt) || atomic_load(&STOPPING)) break;
            { BEAT(); sched_yield(); }
        }
    }
    /* (g1): replay `next` only while core 0 waits for it - its target read from core 0's words, stable while it is inside the wait */
    if (atomic_load(&ONLY_IN_WAIT)) {
        for (;;) {
            unsigned w = __atomic_load_n(&M.bus.wait_active, __ATOMIC_RELAXED);
            uint64_t ds = __atomic_load_n(&M.bus.den_serial, __ATOMIC_RELAXED), tgt = 0;
            if (w == AM_CORES_W_FQ) tgt = ds + 1u - AM_DEN_POOL;
            else if (w == AM_CORES_W_MERGE) tgt = ds - 2u;   /* [R0555: the read's bound; was S + k - 2] */
            else if (w != AM_CORES_W_NONE) tgt = ds;
            if ((w != AM_CORES_W_NONE && next <= tgt) || atomic_load(&STOPPING)) break;
            { BEAT(); sched_yield(); }
        }
    }
    if (atomic_load(&BLOCK_HARD)) { struct timespec ts = { 0, 50000000 }; while (!atomic_load(&STOPPING)) nanosleep(&ts, NULL); }   /* (g3a): state S */
}
static void ctl_reset(void) { atomic_store(&LIMIT, UINT64_MAX); atomic_store(&SLOW_K, 0); atomic_store(&STOPPING, 0); atomic_store(&SPIN_FOREVER, 0);
                              atomic_store(&ONLY_IN_WAIT, 0); atomic_store(&BLOCK_HARD, 0); atomic_store(&TICKS, 0);
                              atomic_store(&MERGE_WRAP_ONLY, 0); atomic_store(&MERGE_ONLY, 0); }

/* [R0555] a guest that reads CLXDAT in a loop: L: move.w $0E(a6),d0 ; bra.s L - each read waits for line den_serial - 2 (ADR-0085 D2.2) */
static int g_clx_rom;
static void rom_clx_loop(unsigned char *rom) { asm_t a; rom_init(&a, rom); w16(&a, 0x302E); w16(&a, 0x000E); w16(&a, 0x60FA); }
static int begin(int injected, uint64_t d, uint64_t dl, int pin_cpu)
{
    rx_cores_cfg_t cfg;
    if (g_clx_rom) rom_clx_loop(ROM); else rom_run_b(ROM);
    hx_rec_init(&COR, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, &COR, &LOG)) return 0;
    rx_cores_cfg_default(&cfg);
    cfg.delay_mode = RX_DELAY_HOOK; cfg.pre_replay = pre_replay; cfg.watchdog_s = 0;
    if (injected) { cfg.deadline = RX_DEADLINE_CUSTOM; cfg.custom.now = inj_now; cfg.custom.delta = d; cfg.custom.delta_lock = dl; }
    else { cfg.deadline = RX_DEADLINE_CPU; cfg.delta = d; cfg.delta_lock = dl; }
    if (pin_cpu >= 0) cfg.worker_cpu = pin_cpu;
    return hx_cores_begin(&M, &cfg);
}
static void finish(void)
{
    atomic_store(&LIMIT, UINT64_MAX); atomic_store(&STOPPING, 1);   /* release whatever the hook holds; the stalled machine is then quiesced */
    if (M.bus.cores && M.bus.cores->started) { memset(&M.bus.stall, 0, sizeof M.bus.stall); (void)am_machine_cores_stop(&M); }
    rx_cores_stop(stdout);
    ctl_reset();
}
static am_status_t step_until(int (*cond)(void), uint64_t max)
{
    uint64_t n = 0; am_status_t st = AM_OK;
    while (!cond() && n < max) { COR.step = n; st = am_machine_step(&M); if (st != AM_OK) return st; hx_after_step(&COR); n++; }
    return st;
}
static int c_never(void) { return 0; }
static int c_three_fields(void) { return M.bus.fields_closed >= 3u; }
static void show_stall(const char *what)
{
    const am_cores_stall_t *s = &M.bus.stall;
    printf("    %s: FATAL cores-stall wait=%s awaited=%llu replayed=%llu pub=%llu bus=%llu paula=%llu pending=%u elapsed=%llu lock=%u holder=%u\n", what,
           am_cores_wait_name(s->name), (unsigned long long)s->awaited, (unsigned long long)s->replayed, (unsigned long long)s->pub,
           (unsigned long long)s->bus_serial, (unsigned long long)s->paula_serial, s->pending, (unsigned long long)s->elapsed, s->lock, s->holder);
}
static int stall_ok(unsigned name, uint64_t min_elapsed)
{
    const am_cores_stall_t *s = &M.bus.stall;
    return s->name == name && s->replayed < s->awaited && s->awaited <= s->pub && s->pending == (uint32_t)(s->pub - s->replayed) &&
           s->bus_serial == M.bus.den_serial && s->paula_serial == M.paula.cursor.serial && s->elapsed >= min_elapsed &&
           (name == AM_CORES_W_LOCK || s->elapsed < 4u * DELTA);
}

/* (g3) */
static void *busy(void *arg) { volatile uint64_t x = 0; (void)arg; while (!atomic_load(&BUSY_STOP)) x++; return NULL; }
static int vexp(rx_sample_t s, int want, const char *why_sub)
{
    char why[256]; int v = rx_classify(&s, why, sizeof why);
    if (v != want || (why_sub && !strstr(why, why_sub))) { printf("    classify: got %d (%s), want %d (%s)\n", v, why, want, why_sub ? why_sub : "-"); return 0; }
    return 1;
}

int main(void)
{
    am_status_t st;
    long d;
    printf("=== R0541 T-STALL: the deadline (library: %s) ===\n", R0541_LIB_FLAGS);
    ctl_reset();
    /* the serial reference */
    rom_run_b(ROM); hx_rec_init(&SER, 0);
    HX_CHECK(hx_boot(&M, ROM, sizeof ROM, NULL) && hx_attach(&M, &SER, &LOG) && hx_run_fields(&M, &SER, 12u, 0) != 0u, "the serial reference: run B, 12 fields");

    /* (a)(f) the slow worker, below delta */
    atomic_store(&SLOW_K, DELTA / 4u);
    HX_CHECK(begin(1, DELTA, DELTA_LOCK, -1), "(a) the cores schedule with an injected clock (delta %u ticks, delta_lock %u) and a slow worker (%u ticks a replay)", DELTA, DELTA_LOCK, DELTA / 4u);
    st = AM_OK;
    { uint64_t n = 0; while (M.bus.fields_closed < 12u && st == AM_OK && n < 40000000ull) { COR.step = n; st = am_machine_step(&M); if (st == AM_OK) hx_after_step(&COR); n++; } }
    if (st == AM_OK) st = am_machine_detach_display_sink(&M);   /* [R0555: the drain-sink waits for every closed record - many replays] */
    HX_CHECK(st == AM_OK && M.bus.stall.name == 0u, "(a)(f) no stall over 12 fields and the final display detach: the deadline is per progress (the longest wait %llu ticks, %llu times delta)",
             (unsigned long long)M.bus.wait_max, (unsigned long long)(M.bus.wait_max / DELTA));
    HX_CHECK(M.bus.wait_max > 10u * DELTA, "(a)(f) a wait spanned many replays: %llu ticks, more than ten times delta (a per-step deadline would have fired)", (unsigned long long)M.bus.wait_max);
    HX_CHECK(st == AM_OK && (d = hx_fl_prefix(&SER, &COR)) < 0 /* [R0555 / ADR-0085 D10.2] */, "(a) the F lines equal the serial run's");
    finish();

    /* (b) a stopped worker, each wait */
    g_clx_rom = 1;   /* [R0555: the merge is a CLXDAT read's] */
    HX_CHECK(begin(1, DELTA, DELTA_LOCK, -1), "(b) a fresh cores machine (a guest reading CLXDAT); the worker will stop at the current serial");
    atomic_store(&LIMIT, M.bus.den_serial - 1u);
    st = step_until(c_never, 4000000u);
    HX_CHECK(st == AM_ERROR_WORKER_STALLED && stall_ok(AM_CORES_W_MERGE, DELTA), "(b) merge: the first CLXDAT read whose line is unreplayable returns AM_ERROR_WORKER_STALLED, the record names merge"); show_stall("merge");
    finish();
    g_clx_rom = 0;
    /* fq: the worker replays only inside the merge's and the wrap's waits, so the queue fills only inside a step of more than 256 lines
     * (run B's 585): its first full-queue wait has a worker that will not come */
    atomic_store(&MERGE_WRAP_ONLY, 1);
    HX_CHECK(begin(1, DELTA, DELTA_LOCK, -1), "(b)(e) a fresh cores machine; the worker replays only inside merge and wrap waits");
    st = step_until(c_never, 40000000u);
    HX_CHECK(st == AM_ERROR_WORKER_STALLED && stall_ok(AM_CORES_W_FQ, DELTA),
             "(b) fq: inside the 585-line step the open of a record whose slot is unreplayed waits and expires (the step returns the stall)"); show_stall("fq");
    HX_CHECK(M.chipset.den_record_overflow == 1u, "(e) the full-queue stall raised the capacity flag as well, and the step returned AM_ERROR_WORKER_STALLED, not AM_ERROR_CAPACITY");
    finish();
    /* [R0555 / ADR-0085 D3, D9.1: the wrap case is retired with the wait] */
    /* drain-reset, drain-sink, quiesce: one closed record unreplayed between steps */
    {
        static const char *nm[3] = { "drain-reset", "drain-sink", "quiesce" };
        static const unsigned code[3] = { AM_CORES_W_DRAIN_RESET, AM_CORES_W_DRAIN_SINK, AM_CORES_W_QUIESCE };
        int k;
        for (k = 0; k < 3; k++) {
            static am_display_sink_t ds2;
            HX_CHECK(begin(1, DELTA, DELTA_LOCK, -1), "(b) a fresh cores machine for %s", nm[k]);
            st = step_until(c_three_fields, 4000000u);
            atomic_store(&LIMIT, M.bus.den_serial - 1u);
            { uint64_t s0 = M.bus.den_serial; while (st == AM_OK && M.bus.den_serial == s0) st = am_machine_step(&M); }   /* one more close: the merge needs only S-1 */
            if (st != AM_OK) { HX_CHECK(0, "(b) %s: setup step failed (%d)", nm[k], (int)st); finish(); continue; }
            if (k == 0) atomic_store(&LIMIT, M.bus.den_serial - 1u);   /* the reset-only record (den_serial) will be above the limit */
            st = k == 0 ? am_machine_reset(&M) : k == 1 ? (ds2.on_line = hx_on_line, ds2.on_frame = hx_on_frame, ds2.ctx = &COR, am_machine_attach_display_sink(&M, &ds2))
                        : am_machine_cores_stop(&M);
            HX_CHECK(st == AM_ERROR_WORKER_STALLED && stall_ok(code[k], DELTA), "(b) %s: the call returns AM_ERROR_WORKER_STALLED and the record names %s", nm[k], nm[k]); show_stall(nm[k]);
            if (k == 2) HX_CHECK(M.bus.cores->started == 1u && am_machine_shutdown(&M) == AM_ERROR_INVALID_ARGUMENT, "(b) quiesce: the stalled machine stays started and am_machine_shutdown is refused");
            finish();
        }
    }
    /* (c)(d) stopped inside the critical section: the lock word 2 */
    g_clx_rom = 1;   /* [R0555: the lock is taken at a CLXDAT read] */
    HX_CHECK(begin(1, DELTA, DELTA_LOCK, -1), "(c) a fresh cores machine; the lock word set to 2 (the worker's) as if it stopped inside the fold");
    st = step_until(c_three_fields, 4000000u);
    { uint64_t s0 = M.bus.den_serial; while (st == AM_OK && M.bus.den_serial == s0) st = am_machine_step(&M); }
    while (atomic_load_explicit(&M.denise.replayed_serial, memory_order_acquire) < atomic_load_explicit(&M.cores.P.pub, memory_order_acquire)) { BEAT(); sched_yield(); }
    atomic_store(&UNGATED, 1);
    atomic_store(&M.denise.lock, 2u);   /* the next merge's wait is satisfied (everything replayed); its lock is not */
    { uint64_t s0 = M.bus.den_serial; while (st == AM_OK && M.bus.den_serial == s0) st = am_machine_step(&M); }
    HX_CHECK(st == AM_ERROR_WORKER_STALLED && M.bus.stall.name == AM_CORES_W_LOCK && M.bus.stall.holder == 2u && M.bus.stall.lock == 2u,
             "(c) the merge returns the stall with name lock, holder 2"); show_stall("lock");
    HX_CHECK(M.bus.stall.elapsed >= DELTA_LOCK && M.bus.stall.elapsed < DELTA, "(d) the lock wait expired after delta_lock (%llu ticks: at least %u, below delta %u)",
             (unsigned long long)M.bus.stall.elapsed, DELTA_LOCK, DELTA);
    atomic_store(&M.denise.lock, 0u);
    atomic_store(&UNGATED, 0);
    finish();
    g_clx_rom = 0;

    /* (g1) the host clock, a worker sharing its CPU with a busy thread */
    {
        pthread_t b; cpu_set_t s; int ncpu = 0, i, cpu = -1;
        CPU_ZERO(&s); (void)sched_getaffinity(0, sizeof s, &s);
        for (i = 0; i < CPU_SETSIZE; i++) if (CPU_ISSET(i, &s)) { ncpu++; if (ncpu == 2) cpu = i; }
        if (ncpu < 2) { puts("INVALID: fewer than two CPUs"); return 2; }
        atomic_store(&BUSY_STOP, 0);
        pthread_create(&b, NULL, busy, NULL);
        { cpu_set_t one; CPU_ZERO(&one); CPU_SET(cpu, &one); pthread_setaffinity_np(b, sizeof one, &one); }
        atomic_store(&ONLY_IN_WAIT, 1);
        HX_CHECK(begin(0, 50000000u, 5000000u, cpu), "(g1) the CPU-time hook (delta 50 ms, delta_lock 5 ms of worker CPU), the worker on cpu %d with a busy thread", cpu);
        st = AM_OK;
        { uint64_t n = 0; while (M.bus.fields_closed < 12u && st == AM_OK && n < 40000000ull) { COR.step = n; st = am_machine_step(&M); if (st == AM_OK) hx_after_step(&COR); n++; } }
        HX_CHECK(st == AM_OK && M.bus.stall.name == 0u && rx_cores_clock_failed() == 0, "(g1) no FATAL over run B (fqw %llu, mw %llu)", (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.mw);
        HX_CHECK(M.bus.fqw >= 330u, "(g1) at least 330 forced full-queue waits (%llu; merge waits %llu: run B reads no CLXDAT, R0555)", (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.mw);
        HX_CHECK(st == AM_OK && hx_fl_prefix(&SER, &COR) < 0 /* [R0555] */, "(g1) the F lines equal the serial run's");
        finish();
        atomic_store(&BUSY_STOP, 1);
        pthread_join(b, NULL);
    }
    /* (g2) a stub worker that burns its CPU inside a replay */
    {
        struct timespec t0, t1; double ms;
        HX_CHECK(begin(0, 50000000u, 5000000u, -1), "(g2) the CPU-time hook, scaled; the worker will spin inside its next replay");
        st = step_until(c_three_fields, 4000000u);
        atomic_store(&SPIN_FOREVER, 1);
        clock_gettime(CLOCK_MONOTONIC, &t0);
        { uint64_t n = 0; while (st == AM_OK && n < 40000000u) { st = am_machine_step(&M); n++; } }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        ms = (double)(t1.tv_sec - t0.tv_sec) * 1e3 + (double)(t1.tv_nsec - t0.tv_nsec) / 1e6;
        HX_CHECK(st == AM_ERROR_WORKER_STALLED && M.bus.stall.name != 0u && M.bus.stall.elapsed >= 50000000u, "(g2) the named stall (wait=%s) after %llu ns of the worker's CPU time",
                 am_cores_wait_name(M.bus.stall.name), (unsigned long long)M.bus.stall.elapsed);
        HX_CHECK(ms >= 50.0, "(g2) the wall time elapsed is at least the scaled delta (%.1f ms)", ms);
        show_stall("g2");
        finish();
    }
    /* (g3) the classification */
    {
        rx_sample_t s0; memset(&s0, 0, sizeof s0); s0.delta_h = 2000000000ull; s0.w1 = s0.w2 = s0.z1 = s0.z2 = 'R'; s0.wait = AM_CORES_W_FQ;
        rx_sample_t s;
        int ok = 1;
        s = s0; s.had_work = 1; s.a = 0; ok &= vexp(s, RX_V_INVALID, "did not schedule");                                                    /* (g3b) */
        s = s0; s.had_work = 1; s.a = 1000; s.c0 = 5; ok &= vexp(s, RX_V_INVALID, "slow, not stalled");                                       /* (g3c) the middle case */
        s = s0; s.had_work = 0; s.z1 = s.z2 = 'T'; ok &= vexp(s, RX_V_HARNESS_FAIL, "core 0 blocked");                                         /* (g3d) */
        s = s0; s.had_work = 0; s.c0 = s0.delta_h; ok &= vexp(s, RX_V_FAIL, "idle worker");
        s = s0; s.had_work = 0; s.c0 = 10; ok &= vexp(s, RX_V_INVALID, "core 0 was not scheduled");
        s = s0; s.had_work = 1; s.a = s0.delta_h; s.c0 = 1; ok &= vexp(s, RX_V_FAIL, "wait=fq");                                                /* (g3e) */
        s = s0; s.had_work = 1; s.a = s0.delta_h; s.c0 = 0; ok &= vexp(s, RX_V_INVALID, "core 0 was not scheduled");
        s = s0; s.had_work = 1; s.w1 = s.w2 = 'S'; s.a = s0.delta_h; ok &= vexp(s, RX_V_HARNESS_FAIL, "worker blocked by harness code");       /* rule (2) */
        s = s0; s.had_work = 1; s.a = 0; s.quiet = 1; s.prior_invalid = 1; ok &= vexp(s, RX_V_HARNESS_FAIL, "second INVALID on a quiet host"); /* (g3f) */
        s = s0; s.had_work = 1; s.a = 0; s.quiet = 0; s.prior_invalid = 2; ok &= vexp(s, RX_V_INVALID_FINAL, "never a pass");
        s = s0; s.had_work = 1; s.a = 0; s.quiet = 0; s.prior_invalid = 1; ok &= vexp(s, RX_V_INVALID, NULL);
        s = s0; s.clock_failed = 1; ok &= vexp(s, RX_V_FAIL, "host-clock-read");                                                               /* (g3g) the rule */
        s = s0; s.w2 = 0; ok &= vexp(s, RX_V_FAIL, "watchdog-state");                                                                          /* (g3h) */
        HX_CHECK(ok, "(g3b)-(g3h) rx_classify over 13 injected samples: the middle case INVALID, an idle worker classified on core 0, blocked by harness code a harness FAIL, repeats bounded, a failed clock read and an unreadable state named FAILs");
    }
    /* (g3a) live: the worker has work and harness code blocks it; the watchdog (2 s) classifies it - in a child, which the watchdog ends */
    {
        int pfd[2]; pid_t pid; int status = 0; char buf[4096]; ssize_t nr; size_t got = 0;
        if (pipe(pfd) != 0) return 2;
        fflush(stdout);
        pid = fork();
        if (pid == 0) {
            rx_cores_cfg_t cfg;
            dup2(pfd[1], 2); close(pfd[0]);
            rom_run_b(ROM); hx_rec_init(&COR, 0);
            if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, &COR, &LOG)) _exit(9);
            rx_cores_cfg_default(&cfg); cfg.delay_mode = RX_DELAY_HOOK; cfg.pre_replay = pre_replay; cfg.deadline = RX_DEADLINE_NONE; cfg.watchdog_s = 2u;
            atomic_store(&BLOCK_HARD, 1);
            if (rx_cores_start(&M, &cfg, NULL) != 0) _exit(9);
            for (;;) (void)am_machine_step(&M);
        }
        close(pfd[1]);
        while ((nr = read(pfd[0], buf + got, sizeof buf - 1u - got)) > 0) got += (size_t)nr;
        buf[got] = 0; close(pfd[0]);
        waitpid(pid, &status, 0);
        HX_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 3 && strstr(buf, "HARNESS-FAIL") && strstr(buf, "worker blocked by harness code") && !strstr(buf, "INVALID"),
                 "(g3a) live: a worker with work blocked by harness code ends in a harness FAIL named 'worker blocked by harness code', never INVALID (exit %d)", WIFEXITED(status) ? WEXITSTATUS(status) : -1);
        if (got) printf("    child: %s", buf);
    }
    /* (g3g) live: a failed clock read */
    {
        uint64_t before, after;
        HX_CHECK(begin(0, 50000000u, 5000000u, -1), "(g3g) the CPU-time hook");
        st = step_until(c_three_fields, 4000000u);
        before = rx_cores_test_now();
        rx_cores_test_break_clock();
        after = rx_cores_test_now();
        HX_CHECK(rx_cores_clock_failed() == 1 && after == before && before > 0u, "(g3g) an invalid clock id: the read fails, the hook returns the last good reading (%llu), the sticky flag is set (the run cannot pass)",
                 (unsigned long long)after);
        finish();
    }
    return hx_finish("T-STALL");
}
