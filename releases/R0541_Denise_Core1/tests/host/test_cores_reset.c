/*
 * test_cores_reset.c - R0541 T-RESET, the drains and the refusals (specs/denise_core1_host.md 3.7; ADR-0080 D8.4 sites 3, 5, 8, D3.5,
 * RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutants 10, 11, 19, 24). Linked with aminds_machine_cores
 * and tools/refexport/rx_cores.c (a pthread worker), and with -Wl,--wrap=am_timing_reset: the wrap runs on core 0 INSIDE machine_reset,
 * right after the reset's drain (am_timing_reset is the call that follows am_bus_den_machine_reset_begin), and reads Denise there.
 *   (a) a reset storm between steps (machine resets at 13 points of run B, inside and outside the 585-line field, with rows in flight):
 *       the rows, samples, F lines and every barrier hash (a line attached, am_machine_line_advance and am_machine_line_barriers, as the
 *       exporter drives) equal the serial run's, with a held worker and with seeded delays; at every reset, after the drain, Denise's image
 *       and accumulators read their reset values (the worker replayed the reset-only record, D8.4 site 3); the open at the reset's end
 *       did not refuse (every reset returned AM_OK). The exporter-level /KBRST script (R0522's t7b_script.txt) is run by oracle_cores.sh.
 *   [R0555 / ADR-0085 D1.3 (c), D4.6, D4.9 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): on the cores schedule an item reaches
 *   its sink at a later driver read, in the same order, so (a) and (a3) compare each sink's stream in order (not the delivery point) and
 *   the F lines by content (hx_fl_prefix); the reset's own drain still delivers by D4.6 (b). Amended where it lives. Was: every sample at
 *   the serial run's delivery point (ev_eq_step) and the F lines with their step indices.]
 *   (b) the display sink swapped between two steps with rows in flight: the rows waiting belong to the CURRENT sink - the old recorder's
 *       and the new recorder's streams equal the serial run's split at the same step (the drain-sink, F-C);
 *   (c) the audio sink swapped likewise (Paula's synchronisation, unchanged);
 *   (d) am_machine_denise_continue and am_machine_last_row are refused on a cores machine (D3.5);
 *   (e) am_machine_present_window (C-B, mutant 24): (e1) accepted before am_machine_cores_start; (e2) after it, with rows in flight, refused
 *       and no win_* word changed, so every later row's colour words equal the serial run's (which declared its window once); (e3) still
 *       refused after am_machine_cores_stop; (e4) a serial machine and a never-started cores machine accept it; (e5) a call from inside a
 *       sink callback is refused (draining).
 */
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t SER, COR, SER2, COR2;

/* ---- (a)'s probe inside machine_reset, after the drain ---- */
static int g_probe_on; static unsigned g_probe_n, g_probe_bad;
am_status_t __real_am_timing_reset(am_timing_t *t);
am_status_t __wrap_am_timing_reset(am_timing_t *t);
am_status_t __wrap_am_timing_reset(am_timing_t *t)
{
    if (g_probe_on && M.bus.cores != NULL && M.bus.den_cores) {
        const am_denise_t *d = &M.denise;
        unsigned i, z = 1;
        g_probe_n++;
        if (atomic_load_explicit(&d->replayed_serial, memory_order_acquire) != M.bus.den_serial) z = 0;   /* the reset-only record replayed */
        if (d->bplcon0 || d->bplcon1 || d->bplcon2 || d->clx_due || d->clx_last || d->last_serial || d->clx_work) z = 0;
        for (i = 0; i < 32u; i++) if (d->colour[i]) z = 0;
        for (i = 0; i < 16u; i++) if (d->due_key[i] || d->last_key[i]) z = 0;
        if (!z) g_probe_bad++;
    }
    return __real_am_timing_reset(t);
}

/* ---- the barrier stream ---- */
#define BN 8192
typedef struct { unsigned n; uint64_t h[BN]; } bars_t;
static bars_t BS, BC;
static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h) { bars_t *b = (bars_t *)ctx; (void)f; (void)v; (void)li; if (b->n < BN) b->h[b->n++] = h; }

/* (a): 12 fields of run B driven as the exporter drives (advance, then barriers), resets at 13 chosen advances */
static int is_reset_point(unsigned adv) { static const unsigned pts[13] = { 300, 301, 900, 1500, 1700, 1810, 1811, 1830, 2300, 2700, 3100, 3101, 3500 }; unsigned i; for (i = 0; i < 13u; i++) if (pts[i] == adv) return 1; return 0; }
static int run_storm(hx_rec_t *r, bars_t *b, int cores, int mode, uint64_t seed, unsigned *nres)
{
    am_line_t line;
    rx_cores_cfg_t cfg;
    unsigned adv = 0; int ok = 1;
    rom_run_b(ROM); hx_rec_init(r, 1); memset(b, 0, sizeof *b); *nres = 0;
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, ROM, sizeof ROM) != AM_OK) return 0;
    memset(&line, 0, sizeof line); line.on_barrier = on_bar; line.on_barrier_ctx = b;
    if (am_line_attach(&M, &line) != AM_OK || am_machine_reset(&M) != AM_OK || !hx_attach(&M, r, &LOG)) return 0;
    if (cores) { hx_cfg(&cfg, mode, seed); if (!hx_cores_begin(&M, &cfg)) return 0; }
    while (M.bus.fields_closed < 12u && adv < 20000u) {
        am_status_t st;
        if (adv > 0u && am_machine_line_barriers(&M, &line) != AM_OK) { ok = 0; break; }
        /* the delivery points tagged: 2 x advance for an advance's drain, 2 x advance + 1 for a reset's (ADR-0079 D2.6 (c): Paula's points) */
        r->step = 2u * adv + 1u;
        if (is_reset_point(adv)) { if (am_machine_reset(&M) != AM_OK) { puts("  a reset failed"); ok = 0; break; } (*nres)++;
                                   hx_after_step(r); }   /* [R0555 / ADR-0085 D4.6 (b), D6.2: a field end the reset's drain delivered is read after the call] */
        r->step = 2u * adv;
        st = am_machine_line_advance(&M, &line);
        if (st != AM_OK) { printf("  advance %u returned %d\n", adv, (int)st); ok = 0; break; }
        hx_after_step(r);
        adv++;
    }
    if (ok && am_machine_line_barriers(&M, &line) != AM_OK) ok = 0;
    if (cores) ok = hx_cores_end(&M) && ok; else ok = hx_detach(&M) && ok;
    (void)am_line_detach(&M, &line);
    return ok;
}

/* (a3): the reset's own Paula synchronisation (ADR-0067 D3 (iv)) has work only when clocks ran since the last step's end: a harness that
 * advances the bus without a step (am_bus_elapse) and then resets. Five times in run B, 130 colour clocks then a machine reset, mid-field;
 * every sample tagged with its delivery point (3 x step for a step's drain, 3 x step + 2 for the reset's), compared with the serial run */
static unsigned g_pa_busy_after_reset;   /* [R0555] resets after which Paula had not processed every entry (ADR-0067 D3 (iv)) */
static int run_elapse_reset(hx_rec_t *r, int cores, unsigned *nodd)
{
    rx_cores_cfg_t cfg; uint64_t steps = 0; int ok = 1, k = 0; size_t i;
    rom_run_b(ROM); hx_rec_init(r, 1);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    if (cores) { hx_cfg(&cfg, RX_DELAY_LOCKSTEP, 0u); if (!hx_cores_begin(&M, &cfg)) return 0; }
    while (M.bus.fields_closed < 8u && steps < HX_STEP_CAP) {
        if (k < 5 && steps == 20000u + 9000u * (uint64_t)k) {
            r->step = 3u * steps + 1u;
            if (am_bus_elapse(&M.bus, 130u, &M.memory) != AM_OK) { ok = 0; break; }
            r->step = 3u * steps + 2u;
            if (am_machine_reset(&M) != AM_OK) { ok = 0; break; }
            /* [R0555 / ADR-0085 D1.3 (c), D4.9: the delivery point is no longer comparable with the serial run's, so mutant 19 (the reset's Paula
             * sync omitted on cores) is seen where ADR-0067 D3 (iv) acts: at the reset's end Paula has processed every record and the open
             * prefix, and the bus has taken every sample she produced] */
            if (!(M.paula.cursor.serial == M.bus.den_serial && M.paula.cursor.entry == M.bus.den_recs[M.bus.den_open].pa_n &&
                  M.paula.samples_produced == M.bus.paula_ring_r)) g_pa_busy_after_reset++;
            hx_after_step(r);   /* [R0555 / ADR-0085 D4.6 (b), D6.2: the driver reads after the reset] */
            k++;
        }
        r->step = 3u * steps;
        if (am_machine_step(&M) != AM_OK) { ok = 0; break; }
        hx_after_step(r);
        steps++;
    }
    *nodd = 0;
    for (i = 0; i < r->nev; i++) if (r->ev[i].kind == HX_EV_SAMPLE && r->ev[i].step % 3u == 2u) (*nodd)++;
    ok = (cores ? hx_cores_end(&M) : hx_detach(&M)) && ok && k == 5;
    return ok;
}

/* (b), (c): a sink swap at step SW, the two recorders' streams */
#define SW 60000u
static int run_swap(hx_rec_t *a, hx_rec_t *b, int cores, int audio)
{
    static am_display_sink_t ds2; static am_audio_sink_t as2;
    rx_cores_cfg_t cfg;
    uint64_t steps = 0;
    rom_run_b(ROM); hx_rec_init(a, 1); hx_rec_init(b, 1);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, a, &LOG)) return 0;
    if (cores) { hx_cfg(&cfg, RX_DELAY_LOCKSTEP, 0u); if (!hx_cores_begin(&M, &cfg)) return 0; }
    while (M.bus.fields_closed < 12u && steps < 40000000ull) {
        if (steps == SW) {
            if (audio) { as2.on_sample = hx_on_sample; as2.ctx = b; if (am_machine_attach_audio_sink(&M, &as2) != AM_OK) return 0; }
            else { ds2.on_line = hx_on_line; ds2.on_frame = hx_on_frame; ds2.ctx = b; if (am_machine_attach_display_sink(&M, &ds2) != AM_OK) return 0; }
        }
        a->step = b->step = steps;
        if (am_machine_step(&M) != AM_OK) return 0;
        hx_after_step(a); hx_after_step(b);
        steps++;
    }
    return cores ? hx_cores_end(&M) : hx_detach(&M);
}
static int ev_eq(const hx_rec_t *x, const hx_rec_t *y, int kind)
{
    size_t i = 0, j = 0;
    for (;;) {
        while (i < x->nev && x->ev[i].kind != kind) i++;
        while (j < y->nev && y->ev[j].kind != kind) j++;
        if (i >= x->nev || j >= y->nev) return i >= x->nev && j >= y->nev;
        if (x->ev[i].h != y->ev[j].h) return 0;
        i++; j++;
    }
}

/* [R0555: ev_eq_step (a sample stream with its delivery points) was here; under ADR-0085 D1.3 (c) it has no valid use.] */

/* (e) */
static int g_cb_window_rc = -1;
static void cb_line(void *ctx, const am_display_line_t *l) { hx_on_line(ctx, l); if (g_cb_window_rc < 0) g_cb_window_rc = (int)am_machine_present_window(&M, 40u, 21u, 0u, 912u); }

int main(void)
{
    unsigned ns, nc, k;
    printf("=== R0541 T-RESET: the drains and the refusals (library: %s) ===\n", R0541_LIB_FLAGS);
    /* (a) */
    HX_CHECK(run_storm(&SER, &BS, 0, 0, 0, &ns) && ns == 13u, "(a) the serial reference: run B, 12 fields, 13 machine resets between advances, %u barriers", BS.n);

    for (k = 0; k < 3u; k++) {
        int mode = k == 0 ? RX_DELAY_LOCKSTEP : RX_DELAY_LIVE;
        g_probe_on = 1; g_probe_n = 0; g_probe_bad = 0;
        HX_CHECK(run_storm(&COR, &BC, 1, mode, (uint64_t)k, &nc) && nc == 13u, "(a) the cores schedule (%s), the same 13 resets: every one returned AM_OK (the open at the reset's end did not refuse)",
                 k == 0 ? "held worker" : k == 1 ? "seeded delays, seed 1" : "seeded delays, seed 2");
        g_probe_on = 0;
        HX_CHECK(BC.n == BS.n && memcmp(BC.h, BS.h, BS.n * sizeof BS.h[0]) == 0, "(a) every one of the %u barrier hashes equals the serial run's", BC.n);
        HX_CHECK(ev_eq(&SER, &COR, HX_EV_SAMPLE), "(a) every sample in the serial run's order (R0555, ADR-0085 D1.3 (c): no longer at its delivery point)");
        if (hx_fl_prefix(&SER, &COR) >= 0) { hx_fl_print("serial", &SER, 12); hx_fl_print("cores ", &COR, 12); }
        HX_CHECK(COR.chain == SER.chain && COR.n_line == SER.n_line && COR.n_sample == SER.n_sample && hx_fl_prefix(&SER, &COR) < 0,
                 "(a) the rows (%llu, chain %016llx), the samples (%llu) and the %zu F lines equal the serial run's", (unsigned long long)COR.n_line,
                 (unsigned long long)COR.chain, (unsigned long long)COR.n_sample, COR.nfl);
        HX_CHECK(g_probe_n == 13u && g_probe_bad == 0u, "(a) at each of the %u resets, inside machine_reset after the drain, the reset-only record is replayed and Denise's image and accumulators are clear (%u not)",
                 g_probe_n, g_probe_bad);
    }
    /* (a3) */
    {
        unsigned ns3 = 0, nc3 = 0;
        HX_CHECK(run_elapse_reset(&SER, 0, &ns3) && ns3 > 0u, "(a3) the serial reference: five resets after 130 colour clocks of am_bus_elapse each; %u samples reach the sink in the resets' own drains", ns3);
        HX_CHECK(run_elapse_reset(&COR, 1, &nc3) && ev_eq(&SER, &COR, HX_EV_SAMPLE),
                 "(a3) the cores schedule (held worker): every sample in the serial run's order (R0555: the delivery point is later on cores; %u in the resets' drains, %u on serial)", nc3, ns3);
        HX_CHECK(COR.chain == SER.chain && COR.n_line == SER.n_line && hx_fl_prefix(&SER, &COR) < 0, "(a3) and the rows and F lines equal");
        HX_CHECK(g_pa_busy_after_reset == 0u, "(a3) after each of the 10 resets (serial and cores) Paula had processed every entry and the bus taken every sample (ADR-0067 D3 (iv); mutant 19): %u not",
                 g_pa_busy_after_reset);
    }
    /* (b) and (c) */
    HX_CHECK(run_swap(&SER, &SER2, 0, 0) && run_swap(&COR, &COR2, 1, 0), "(b) the display sink swapped at step %u on both schedules (the cores one with a held worker: rows in flight)", SW);
    HX_CHECK(ev_eq(&SER, &COR, HX_EV_LINE) && ev_eq(&SER2, &COR2, HX_EV_LINE) && COR.n_line > 0u && COR2.n_line > 0u,
             "(b) the old sink's rows (%llu) and the new sink's (%llu) are the serial split's, row by row: the rows waiting were the old sink's", (unsigned long long)COR.n_line, (unsigned long long)COR2.n_line);
    HX_CHECK(run_swap(&SER, &SER2, 0, 1) && run_swap(&COR, &COR2, 1, 1), "(c) the audio sink swapped at step %u on both schedules", SW);
    HX_CHECK(ev_eq(&SER, &COR, HX_EV_SAMPLE) && ev_eq(&SER2, &COR2, HX_EV_SAMPLE) && COR2.n_sample > 0u,
             "(c) the old and the new audio sinks' samples (%llu, %llu) are the serial split's", (unsigned long long)COR.n_sample, (unsigned long long)COR2.n_sample);
    /* (d) and (e) */
    {
        rx_cores_cfg_t cfg; am_display_line_t out; uint64_t steps; uint16_t w0, w1, w2, w3; am_status_t st;
        static am_display_sink_t cbs;
        rom_run_b(ROM); hx_rec_init(&SER, 0); hx_rec_init(&COR, 0);
        /* (e4) serial: declare once, at setup */
        HX_CHECK(hx_boot(&M, ROM, sizeof ROM, NULL) && hx_attach(&M, &SER, &LOG) && am_machine_present_window(&M, 40u, 21u, 0u, 912u) == AM_OK, "(e4) a serial machine accepts the window (lines 40-60)");
        HX_CHECK(hx_run_fields(&M, &SER, 6u, 0) != 0u && am_machine_present_window(&M, 100u, 10u, 0u, 912u) == AM_OK, "(e4) and accepts a second declaration between steps");
        (void)hx_detach(&M);
        /* the cores machine: (e1) before the start, then (d), (e2), (e3) */
        HX_CHECK(hx_boot(&M, ROM, sizeof ROM, NULL) && hx_attach(&M, &COR, &LOG) && am_machine_present_window(&M, 40u, 21u, 0u, 912u) == AM_OK,
                 "(e1)(e4) a never-started cores machine accepts the window, as the serial schedule does");
        hx_cfg(&cfg, RX_DELAY_LOCKSTEP, 0u);
        HX_CHECK(hx_cores_begin(&M, &cfg), "the cores schedule started with a held worker");
        HX_CHECK(am_machine_denise_continue(&M) == AM_ERROR_INVALID_ARGUMENT && am_machine_last_row(&M, &out) == AM_ERROR_INVALID_ARGUMENT,
                 "(d) am_machine_denise_continue and am_machine_last_row are refused on a cores machine");
        for (steps = 0; steps < 20000u; steps++) { COR.step = steps; if (am_machine_step(&M) != AM_OK) break; hx_after_step(&COR); }
        w0 = LOG.win_line0; w1 = LOG.win_lines; w2 = LOG.win_per0; w3 = LOG.win_pers;
        st = am_machine_present_window(&M, 100u, 10u, 0u, 912u);
        HX_CHECK(st == AM_ERROR_INVALID_ARGUMENT && LOG.win_line0 == w0 && LOG.win_lines == w1 && LOG.win_per0 == w2 && LOG.win_pers == w3 &&
                 atomic_load(&M.cores.P.pub) > atomic_load(&M.denise.replayed_serial),
                 "(e2) after the start, with %llu records unreplayed, a second declaration is refused and no win_* word changed",
                 (unsigned long long)(atomic_load(&M.cores.P.pub) - atomic_load(&M.denise.replayed_serial)));
        cbs.on_line = cb_line; cbs.on_frame = hx_on_frame; cbs.ctx = &COR;
        (void)am_machine_attach_display_sink(&M, &cbs);
        hx_after_step(&COR);   /* [R0555 / ADR-0085 D4.6 (c): a field end the attach's drain delivered is read after the call] */
        while (M.bus.fields_closed < 6u && steps < 40000000ull) { COR.step = steps; if (am_machine_step(&M) != AM_OK) break; hx_after_step(&COR); steps++; }
        HX_CHECK(g_cb_window_rc == (int)AM_ERROR_INVALID_ARGUMENT, "(e5) a call from inside a sink callback is refused (draining)");
        HX_CHECK(hx_cores_end(&M), "the cores schedule stopped (the quiesce) and the worker joined");
        /* [R0555 / ADR-0085 D4.6 (c): the attach above delivers every pending group to the outgoing sink in one call, a field end among them
         * with the lines after it, so the F partition at that read is not the serial one; the window's property is the rows' colour words,
         * compared by the rows' chain over every row (both runs stop at the same machine point; the detaches deliver the rest). Amended where
         * it lives. Was: the F lines through field 6.] */
        HX_CHECK(COR.chain == SER.chain && COR.n_line == SER.n_line && COR.n_frame == SER.n_frame,
                 "(e2) every later row's colour words equal the serial run's that declared its window once (%llu rows, chain %016llx, %llu field ends)",
                 (unsigned long long)COR.n_line, (unsigned long long)COR.chain, (unsigned long long)COR.n_frame);
        HX_CHECK(am_machine_present_window(&M, 100u, 10u, 0u, 912u) == AM_ERROR_INVALID_ARGUMENT, "(e3) after am_machine_cores_stop the window call is still refused");
    }
    return hx_finish("T-RESET");
}
