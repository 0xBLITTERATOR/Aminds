/*
 * rx_cores.c - R0541's host cores schedule (rx_cores.h; specs/denise_core1_host.md 2.6 and section 3; ADR-0080 D10.6, D11 (6), D12.3,
 * RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."). Linked by refexport_cores and by R0541's cores tests,
 * always with -Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only (C-D). Host code: pthreads, the scheduler, the CPU-time
 * clocks and /proc live here and never in src/machine (CS5).
 */
#define _GNU_SOURCE
#include "rx_cores.h"
#include "aminds/am_cores.h"
#include "aminds/am_present.h"
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>

#ifndef AM_CORES
#error "rx_cores.c is the cores schedule's harness: it is built only against a cores library (AM_CORES, a PUBLIC definition)"
#endif

#define RX_DELTA_H      1000000000ull    /* D10.6 (b): Delta_h = 1 s of the worker's CPU time, in ns */
#define RX_DELTA_LOCK_H  100000000ull    /* D10.6 (b): Delta_lock_h = 100 ms */

static struct {
    am_machine_t *m;
    am_cores_t *c;
    rx_cores_cfg_t cfg;
    pthread_t th, wd;
    int running, wd_running;
    _Atomic int stop, wd_stop, go;
    _Atomic int wtid;
    pid_t c0tid;
    clockid_t wclk, c0clk;
    int wclk_ok, c0clk_ok;
    _Atomic uint64_t rcm, replays, delays, delay_max, grants, used, done, last_good, ticks;
    _Atomic int clock_fail;
    int clock_errno;
    int wcpu, c0cpu;
    uint64_t rng;                         /* the worker thread's alone */
    int seed_set;
    uint64_t seed_cli;
    int have_orig;
    cpu_set_t orig;                       /* the process's CPUs at the first start: core 0's pin is undone at the stop */
} g_rx;
static _Thread_local int rx_i_am_worker;

void rx_cores_cfg_default(rx_cores_cfg_t *cfg)
{
    memset(cfg, 0, sizeof *cfg);
    cfg->delay_mode = RX_DELAY_NONE; cfg->deadline = RX_DEADLINE_CPU; cfg->pin = 1; cfg->worker_cpu = -1; cfg->watchdog_s = 60u;
}
void rx_cores_set_delay_seed(uint64_t seed) { g_rx.seed_set = 1; g_rx.seed_cli = seed; }
uint64_t rx_cores_rcm_ns(void) { return atomic_load(&g_rx.rcm); }
uint64_t rx_cores_replays(void) { return atomic_load(&g_rx.replays); }
uint64_t rx_cores_delays(void) { return atomic_load(&g_rx.delays); }
uint64_t rx_cores_delay_max_ns(void) { return atomic_load(&g_rx.delay_max); }
int rx_cores_clock_failed(void) { return atomic_load(&g_rx.clock_fail); }
void rx_cores_grant(uint64_t n) { atomic_fetch_add(&g_rx.grants, n); }
int rx_cores_worker_cpu(void) { return g_rx.wcpu; }
int rx_cores_core0_cpu(void) { return g_rx.c0cpu; }
const char *rx_cores_lib_line(void)
{
#ifdef R0541_LIB_FLAGS
    return R0541_LIB_FLAGS;
#else
    return "(library flags not recorded)";
#endif
}

/* ------------------------------------------------------------------ clocks */
static uint64_t rx_ns(clockid_t k, int *err)
{
    struct timespec ts;
    if (clock_gettime(k, &ts) != 0) { *err = errno; return 0; }
    *err = 0;
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
/* D10.6 (a), rule (8): the worker thread's own CPU-time clock; a failed read returns the last good reading and sets a sticky flag */
static uint64_t rx_now_cpu(void *ctx)
{
    int err; uint64_t v;
    (void)ctx;
    v = rx_ns(g_rx.wclk, &err);
    if (err != 0) {
        if (!atomic_exchange(&g_rx.clock_fail, 1)) g_rx.clock_errno = err;
        return atomic_load(&g_rx.last_good);
    }
    atomic_store(&g_rx.last_good, v);
    return v;
}
void rx_cores_test_break_clock(void) { g_rx.wclk = (clockid_t)0x7FFFFFF0; }
uint64_t rx_cores_test_now(void) { return rx_now_cpu(NULL); }

/* the held worker's clock: every poll of a wait in progress is one tick and one grant (core 0 calls it only from a wait; the closing
 * read after a wait, with wait_active already 0, grants nothing, so the worker replays nothing core 0 is not waiting for) */
static uint64_t rx_now_grant(void *ctx)
{
    (void)ctx;
    if (g_rx.m->bus.wait_active != AM_CORES_W_NONE && atomic_load(&g_rx.grants) <= atomic_load(&g_rx.done)) {
        atomic_fetch_add(&g_rx.grants, 1u);   /* at most one grant outstanding, until its replay is DONE: polls faster than a replay bank nothing */
    }
    return atomic_fetch_add(&g_rx.ticks, 1u) + 1u;
}

/* ------------------------------------------------------------------ the delay generator and the wraps (C-D) */
static uint64_t rx_rand(void) { uint64_t x = g_rx.rng; x ^= x << 13; x ^= x >> 7; x ^= x << 17; g_rx.rng = x; return x; }
static void rx_sleep_ns(uint64_t ns) { struct timespec ts; ts.tv_sec = (time_t)(ns / 1000000000ull); ts.tv_nsec = (long)(ns % 1000000000ull); while (nanosleep(&ts, &ts) != 0 && errno == EINTR) { } }
static void rx_delay(uint64_t ns)
{
    atomic_fetch_add(&g_rx.delays, 1u);
    if (ns > atomic_load(&g_rx.delay_max)) atomic_store(&g_rx.delay_max, ns);
    rx_sleep_ns(ns);
}
static void rx_pre_replay(void)
{
    switch (g_rx.cfg.delay_mode) {
    case RX_DELAY_ORACLE:   /* D10.6 (c), N-5: probability 1/1024, uniform in (0, 10 ms], each at most 10 ms (asserted) */
        if ((rx_rand() & 1023u) == 0u) {
            uint64_t ns = 1u + rx_rand() % 10000000ull;
            if (ns > 10000000ull) { fprintf(stderr, "rx_cores: an Oracle delay above 10 ms (%llu ns)\n", (unsigned long long)ns); abort(); }
            rx_delay(ns);
        }
        break;
    case RX_DELAY_LIVE: {   /* SPEC 3.8, N-5, as tuned at Gate 3 (the spec allows it; printed at the start): none with probability 15/16 + 1/32 - 1/16384;
                             * short uniform 1-100 us with 1/32; long uniform 1-200 ms with 1/16384 (the spec's 1/4096 added about 12 s to each
                             * 1,500-field run; 1/16384 adds about 3 s and keeps some 28 long delays, about half of them above the board's 100 ms) */
        uint64_t u = rx_rand() % 16384u;
        if (u == 0u) rx_delay(1000000ull + rx_rand() % 199000001ull);
        else if (u <= 512u) rx_delay(1000ull + rx_rand() % 99001ull);
        break;
    }
    case RX_DELAY_LOCKSTEP:  /* a replay only on a grant: the worker is the slower side by construction */
        while (atomic_load(&g_rx.used) >= atomic_load(&g_rx.grants) && !atomic_load(&g_rx.stop)) sched_yield();
        atomic_fetch_add(&g_rx.used, 1u);
        break;
    case RX_DELAY_HOOK:
        if (g_rx.cfg.pre_replay) g_rx.cfg.pre_replay(g_rx.cfg.pre_ctx);
        break;
    default:
        break;
    }
}
static void rx_rcm(uint64_t t0, uint64_t t1)
{
    if (g_rx.cfg.delay_mode == RX_DELAY_LOCKSTEP) atomic_fetch_add(&g_rx.done, 1u);
    uint64_t d = t1 - t0, cur = atomic_load(&g_rx.rcm);
    while (d > cur && !atomic_compare_exchange_weak(&g_rx.rcm, &cur, d)) { }
    atomic_fetch_add(&g_rx.replays, 1u);
}
am_status_t __real_am_denise_replay(am_denise_t *den, const am_den_record_t *rec);
void __real_am_denise_process_reset_only(am_denise_t *den, const am_den_record_t *rec);
am_status_t __wrap_am_denise_replay(am_denise_t *den, const am_den_record_t *rec);
void __wrap_am_denise_process_reset_only(am_denise_t *den, const am_den_record_t *rec);
am_status_t __wrap_am_denise_replay(am_denise_t *den, const am_den_record_t *rec)
{
    int e; uint64_t t0, t1; am_status_t st;
    if (!rx_i_am_worker) return __real_am_denise_replay(den, rec);
    rx_pre_replay();
    t0 = rx_ns(CLOCK_THREAD_CPUTIME_ID, &e);
    st = __real_am_denise_replay(den, rec);
    t1 = rx_ns(CLOCK_THREAD_CPUTIME_ID, &e);
    rx_rcm(t0, t1);
    return st;
}
void __wrap_am_denise_process_reset_only(am_denise_t *den, const am_den_record_t *rec)
{
    int e; uint64_t t0, t1;
    if (!rx_i_am_worker) { __real_am_denise_process_reset_only(den, rec); return; }
    rx_pre_replay();
    t0 = rx_ns(CLOCK_THREAD_CPUTIME_ID, &e);
    __real_am_denise_process_reset_only(den, rec);
    t1 = rx_ns(CLOCK_THREAD_CPUTIME_ID, &e);
    rx_rcm(t0, t1);
}

/* ------------------------------------------------------------------ the worker: the R0536 monitor protocol (D12.1, D12.3) */
/* The monitored address is passed in and asserted to be the word core 0 stores when it publishes (D12.4: mutant 7's structural kill). */
static void rx_wait_pub(const _Atomic uint64_t *mon, uint64_t replayed)
{
    if ((const void *)mon != (const void *)&g_rx.c->P.pub) {
        fprintf(stderr, "rx_cores: the worker's monitored address %p is not &cores->P.pub %p (D12.4)\n", (const void *)mon, (const void *)&g_rx.c->P.pub);
        abort();
    }
#if defined(__aarch64__)
    {
        uint64_t v;
        __asm__ volatile("ldaxr %0, [%1]" : "=r"(v) : "r"(mon) : "memory");   /* arm the monitor on pub's granule */
        if (v == replayed) __asm__ volatile("wfe" ::: "memory");             /* a store to pub after the ldaxr clears it: the wake */
    }
#else
    if (atomic_load_explicit(mon, memory_order_acquire) == replayed) sched_yield();
#endif
}
static void rx_pin_self(int cpu)
{
    cpu_set_t s;
    CPU_ZERO(&s); CPU_SET(cpu, &s);
    (void)pthread_setaffinity_np(pthread_self(), sizeof s, &s);
}
static void *rx_worker(void *arg)
{
    am_cores_t *c = (am_cores_t *)arg;
    rx_i_am_worker = 1;
    if (g_rx.cfg.pin) rx_pin_self(g_rx.wcpu);
    g_rx.rng = g_rx.cfg.seed ? g_rx.cfg.seed : 0x9E3779B97F4A7C15ull;
    atomic_store(&g_rx.wtid, (int)syscall(SYS_gettid));
    while (!atomic_load(&g_rx.go) && !atomic_load(&g_rx.stop)) sched_yield();
    while (!atomic_load(&g_rx.stop)) {
        uint64_t r = atomic_load_explicit(&c->den->replayed_serial, memory_order_acquire);
        if (atomic_load_explicit(&c->P.pub, memory_order_acquire) <= r) { rx_wait_pub(&c->P.pub, r); continue; }
        (void)am_cores_worker_run(c);
    }
    return NULL;
}

/* ------------------------------------------------------------------ the watchdog (D10.6 (d)) */
static char rx_state_of(int tid)
{
    char p[64], b[512]; FILE *f; size_t n; char *q;
    snprintf(p, sizeof p, "/proc/self/task/%d/stat", tid);
    f = fopen(p, "r");
    if (!f) return 0;
    n = fread(b, 1, sizeof b - 1u, f); fclose(f);
    b[n] = 0;
    q = strrchr(b, ')');
    if (!q || q[1] != ' ' || !q[2]) return 0;
    return q[2];
}
int rx_classify(const rx_sample_t *s, char *why, size_t why_n)
{
    int v; const char *w;
    int wb = (s->w1 == 'S' || s->w1 == 'D' || s->w1 == 'T' || s->w1 == 't' || s->w1 == 'Z') && (s->w2 == 'S' || s->w2 == 'D' || s->w2 == 'T' || s->w2 == 't' || s->w2 == 'Z');
    int zb = (s->z1 == 'S' || s->z1 == 'D' || s->z1 == 'T' || s->z1 == 't' || s->z1 == 'Z') && (s->z2 == 'S' || s->z2 == 'D' || s->z2 == 'T' || s->z2 == 't' || s->z2 == 'Z');
    if (s->clock_failed) { snprintf(why, why_n, "host-clock-read"); return RX_V_FAIL; }                                       /* (8) */
    if (!s->w1 || !s->w2 || !s->z1 || !s->z2) { snprintf(why, why_n, "watchdog-state"); return RX_V_FAIL; }                    /* (6) */
    if (!s->had_work) {                                                                                                       /* (1) */
        if (zb) { snprintf(why, why_n, "core 0 blocked by harness code"); return RX_V_HARNESS_FAIL; }
        if (s->c0 >= s->delta_h) { snprintf(why, why_n, "core 0's active wait %s with an idle worker (P1)", am_cores_wait_name(s->wait)); return RX_V_FAIL; }
        v = RX_V_INVALID; w = "core 0 was not scheduled";
    } else if (wb) {                                                                                                          /* (2) */
        snprintf(why, why_n, "worker blocked by harness code"); return RX_V_HARNESS_FAIL;
    } else if (s->a >= s->delta_h) {                                                                                          /* (3) */
        if (s->c0 > 0u) { snprintf(why, why_n, "wait=%s: the worker had work, ran and made no progress", am_cores_wait_name(s->wait)); return RX_V_FAIL; }
        if (zb) { snprintf(why, why_n, "core 0 blocked by harness code"); return RX_V_HARNESS_FAIL; }
        v = RX_V_INVALID; w = "core 0 was not scheduled";
    } else if (s->a > 0u) { v = RX_V_INVALID; w = "the worker was given less than Delta_h of CPU (slow, not stalled)"; }   /* (4) */
    else { v = RX_V_INVALID; w = "the host did not schedule the worker"; }                                                      /* (5) */
    if (s->prior_invalid >= 1u && s->quiet) { snprintf(why, why_n, "a second INVALID on a quiet host: %s", w); return RX_V_HARNESS_FAIL; }   /* (7) */
    if (s->prior_invalid >= 2u) { snprintf(why, why_n, "a third INVALID on a host that is not quiet (%s): the result is INVALID, never a pass", w); return RX_V_INVALID_FINAL; }
    snprintf(why, why_n, "%s", w);
    return v;
}
static int rx_quiet(void)
{
    double l = 99.0; FILE *f = fopen("/proc/loadavg", "r");
    if (f) { if (fscanf(f, "%lf", &l) != 1) l = 99.0; fclose(f); }
    return l < (double)sysconf(_SC_NPROCESSORS_ONLN) / 2.0;
}
static void *rx_watchdog(void *arg)
{
    am_machine_t *m = (am_machine_t *)arg;
    uint64_t lr = UINT64_MAX, lp = UINT64_MAX, lf = UINT64_MAX, a0 = 0, c00 = 0;
    unsigned still = 0;
    while (!atomic_load(&g_rx.wd_stop)) {
        uint64_t r = atomic_load_explicit(&m->denise.replayed_serial, memory_order_acquire);
        uint64_t p = atomic_load_explicit(&m->cores.P.pub, memory_order_acquire);
        uint64_t f = __atomic_load_n(&m->bus.fields_closed, __ATOMIC_RELAXED);
        int e1, e2;
        uint64_t wn = rx_ns(g_rx.wclk, &e1), cn = rx_ns(g_rx.c0clk, &e2);
        if (e1 || e2) { if (!atomic_exchange(&g_rx.clock_fail, 1)) g_rx.clock_errno = e1 ? e1 : e2; }
        if (atomic_load(&g_rx.clock_fail)) fprintf(stderr, "rx_cores: FAIL host-clock-read (errno %d): the run cannot pass\n", g_rx.clock_errno);
        if (r != lr || p != lp || f != lf) { lr = r; lp = p; lf = f; a0 = wn; c00 = cn; still = 0; }
        else if (++still >= g_rx.cfg.watchdog_s) {
            rx_sample_t s; char why[256]; int v;
            memset(&s, 0, sizeof s);
            s.had_work = r < p; s.a = wn - a0; s.c0 = cn - c00; s.delta_h = RX_DELTA_H;
            s.w1 = rx_state_of(atomic_load(&g_rx.wtid)); s.z1 = rx_state_of(g_rx.c0tid);
            sleep(1);
            s.w2 = rx_state_of(atomic_load(&g_rx.wtid)); s.z2 = rx_state_of(g_rx.c0tid);
            s.quiet = rx_quiet(); s.clock_failed = atomic_load(&g_rx.clock_fail);
            s.wait = __atomic_load_n(&m->bus.wait_active, __ATOMIC_RELAXED);
            v = rx_classify(&s, why, sizeof why);
            fprintf(stderr, "rx_cores: WATCHDOG %s after %u s without progress (replayed=%llu pub=%llu fields=%llu a=%llu ns c0=%llu ns states %c%c/%c%c quiet=%d): %s\n",
                    v == RX_V_FAIL ? "FAIL" : v == RX_V_HARNESS_FAIL ? "HARNESS-FAIL" : "INVALID", still, (unsigned long long)r, (unsigned long long)p,
                    (unsigned long long)f, (unsigned long long)s.a, (unsigned long long)s.c0, s.w1 ? s.w1 : '?', s.w2 ? s.w2 : '?', s.z1 ? s.z1 : '?', s.z2 ? s.z2 : '?', s.quiet, why);
            fflush(stderr);
            _exit(v == RX_V_INVALID || v == RX_V_INVALID_FINAL ? 4 : 3);
        }
        sleep(1);
    }
    return NULL;
}

/* ------------------------------------------------------------------ start and stop */
int rx_cores_start(am_machine_t *m, const rx_cores_cfg_t *cfg, FILE *log)
{
    am_cores_clock_t clk;
    cpu_set_t s;
    int ncpu, cpus[CPU_SETSIZE], k, i;
    am_status_t st;
    if (g_rx.running) return 1;
    g_rx.wclk_ok = 0; g_rx.c0clk_ok = 0; g_rx.wd_running = 0; g_rx.clock_errno = 0;
    g_rx.cfg = *cfg;
    atomic_store(&g_rx.stop, 0); atomic_store(&g_rx.go, 0); atomic_store(&g_rx.rcm, 0); atomic_store(&g_rx.replays, 0);
    atomic_store(&g_rx.delays, 0); atomic_store(&g_rx.delay_max, 0); atomic_store(&g_rx.grants, 0); atomic_store(&g_rx.used, 0); atomic_store(&g_rx.done, 0);
    atomic_store(&g_rx.clock_fail, 0); atomic_store(&g_rx.ticks, 0); atomic_store(&g_rx.wtid, 0);
    g_rx.m = m; g_rx.c = &m->cores;
    g_rx.c0tid = (pid_t)syscall(SYS_gettid);
    if (!g_rx.have_orig) { CPU_ZERO(&g_rx.orig); if (sched_getaffinity(0, sizeof g_rx.orig, &g_rx.orig) != 0) return 1; g_rx.have_orig = 1; }
    s = g_rx.orig;
    for (i = 0, ncpu = 0; i < CPU_SETSIZE; i++) if (CPU_ISSET(i, &s)) cpus[ncpu++] = i;
    if (cfg->pin) {
        if (ncpu < 2) { if (log) fprintf(log, "rx_cores: INVALID - %d CPU(s) available, two distinct CPUs are required (SPEC 3)\n", ncpu); return 2; }
        g_rx.c0cpu = cpus[0];
        g_rx.wcpu = cfg->worker_cpu >= 0 ? cfg->worker_cpu : cpus[1];
        rx_pin_self(g_rx.c0cpu);
    } else { g_rx.c0cpu = -1; g_rx.wcpu = -1; }
    if (pthread_getcpuclockid(pthread_self(), &g_rx.c0clk) == 0) g_rx.c0clk_ok = 1;
    memset(&clk, 0, sizeof clk);
    if (cfg->delay_mode == RX_DELAY_LOCKSTEP) { clk.now = rx_now_grant; clk.delta = 0; clk.delta_lock = 0; }
    else if (cfg->deadline == RX_DEADLINE_CPU) { clk.now = rx_now_cpu; clk.delta = cfg->delta ? cfg->delta : RX_DELTA_H; clk.delta_lock = cfg->delta_lock ? cfg->delta_lock : RX_DELTA_LOCK_H; }
    else if (cfg->deadline == RX_DEADLINE_CUSTOM) clk = cfg->custom;
    if (pthread_create(&g_rx.th, NULL, rx_worker, &m->cores) != 0) return 1;
    g_rx.running = 1;
    if (pthread_getcpuclockid(g_rx.th, &g_rx.wclk) == 0) g_rx.wclk_ok = 1;
    if (cfg->deadline == RX_DEADLINE_CPU && !g_rx.wclk_ok) { clk.now = NULL; if (log) fprintf(log, "rx_cores: the host offers no per-thread CPU clock: the deadline is DISABLED, the watchdog is the only bound\n"); }
    for (k = 0; k < 2000 && atomic_load(&g_rx.wtid) == 0; k++) { struct timespec ts = { 0, 1000000 }; nanosleep(&ts, NULL); }
    st = am_machine_cores_start(m, &clk);
    if (st != AM_OK) { if (log) fprintf(log, "rx_cores: am_machine_cores_start refused (%d)\n", (int)st); atomic_store(&g_rx.stop, 1); pthread_join(g_rx.th, NULL); g_rx.running = 0; return 1; }
    atomic_store(&g_rx.go, 1);
    if (log && cfg->delay_mode == RX_DELAY_ORACLE) fprintf(log, "rx_cores: delays (D10.6 (c)): probability 1/1024 a replay, uniform in (0, 10 ms], each at most 10 ms (asserted)\n");
    if (log && cfg->delay_mode == RX_DELAY_LIVE) fprintf(log, "rx_cores: delays (T-LIVE-1): short uniform 1-100 us with probability 1/32, long uniform 1-200 ms with 1/16384, none otherwise\n");
    if (log) fprintf(log, "rx_cores: library %s; core 0 cpu %d, worker cpu %d (tid %d); delay mode %d seed %llu; deadline %s delta %llu delta_lock %llu; watchdog %u s\n",
                     rx_cores_lib_line(), g_rx.c0cpu, g_rx.wcpu, atomic_load(&g_rx.wtid), cfg->delay_mode, (unsigned long long)cfg->seed,
                     clk.now == NULL ? "none" : cfg->delay_mode == RX_DELAY_LOCKSTEP ? "grant-clock(never)" : cfg->deadline == RX_DEADLINE_CPU ? "worker-cpu-clock" : "custom",
                     (unsigned long long)clk.delta, (unsigned long long)clk.delta_lock, cfg->watchdog_s);
    if (cfg->watchdog_s) {
        atomic_store(&g_rx.wd_stop, 0);
        if (pthread_create(&g_rx.wd, NULL, rx_watchdog, m) == 0) g_rx.wd_running = 1;
    }
    return 0;
}
int rx_cores_start_default(am_machine_t *m, FILE *log)
{
    rx_cores_cfg_t cfg;
    rx_cores_cfg_default(&cfg);
    if (g_rx.seed_set) { cfg.delay_mode = RX_DELAY_ORACLE; cfg.seed = g_rx.seed_cli; }
    return rx_cores_start(m, &cfg, log);
}
void rx_cores_stop(FILE *log)
{
    if (!g_rx.running) return;
    atomic_store(&g_rx.stop, 1);
#if defined(__aarch64__)
    __asm__ volatile("sev" ::: "memory");    /* wake a worker in wfe; the event stream would within 100 us anyway */
#endif
    pthread_join(g_rx.th, NULL);
    g_rx.running = 0;
    if (g_rx.wd_running) { atomic_store(&g_rx.wd_stop, 1); pthread_join(g_rx.wd, NULL); g_rx.wd_running = 0; }
    if (g_rx.cfg.pin && g_rx.have_orig) (void)pthread_setaffinity_np(pthread_self(), sizeof g_rx.orig, &g_rx.orig);   /* core 0's pin undone */
    if (log) fprintf(log, "rx_cores: stopped; replays %llu, rcm %llu ns (the worker's largest per-replay CPU time; the reading rule: above 100000 ns is a finding), "
                     "delays %llu (max %llu ns), clock-read failures %d\n",
                     (unsigned long long)atomic_load(&g_rx.replays), (unsigned long long)atomic_load(&g_rx.rcm), (unsigned long long)atomic_load(&g_rx.delays),
                     (unsigned long long)atomic_load(&g_rx.delay_max), atomic_load(&g_rx.clock_fail));
    if (log && atomic_load(&g_rx.clock_fail)) fprintf(log, "rx_cores: FAIL host-clock-read (errno %d): the run cannot pass\n", g_rx.clock_errno);
}
