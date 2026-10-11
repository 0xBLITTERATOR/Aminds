/*
 * test_cores_sinks.c - R0541 T-SINKS, Paula's points and the transcript (specs/denise_core1_host.md 3.6; ADR-0080 D8.1-D8.2, D14 A-T as
 * corrected, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutants 1, 2, 9, 19, 23). Linked with
 * aminds_machine_cores (the un-instrumented library) and tools/refexport/rx_cores.c.
 *
 * A recorder logs every sink callback of a serial and a cores run, tagged with the step index: on_line (a hash of serial, frame, vpos,
 * units, the colour words, flags), on_sample (the pair), on_frame. Cores runs: a pthread worker with seeded delays (T-LIVE-1's
 * distribution, the deadline disabled) and with a held worker (the slowest worker; mutants 9 and 23 are seen there for certain).
 * COMPARED EXACTLY: every on_sample with its step - the delivery-point test of ADR-0079 D2.6 (c); every on_frame with its step; the
 * exporter's emulated F line of every step in which on_frame fires (frame_hash, frame_lines, per-row hashes, audio_samples), line by line.
 * COMPARED IN ORDER, NOT BY STEP: the rows (their whole sequence; by field through the F lines). COMPARED AT CALL ORDER INSIDE A STEP, for
 * steps of at most 256 lines (N-2; the cores lag adds up to 255 rows of earlier records, so an inline drain can run from 257 lines on): in
 * every such step of both runs the drain's shape - the samples, then the rows, each on_frame right after its row.
 * Inputs: the first 1,500 fields of the three titles (ROM and diskettes read in place; missing = FAIL), run B (the 585-line two-wrap
 * step), run S (a field that wraps once with lines after the wrap), run F (one step of at least 1,155 lines).
 */
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_disk_medium_t MED;
static hx_rec_t SER, COR;
/* the lines closed by each step that delivered anything, as (step, lines) pairs in step order (a title has some 10^8 steps, most silent) */
typedef struct { uint64_t step; uint32_t lines; } sl_t;
typedef struct { sl_t *v; size_t n, cap; } sls_t;
static sls_t SER_LINES, COR_LINES;
static void sl_push(sls_t *s, uint64_t step, uint32_t lines)
{
    if (s->n == s->cap) { s->cap = s->cap ? 2u * s->cap : 1u << 20; s->v = (sl_t *)realloc(s->v, s->cap * sizeof *s->v); if (!s->v) { puts("out of memory"); exit(2); } }
    s->v[s->n].step = step; s->v[s->n].lines = lines; s->n++;
}

static int drive(hx_rec_t *r, sls_t *lines, int input, uint64_t fields, int cores, int mode, uint64_t seed)
{
    rx_cores_cfg_t cfg;
    uint64_t steps = 0; int ok = 1;
    hx_rec_init(r, 1); lines->n = 0;
    if (input >= 0) { if (!hx_load_adf(input, &MED) || !hx_boot(&M, hx_rom, hx_rom_len, &MED)) return 0; }
    else { if (input == -1) rom_run_b(ROM); else if (input == -2) rom_run_s(ROM); else rom_run_f(ROM); if (!hx_boot(&M, ROM, sizeof ROM, NULL)) return 0; }
    if (!hx_attach(&M, r, &LOG)) return 0;
    if (cores) { hx_cfg(&cfg, mode, seed); if (!hx_cores_begin(&M, &cfg)) return 0; }
    while (M.bus.fields_closed < fields && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial; size_t e0 = r->nev; am_status_t st;
        r->step = steps;
        st = am_machine_step(&M);
        if (st != AM_OK) { printf("  step %llu returned %d\n", (unsigned long long)steps, (int)st); ok = 0; break; }
        hx_after_step(r);
        if (r->nev != e0) sl_push(lines, steps, (uint32_t)(M.bus.den_serial - s0));
        steps++;
    }
    if (M.bus.fields_closed < fields) { printf("  the step cap was reached at field %llu\n", (unsigned long long)M.bus.fields_closed); ok = 0; }
    if (cores) printf("    cores run (mode %d seed %llu): %llu steps, fqw %llu ww %llu mw %llu, delays %llu\n", mode, (unsigned long long)seed, (unsigned long long)steps,
                      (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.ww, (unsigned long long)M.bus.mw, (unsigned long long)rx_cores_delays());
    if (cores) ok = hx_cores_end(&M) && ok; else ok = hx_detach(&M) && ok;
    return ok;
}
/* the subsequence of one kind, with (or without) the step */
static int kind_eq(const hx_rec_t *a, const hx_rec_t *b, int kind, int with_step, size_t *n)
{
    size_t i = 0, j = 0; *n = 0;
    for (;;) {
        while (i < a->nev && a->ev[i].kind != kind) i++;
        while (j < b->nev && b->ev[j].kind != kind) j++;
        if (i >= a->nev || j >= b->nev) return i >= a->nev && j >= b->nev;
        if (a->ev[i].h != b->ev[j].h || (with_step && a->ev[i].step != b->ev[j].step)) { printf("    first difference: %s #%zu (steps %llu / %llu)\n",
                                        kind == HX_EV_SAMPLE ? "sample" : kind == HX_EV_FRAME ? "on_frame" : "row", *n, (unsigned long long)a->ev[i].step, (unsigned long long)b->ev[j].step); return 0; }
        i++; j++; (*n)++;
    }
}
/* the drain's shape in every step of at most 256 lines: samples, then rows, each on_frame right after a row */
static size_t shape_bad(const hx_rec_t *r, const sls_t *lines, size_t *checked)
{
    size_t i, bad = 0, k = 0; uint64_t cur = UINT64_MAX; uint32_t ln = 0; int seen_row = 0, prev = 0;
    *checked = 0;
    for (i = 0; i < r->nev; i++) {
        const hx_ev_t *e = &r->ev[i];
        if (e->step != cur) {
            cur = e->step; seen_row = 0; prev = 0;
            while (k < lines->n && lines->v[k].step < cur) k++;
            if (k >= lines->n || lines->v[k].step != cur) { bad++; continue; }   /* a step with events but no record: the harness is wrong */
            ln = lines->v[k].lines;
            if (ln <= 256u) (*checked)++;
        }
        if (ln > 256u) continue;
        if (e->kind == HX_EV_SAMPLE && seen_row) bad++;
        if (e->kind == HX_EV_FRAME && prev != HX_EV_LINE) bad++;
        if (e->kind == HX_EV_LINE) seen_row = 1;
        prev = e->kind;
    }
    return bad;
}

static void compare(const char *name, const char *how)
{
    size_t n, ck1, ck2; int a, b, c, d;
    a = kind_eq(&SER, &COR, HX_EV_SAMPLE, 1, &n);
    HX_CHECK(a && n == SER.n_sample, "%s %s: every on_sample (%zu) at the serial run's step (the delivery-point test, ADR-0079 D2.6 (c))", name, how, n);
    b = kind_eq(&SER, &COR, HX_EV_FRAME, 1, &n);
    c = hx_fl_diff(&SER, &COR, 1) < 0;
    HX_CHECK(b && c, "%s %s: every on_frame (%zu) at the serial run's step, and the %zu F lines (frame hash, lines, per-row hashes, samples) line by line", name, how, n, COR.nfl);
    d = kind_eq(&SER, &COR, HX_EV_LINE, 0, &n);
    HX_CHECK(d && n == SER.n_line, "%s %s: the rows in order (%zu)", name, how, n);
    {
        size_t b1 = shape_bad(&SER, &SER_LINES, &ck1), b2 = shape_bad(&COR, &COR_LINES, &ck2);
    HX_CHECK(b1 == 0u && b2 == 0u,
             "%s %s: in every step of at most 256 lines (%zu serial, %zu cores) the drain's order is samples, then rows, each on_frame after its row", name, how, ck1, ck2);
    }
}

int main(int argc, char **argv)
{
    static const char *syn[3] = { "run B", "run S", "run F" };
    int k, t, quick = argc > 1 && !strcmp(argv[1], "quick");   /* quick: the three synthetic inputs only (the mutation runner's form) */
    printf("=== R0541 T-SINKS: Paula's points and the transcript (library: %s) ===\n", R0541_LIB_FLAGS);
    for (k = 0; k < 3; k++) {
        uint64_t f = k == 2 ? 6u : 12u;
        int i;
        HX_CHECK(drive(&SER, &SER_LINES, -1 - k, f, 0, 0, 0), "%s: the serial reference", syn[k]);
        for (i = 0; i < 2; i++) {
            HX_CHECK(drive(&COR, &COR_LINES, -1 - k, f, 1, i == 0 ? RX_DELAY_LOCKSTEP : RX_DELAY_LIVE, (uint64_t)(k + 1)), "%s: the cores run (%s)", syn[k], i == 0 ? "held worker" : "seeded delays");
            compare(syn[k], i == 0 ? "(held)" : "(seeded)");
        }
    }
    if (quick) return hx_finish("T-SINKS (quick)");
    if (!hx_load_rom()) { HX_CHECK(0, "the Kickstart ROM is required (a missing input fails)"); return hx_finish("T-SINKS"); }
    for (t = 0; t < 3; t++) {
        HX_CHECK(drive(&SER, &SER_LINES, t, 1500u, 0, 0, 0), "%s: the serial reference, 1,500 fields", hx_title_name(t));
        HX_CHECK(drive(&COR, &COR_LINES, t, 1500u, 1, RX_DELAY_LIVE, (uint64_t)(10 + t)), "%s: the cores run, seeded delays (seed %d)", hx_title_name(t), 10 + t);
        compare(hx_title_name(t), "(seeded)");
    }
    return hx_finish("T-SINKS");
}
