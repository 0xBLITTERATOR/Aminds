/*
 * test_cores_teardown.c - R0541 T-TEARDOWN, the quiesce and the shutdown refusal (specs/denise_core1_host.md 3.11; ADR-0080 D8.4 site 9,
 * N-6, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutant 25). Linked with aminds_machine_cores and
 * tools/refexport/rx_cores.c; also built with -fsanitize=thread against the ThreadSanitizer cores library (test_cores_teardown_tsan).
 *   (a) on a cores machine running with records in flight, am_machine_shutdown returns AM_ERROR_INVALID_ARGUMENT and the machine is
 *       unchanged (initialized still set; it steps on);
 *   (b) am_machine_cores_stop waits for replayed_serial >= pub (counted as quiesce), clears started and den_cores and returns AM_OK; from
 *       inside a sink callback it returns AM_ERROR_INVALID_ARGUMENT; with the worker stopped it returns AM_ERROR_WORKER_STALLED with the
 *       record named quiesce and the machine stays started, am_machine_shutdown stays refused; after a successful stop a step returns
 *       AM_ERROR_INVALID_ARGUMENT and am_machine_present_window is still refused;
 *   (c) after the stop the whole am_machine_t is copied (memcpy), am_machine_shutdown (now AM_OK) and am_machine_init run on it and a new
 *       schedule runs; the worker thread, joined after the stop, never touched Denise after the stop returned (a sentinel written into
 *       Denise's private image after the stop is unchanged after the join); under ThreadSanitizer no race is reported.
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include <sched.h>

static am_machine_t M, COPY;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t R;
static _Atomic uint64_t TICKS, LIMIT;
static _Atomic int RELEASE;
/* the injected clock gated by the worker's heartbeat (as T-STALL's): time flows only while the worker's hook runs */
static _Atomic uint64_t HB, HB_SEEN;
static uint64_t inj_now(void *ctx)
{
    uint64_t h = atomic_load(&HB);
    (void)ctx;
    if (h != atomic_load(&HB_SEEN)) { atomic_store(&HB_SEEN, h); return atomic_fetch_add(&TICKS, 1u) + 1u; }
    return atomic_load(&TICKS);
}
static void pre_replay(void *ctx)
{
    uint64_t next = atomic_load_explicit(&M.denise.replayed_serial, memory_order_acquire) + 1u;
    (void)ctx;
    atomic_fetch_add(&HB, 1u);
    while (next > atomic_load(&LIMIT) && !atomic_load(&RELEASE)) { atomic_fetch_add(&HB, 1u); sched_yield(); }
}
static int g_cb_stop = -1;
static void cb_line(void *ctx, const am_display_line_t *l) { hx_on_line(ctx, l); if (g_cb_stop < 0) g_cb_stop = (int)am_machine_cores_stop(&M); }

static int begin(void)
{
    rx_cores_cfg_t cfg;
    rom_run_b(ROM); hx_rec_init(&R, 0);
    atomic_store(&LIMIT, UINT64_MAX); atomic_store(&RELEASE, 0); atomic_store(&TICKS, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, &R, &LOG)) return 0;
    rx_cores_cfg_default(&cfg);
    cfg.delay_mode = RX_DELAY_HOOK; cfg.pre_replay = pre_replay; cfg.watchdog_s = 0;
    cfg.deadline = RX_DEADLINE_CUSTOM; cfg.custom.now = inj_now; cfg.custom.delta = 5000u; cfg.custom.delta_lock = 500u;
    return hx_cores_begin(&M, &cfg);
}
static am_status_t steps(uint64_t n) { am_status_t st = AM_OK; uint64_t i; for (i = 0; i < n && st == AM_OK; i++) { R.step = i; st = am_machine_step(&M); if (st == AM_OK) hx_after_step(&R); } return st; }

int main(void)
{
    am_status_t st;
    printf("=== R0541 T-TEARDOWN: the quiesce and the shutdown refusal (library: %s) ===\n", R0541_LIB_FLAGS);
    /* (a), (b) the refusal, the quiesce, the step after the stop */
    HX_CHECK(begin() && steps(30000u) == AM_OK, "a cores machine ran 30,000 steps of run B");
    atomic_store(&LIMIT, atomic_load(&M.denise.replayed_serial));   /* hold the worker: records stay in flight */
    st = steps(3000u);
    HX_CHECK(st == AM_OK || st == AM_ERROR_WORKER_STALLED, "the worker held (step status %d)", (int)st);
    memset(&M.bus.stall, 0, sizeof M.bus.stall);
    {
        uint64_t inflight = atomic_load(&M.cores.P.pub) - atomic_load(&M.denise.replayed_serial);
        HX_CHECK(inflight > 0u && am_machine_shutdown(&M) == AM_ERROR_INVALID_ARGUMENT && M.initialized == 1,
                 "(a) with %llu records in flight am_machine_shutdown is refused and the machine is unchanged (initialized still set)", (unsigned long long)inflight);
    }
    st = am_machine_cores_stop(&M);
    HX_CHECK(st == AM_ERROR_WORKER_STALLED && M.bus.stall.name == AM_CORES_W_QUIESCE && M.bus.cores->started == 1u,
             "(b) with the worker stopped am_machine_cores_stop returns AM_ERROR_WORKER_STALLED, the record names quiesce, the machine stays started");
    HX_CHECK(am_machine_shutdown(&M) == AM_ERROR_INVALID_ARGUMENT, "(b) after the stall am_machine_shutdown stays refused");
    memset(&M.bus.stall, 0, sizeof M.bus.stall);
    atomic_store(&RELEASE, 1);
    {   /* (b) from inside a sink callback: refused (draining) */
        static am_display_sink_t cbs; uint64_t s0 = M.bus.den_serial;
        cbs.on_line = cb_line; cbs.on_frame = hx_on_frame; cbs.ctx = &R;
        (void)am_machine_attach_display_sink(&M, &cbs);
        while (M.bus.den_serial < s0 + 3u && am_machine_step(&M) == AM_OK) { }
        HX_CHECK(g_cb_stop == (int)AM_ERROR_INVALID_ARGUMENT && M.bus.cores->started == 1u, "(b) am_machine_cores_stop from inside a sink callback returns AM_ERROR_INVALID_ARGUMENT");
    }
    {
        uint64_t q0 = M.bus.wait_n[AM_CORES_W_QUIESCE];
        st = am_machine_cores_stop(&M);
        HX_CHECK(st == AM_OK && M.bus.wait_n[AM_CORES_W_QUIESCE] == q0 + 1u && M.bus.cores->started == 0u && M.bus.den_cores == 0u &&
                 atomic_load(&M.denise.replayed_serial) >= atomic_load(&M.cores.P.pub),
                 "(b) the stop waited for replayed_serial >= pub (one quiesce counted), cleared started and den_cores, returned AM_OK");
    }
    HX_CHECK(am_machine_step(&M) == AM_ERROR_INVALID_ARGUMENT, "(b) a step after the stop is refused (N-6)");
    HX_CHECK(am_machine_present_window(&M, 40u, 21u, 0u, 912u) == AM_ERROR_INVALID_ARGUMENT, "(b) am_machine_present_window is still refused after the stop");
    /* (c) the sentinel, the join, the copy, shutdown and init, a new schedule */
    {
        uint64_t sentinel = 0x5E17E1D5E17E1D00ull, nsentinel = ~0x5E17E1D5E17E1D00ull, s0 = 0u, s5 = 0u, h0, h1;
        /* R0551 / ADR-0037 A1 (D7-A1): den_hist[6] is replaced in place by den_dl (the same 48 bytes at the same offset), so the two
         * sentinels go into den_dl's first and last eight bytes - where den_hist[0] and den_hist[5] stood - by memcpy */
        memcpy((unsigned char *)&M.denise.den_dl, &sentinel, 8u); memcpy((unsigned char *)&M.denise.den_dl + 40u, &nsentinel, 8u);
        h0 = hx_fnvb(HX_FNV, &M.denise, offsetof(am_denise_t, replayed_serial));
        rx_cores_stop(stdout);   /* the worker joined after the stop */
        h1 = hx_fnvb(HX_FNV, &M.denise, offsetof(am_denise_t, replayed_serial));
        memcpy(&s0, (unsigned char *)&M.denise.den_dl, 8u); memcpy(&s5, (unsigned char *)&M.denise.den_dl + 40u, 8u);
        HX_CHECK(h0 == h1 && s0 == sentinel && s5 == nsentinel,
                 "(c) the worker, joined after the stop, never touched Denise's private image after the stop returned (the sentinel and the image's hash unchanged)");
        memcpy(&COPY, &M, sizeof M);
        HX_CHECK(memcmp(&COPY.denise, &M.denise, offsetof(am_denise_t, replayed_serial)) == 0, "(c) the whole am_machine_t copied after the stop (%zu bytes)", sizeof M);
        HX_CHECK(am_machine_shutdown(&M) == AM_OK && M.initialized == 0, "(c) am_machine_shutdown after the stop returns AM_OK");
        HX_CHECK(begin() && steps(20000u) == AM_OK && hx_cores_end(&M), "(c) am_machine_init again (hx_boot) and a new cores schedule ran 20,000 steps and stopped");
    }
    return hx_finish("T-TEARDOWN");
}
