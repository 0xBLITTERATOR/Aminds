/*
 * test_cores_switch.c - R0541 T-SWITCH, the S/P class switch (specs/denise_core1_host.md 3.10; ADR-0080 D2.2, D3.2 a, D8.4 sites 1-2,
 * RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutant 12). Linked with aminds_machine_cores_switch ALONE
 * (AM_CORES and AM_CORES_SWITCH: the switch is compiled for the tripwire image and this test only, D2.2) and tools/refexport/rx_cores.c.
 *
 * The class table SSPSSPSSPSSPPPPP indexed by the field number modulo 16 (ADR-0079 D5.3), applied at every field boundary from the first
 * wrap on (field 0 runs P: am_machine_cores_start starts the worker), over the first 160 fields of the three titles (ROM and diskettes read
 * in place; a missing file fails), driven as the exporter drives (a line attached; am_machine_line_advance, then am_machine_line_barriers):
 * the rows, the samples, the F lines and every barrier hash equal an all-serial run's and an all-cores run's. At every P -> S the
 * drain-switch runs and is counted; during an S field nothing is published (pub stays where the P field left it, the inline replay
 * advances replayed_serial itself); the worker's cursor is replayed_serial (mutant 12 - a private cursor - replays a record twice or
 * skips one after an S field). Also the drain-switch's stall (T-STALL (b)'s seventh wait): a stopped worker, an injected clock, the
 * P -> S switch returns AM_ERROR_WORKER_STALLED with the record named drain-switch.
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include <sched.h>

static am_machine_t M;
static am_present_log_t LOG;
static am_disk_medium_t MED;
static hx_rec_t A, B;
#define BN 60000
typedef struct { unsigned n; uint64_t h[BN]; } bars_t;
static bars_t BA, BB;
static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h) { bars_t *b = (bars_t *)ctx; (void)f; (void)v; (void)li; if (b->n < BN) b->h[b->n++] = h; }
static const char CLS[17] = "SSPSSPSSPSSPPPPP";
static uint64_t g_switches_ps, g_switches_sp, g_s_pub_bad;
static uint64_t g_fields = 160u;

/* mode 0 all-serial, 1 all-cores, 2 the class table */
static int run(int t, int mode, hx_rec_t *r, bars_t *b)
{
    am_line_t line; rx_cores_cfg_t cfg;
    unsigned adv = 0; int ok = 1, cur_p = 1; uint64_t pub_at_s = 0;
    hx_rec_init(r, 0); memset(b, 0, sizeof *b);
    if (!hx_load_adf(t, &MED)) return 0;
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, hx_rom, hx_rom_len) != AM_OK) return 0;
    memset(&line, 0, sizeof line); line.on_barrier = on_bar; line.on_barrier_ctx = b;
    if (am_line_attach(&M, &line) != AM_OK || am_machine_reset(&M) != AM_OK || am_machine_disk_insert(&M, &MED) != AM_OK || !hx_attach(&M, r, &LOG)) return 0;
    if (mode) { hx_cfg(&cfg, RX_DELAY_LIVE, 7u + (uint64_t)t); if (!hx_cores_begin(&M, &cfg)) return 0; }
    g_switches_ps = g_switches_sp = g_s_pub_bad = 0;
    while (M.bus.fields_closed < g_fields) {
        if (adv > 0u && am_machine_line_barriers(&M, &line) != AM_OK) { ok = 0; break; }
        r->step = adv;
        if (am_machine_line_advance(&M, &line) != AM_OK) { printf("  advance %u failed\n", adv); ok = 0; break; }
        hx_after_step(r);
        if (mode == 2 && !cur_p && atomic_load_explicit(&M.cores.P.pub, memory_order_relaxed) != pub_at_s) g_s_pub_bad++;
        if (mode == 2 && M.bus.step_wrapped) {
            int p = CLS[M.bus.fields_closed % 16u] == 'P';
            uint64_t dn = M.bus.wait_n[AM_CORES_W_DRAIN_SWITCH];
            if (am_machine_cores_set_class(&M, p) != AM_OK) { puts("  am_machine_cores_set_class refused at a field boundary"); ok = 0; break; }
            if (cur_p && !p) { g_switches_ps++; if (M.bus.wait_n[AM_CORES_W_DRAIN_SWITCH] != dn + 1u) ok = 0; pub_at_s = atomic_load_explicit(&M.cores.P.pub, memory_order_relaxed); }
            if (!cur_p && p) g_switches_sp++;
            cur_p = p;
        }
        adv++;
    }
    if (ok && am_machine_line_barriers(&M, &line) != AM_OK) ok = 0;
    if (mode) ok = hx_cores_end(&M) && ok; else ok = hx_detach(&M) && ok;
    (void)am_line_detach(&M, &line);
    return ok;
}

/* [R0555 / ADR-0085 D3 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): the wrap wait is removed, so at a wrapping step Denise may
 * lag and the P -> S drain-switch really waits; its stall is reached directly: the worker replays only inside full-queue waits (one
 * record each, so it lags 255 records), and the switch is asked at the first wrapping step - the drain-switch waits for a worker that will
 * not come. Amended where it lives. Was (below): the wrap wait's stall, cleared, then the switch.]
 * the drain-switch's stall: after a successful wrapping step the wrap wait (D7.4) has replayed every closed record, so the P -> S drain
 * never has to wait in a conforming sequence; its deadline is reached through a wrapping step whose wrap wait expired (the worker replays
 * only inside merge waits), the stall record then cleared by the test, and the switch asked at that boundary */
static _Atomic uint64_t TICKS; static _Atomic int REL;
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
    (void)ctx;   /* [R0555] only what a full-queue wait needs (its target from core 0's words, stable inside the wait) */
    while (!atomic_load(&REL) && !(__atomic_load_n(&M.bus.wait_active, __ATOMIC_RELAXED) == AM_CORES_W_FQ &&
             next <= __atomic_load_n(&M.bus.den_serial, __ATOMIC_RELAXED) + 1u - AM_DEN_POOL)) { atomic_fetch_add(&HB, 1u); sched_yield(); }
}

int main(int argc, char **argv)
{
    int t;
    printf("=== R0541 T-SWITCH: the S/P class switch (library: %s) ===\n", R0541_LIB_FLAGS);
    if (!hx_load_rom()) { HX_CHECK(0, "the Kickstart ROM is required (a missing input fails)"); return hx_finish("T-SWITCH"); }
    if (argc > 1 && !strcmp(argv[1], "quick")) g_fields = 48u;   /* quick: one title, 48 fields - three class-table periods (the mutation runner's form) */
    for (t = 0; t < (g_fields == 48u ? 1 : 3) && !(argc > 1 && !strcmp(argv[1], "stall")); t++) {
        HX_CHECK(run(t, 0, &A, &BA), "%s: the all-serial run, %llu fields, %u barriers", hx_title_name(t), (unsigned long long)g_fields, BA.n);
        HX_CHECK(run(t, 1, &B, &BB), "%s: the all-cores run", hx_title_name(t));
        HX_CHECK(BB.n == BA.n && memcmp(BA.h, BB.h, BA.n * sizeof BA.h[0]) == 0 && hx_fl_prefix(&A, &B) < 0 /* [R0555 / ADR-0085 D10.2] */ && A.chain == B.chain && A.n_sample == B.n_sample,
                 "%s: all-cores equals all-serial: every barrier hash, F line, row and sample", hx_title_name(t));
        HX_CHECK(run(t, 2, &B, &BB), "%s: the class-table run (%llu P -> S switches, %llu S -> P)", hx_title_name(t), (unsigned long long)g_switches_ps, (unsigned long long)g_switches_sp);
        HX_CHECK(BB.n == BA.n && memcmp(BA.h, BB.h, BA.n * sizeof BA.h[0]) == 0 && hx_fl_prefix(&A, &B) < 0 /* [R0555 / ADR-0085 D10.2] */ && A.chain == B.chain && A.n_sample == B.n_sample,
                 "%s: the class-table run equals the all-serial and all-cores runs: every barrier hash (%u), F line (%zu), row (%llu) and sample (%llu)", hx_title_name(t),
                 BB.n, B.nfl, (unsigned long long)B.n_line, (unsigned long long)B.n_sample);
        HX_CHECK(g_switches_ps >= g_fields / 8u && g_switches_sp >= g_fields / 8u && g_s_pub_bad == 0u,
                 "%s: each P -> S ran one drain-switch (counted), and in every S field nothing was published (pub unchanged at every advance)", hx_title_name(t));
    }
    /* the drain-switch's stall */
    {
        rx_cores_cfg_t cfg; am_status_t st = AM_OK; uint64_t n = 0;
        static unsigned char ROM[262144];
        rom_run_b(ROM); hx_rec_init(&A, 0);
        atomic_store(&REL, 0); atomic_store(&TICKS, 0);
        HX_CHECK(hx_boot(&M, ROM, sizeof ROM, NULL) && hx_attach(&M, &A, &LOG), "the drain-switch stall: run B on a fresh machine");
        rx_cores_cfg_default(&cfg); cfg.delay_mode = RX_DELAY_HOOK; cfg.pre_replay = pre_replay; cfg.watchdog_s = 0;
        cfg.deadline = RX_DEADLINE_CUSTOM; cfg.custom.now = inj_now; cfg.custom.delta = 2000u; cfg.custom.delta_lock = 200u;
        HX_CHECK(hx_cores_begin(&M, &cfg), "an injected clock (delta 2,000 ticks); the worker replays only inside full-queue waits (R0555; was: merge waits)");
        while (st == AM_OK && n < 40000000u && !M.bus.step_wrapped) { st = am_machine_step(&M); n++; }
        printf("    after %llu steps: status %d, stall %s, fields %llu, wrapped %d, ww %llu, mw %llu\n", (unsigned long long)n, (int)st, am_cores_wait_name(M.bus.stall.name),
               (unsigned long long)M.bus.fields_closed, M.bus.step_wrapped, (unsigned long long)M.bus.ww, (unsigned long long)M.bus.mw);
        HX_CHECK(st == AM_OK && M.bus.step_wrapped && M.bus.stall.name == 0u && M.bus.ww == 0u && M.bus.fqw > 0u,
                 "the first wrapping step returned AM_OK with no wrap wait (ww 0, ADR-0085 D3) and Denise behind (fqw %llu)", (unsigned long long)M.bus.fqw);
        st = am_machine_cores_set_class(&M, 0);
        HX_CHECK(st == AM_ERROR_WORKER_STALLED && M.bus.stall.name == AM_CORES_W_DRAIN_SWITCH && M.bus.stall.elapsed >= 2000u && M.bus.den_cores == 1u,
                 "P -> S with the worker that will not come: am_machine_cores_set_class returns AM_ERROR_WORKER_STALLED, the record names drain-switch (awaited %llu, replayed %llu, elapsed %llu), the class unchanged",
                 (unsigned long long)M.bus.stall.awaited, (unsigned long long)M.bus.stall.replayed, (unsigned long long)M.bus.stall.elapsed);
        atomic_store(&REL, 1); memset(&M.bus.stall, 0, sizeof M.bus.stall);
        (void)am_machine_cores_stop(&M); rx_cores_stop(stdout);
    }
    return hx_finish("T-SWITCH");
}
