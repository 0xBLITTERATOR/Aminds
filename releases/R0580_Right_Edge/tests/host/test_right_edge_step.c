/*
 * R0580 Gate 3 round 2 - T-STEP-EQ (specs/right_edge.txt revision 5.3, RE-L.5 and 7.8; RE-L.4's remedy 2, "the per-period select form"; his
 * answer of 2026-12-05, "ok a alleggerisci, se necesasrio utilizza anche le istruzioni evolute di arm64 e/o  l'acceleratore grafico.",
 * docs/gate4/risposte_costo.md).
 *
 * THE MACHINE'S den_tick, THE WINDOW'S SPAN AND THE PERIOD PAIRS, AGAINST THE PER-PERIOD RULE. Round 2 made den_tick decide in_window once
 * per period pair (q 0-1, q 2-3) when it runs step 4, and not run step 4 at all inside the window's span (den_tick's ws_until and ws_pair: the clocks after it up
 * to the next event clock, ended early by every write that can move a window input). This test proves both forms equal to section 0's rule. Its
 * ORACLE is that rule written out here from the specification's text, period by period, sharing no code with the trees (T-QUIET-EQ's discipline):
 *   at hpos 0, the rotation: den_vprev = den_vlast (the entry latch); then for q = 0..3: p = 2 hpos + (q >= 2); c = 454 + (q >= 2) at hpos 0,
 *   else p; the clear at the first period whose p equals B; c == HSTART sets den_hdiw and den_pgate; c == HSTOP clears den_hdiw; vert =
 *   den_vprev below B, else vertical_open; in_window = vert && den_hdiw && den_pgate; and the latch den_vlast = vertical_open. The writes of
 *   PART B, from the rule too: DIWSTRT / DIWSTOP set HSTART = DIWSTRT & $FF, HSTOP = (DIWSTOP & $FF) + 256 and vertical_open = (vpos >= VSTART
 *   && vpos < VSTOP), VSTART = DIWSTRT >> 8, VSTOP = DIWSTOP >> 8 with bit 8 = NOT bit 7 (node0058); a BPL1DAT load opens the gate (den_pgate =
 *   1); a reset sets the four bytes, DIWSTRT and DIWSTOP to 0.
 *
 * WHAT IS READ FROM THE REAL CODE. The machine's den_tick and den_apply_entry themselves (this file #includes src/machine/am_denise.c, a single
 * translation unit, R0553's test_denise_sprq.c shape). Each period's in_window is read at the ONE place den_tick hands it on: the engine
 * profile's collision-phase hook, AM_ENGINE_PROF_BEGIN(DENCOL, in_window ? 1u : 0u) (ADR-0054's instrument; empty in every shipped and verified
 * build). This file defines that macro, before the source, to record its class argument; nothing else of the source is replaced. The test fails
 * if the hook does not fire exactly four times per colour clock, so a removed or moved hook cannot pass silently. After each clock: den_hdiw,
 * den_pgate, den_vprev and den_vlast, compared with the oracle's.
 *
 * PART A, ONE CLOCK, the span invalid (step 4 always runs, once per period pair), EXHAUSTIVE over step 4's inputs: hpos 0..227 (227 is the NTSC
 * long line's last clock, RE-1.4); HSTART 0..255; HSTOP 256..511; entry den_hdiw, den_pgate, den_vprev, den_vlast in {0, 1} (den_vlast matters
 * at hpos 0 only, where the rotation copies it; elsewhere it is overwritten by the latch and is held 0); vertical_open in {0, 1} (two lines, as
 * T-QUIET-EQ: VSTART 64, VSTOP 300; line 100 open, line 30 closed, asserted through den_window per case). 228 x 256 x 256 x (16 or 32) = 0.24
 * billion colour clocks per B. --quick (ctest and verify) keeps every hpos, every HSTART and every entry state but takes HSTOP from the values
 * that can matter to one clock: 256, 257, 453, 454, 455, 456, 510, 511 and 2 hpos - 2 .. 2 hpos + 3 where they lie in 256..511.
 * PART B, WHOLE LINES, the span carried from clock to clock as den_replay_range carries it (born invalid at hpos 0): every HSTART, HSTOP (--quick:
 * the eight values above and every eighth from 256), entry state (16) and vertical state (2), each line twice: untouched, and with one to three
 * writes after chosen clocks (a deterministic generator per line: DIWSTRT or DIWSTOP to a new value, the vertical state moved or not; a BPL1DAT
 * load; a reset; a COLOR write, which must not matter), applied through den_apply_entry with the span's end, as the replay applies them. Every
 * clock of hpos 0..226 compared. The full grids are run once at Gate 3 and recorded (docs/gate3/runs/step_eq_full.txt). B is the build's
 * AM_DEN_PICTURE_END_P: built at 15 (the value), 30 and 36 (-DAM_DEN_PICTURE_END_P=30u / 36u), machine tree only (the Frozen Reference keeps
 * the per-period form). The replay loop's own part (the span born at each range, ended by a quiet run) is T-REPLAY-EQ's (test_right_edge_replay.c).
 *
 * NON-VACUITY, printed and asserted: part A, clocks with an event and without, mixed, wholly in, wholly out; part B, clocks read from the span
 * (in window and out), spans ended by a write, clocks after a write that changed the window, each seen in the run.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_engine_profile.h"

/* the recording hook (see the header): every BEGIN of the engine profile in den_tick's per-period loop records its class */
#undef AM_ENGINE_PROF_BEGIN
#undef AM_ENGINE_PROF_END
static unsigned g_win[8];
static unsigned g_nwin;
static void t_prof_DENCOL(unsigned cls) { if (g_nwin < 8u) g_win[g_nwin] = cls; g_nwin++; }
#define AM_ENGINE_PROF_BEGIN(id, cls_expr) t_prof_##id((unsigned)(cls_expr));
#define AM_ENGINE_PROF_END(id)
static void t_prof_DEN(unsigned cls) { (void)cls; }

#include "am_denise.c"

#define B ((unsigned)AM_DEN_PICTURE_END_P)
#define V_OPEN   100u
#define V_CLOSED 30u

static am_denise_t g_d;
static am_den_record_t g_rec;   /* PART B's writes read their BPL1DAT words from a record, as the replay does */
static unsigned long long g_cases, g_bad, g_hook_bad, g_vbad;
static unsigned long long g_ev, g_fast, g_mixed, g_allin, g_allout, g_fast_in;
static unsigned long long g_lclocks, g_lspan, g_lspan_in, g_lspan_out, g_lwrites, g_lcut, g_lchanged;

typedef struct { unsigned in[4], hdiw, pgate, vprev, vlast; } orc_t;

static orc_t oracle(unsigned hpos, unsigned hstart, unsigned hstop, unsigned hdiw, unsigned pgate, unsigned vprev, unsigned vlast, unsigned vo)
{
    orc_t r;
    unsigned q;
    if (hpos == 0u) vprev = vlast;
    for (q = 0u; q < 4u; q++) {
        unsigned p = 2u * hpos + ((q >= 2u) ? 1u : 0u);
        unsigned c = (hpos == 0u) ? 454u + ((q >= 2u) ? 1u : 0u) : p;
        unsigned vert;
        if (p == B && (q & 1u) == 0u) pgate = 0u;
        if (c == hstart) { hdiw = 1u; pgate = 1u; }
        if (c == hstop) hdiw = 0u;
        vert = (p < B) ? vprev : vo;
        r.in[q] = (vert && hdiw && pgate) ? 1u : 0u;
    }
    r.hdiw = hdiw; r.pgate = pgate; r.vprev = vprev; r.vlast = vo;
    return r;
}

/* the test's own event predicate, from the rule: some period of this clock has c == HSTART, c == HSTOP, or (q even and p == B), or c != p */
static int has_event(unsigned hpos, unsigned hstart, unsigned hstop)
{
    unsigned q;
    if (hpos == 0u) return 1;
    for (q = 0u; q < 4u; q++) {
        unsigned p = 2u * hpos + ((q >= 2u) ? 1u : 0u);
        if (p == hstart || p == hstop || (p == B && (q & 1u) == 0u)) return 1;
    }
    return 0;
}

static void one(unsigned hpos, unsigned hstart, unsigned hstop, unsigned hdiw, unsigned pgate, unsigned vprev, unsigned vlast, unsigned vo)
{
    orc_t o = oracle(hpos, hstart, hstop, hdiw, pgate, vprev, vlast, vo);
    unsigned v = vo ? V_OPEN : V_CLOSED;
    unsigned q, n_in = 0u, bad = 0u;
    g_d.den_hdiw = (uint8_t)hdiw; g_d.den_pgate = (uint8_t)pgate; g_d.den_vprev = (uint8_t)vprev; g_d.den_vlast = (uint8_t)vlast;
    g_d.diwstrt = (uint16_t)(0x4000u | hstart);
    g_d.diwstop = (uint16_t)(0x2C00u | (hstop - 256u));
    g_d.den_units = 0u;
    g_nwin = 0u;
    {
        unsigned ws_until = 0u, ws_pair = 0u;   /* PART A: the span invalid - step 4 runs */
        den_tick(&g_d, hpos, v, &ws_until, &ws_pair);
    }
    g_cases++;
    if (g_nwin != 4u) {
        if (g_hook_bad++ < 5u) printf("  *** T-STEP-EQ hook: the collision-phase hook fired %u times in one colour clock (want 4)\n", g_nwin);
        return;
    }
    for (q = 0u; q < 4u; q++) { if (g_win[q] != o.in[q]) bad = 1u; n_in += o.in[q]; }
    if (g_d.den_hdiw != o.hdiw || g_d.den_pgate != o.pgate || g_d.den_vprev != o.vprev || g_d.den_vlast != o.vlast) bad = 1u;
    if (has_event(hpos, hstart, hstop)) g_ev++; else { g_fast++; if (n_in == 4u) g_fast_in++; }
    if (n_in == 4u) g_allin++; else if (n_in == 0u) g_allout++; else g_mixed++;
    if (bad && g_bad++ < 10u)
        printf("  *** T-STEP-EQ hpos %u HSTART %u HSTOP %u B %u in (hdiw %u pgate %u vprev %u vlast %u vo %u): den_tick (in %u%u%u%u hdiw %u pgate %u vprev %u vlast %u), "
               "rule (in %u%u%u%u hdiw %u pgate %u vprev %u vlast %u)\n", hpos, hstart, hstop, B, hdiw, pgate, vprev, vlast, vo,
               g_win[0], g_win[1], g_win[2], g_win[3], g_d.den_hdiw, g_d.den_pgate, g_d.den_vprev, g_d.den_vlast,
               o.in[0], o.in[1], o.in[2], o.in[3], o.hdiw, o.pgate, o.vprev, o.vlast);
}

static void clock_all_states(unsigned hpos, unsigned hstart, unsigned hstop)
{
    unsigned s, vo;
    for (vo = 0u; vo < 2u; vo++) {
        for (s = 0u; s < ((hpos == 0u) ? 16u : 8u); s++) {
            one(hpos, hstart, hstop, s & 1u, (s >> 1) & 1u, (s >> 2) & 1u, (s >> 3) & 1u, vo);
        }
    }
}

/* PART B: the oracle's line state and its writes */
typedef struct { unsigned hdiw, pgate, vprev, vlast, diwstrt, diwstop; } lst_t;

static unsigned o_vopen(unsigned diwstrt, unsigned diwstop, unsigned vpos)
{
    unsigned vstart = (diwstrt >> 8) & 0xFFu;
    unsigned vstop = ((diwstop >> 8) & 0xFFu) | ((((diwstop >> 15) & 1u) ^ 1u) << 8);
    return (vpos >= vstart && vpos < vstop) ? 1u : 0u;
}

static uint32_t g_rng;
static unsigned rnd(unsigned n) { g_rng = g_rng * 1664525u + 1013904223u; return (unsigned)((g_rng >> 8) % n); }

/* one write after clock h, to the machine (den_apply_entry, the span's end) and to the oracle; returns 1 if a window input changed */
static int write_one(lst_t *o, unsigned *ws_until)
{
    am_den_entry_t e;
    unsigned k = rnd(6u);
    unsigned od = o->diwstrt, oe = o->diwstop, op = o->pgate;
    memset(&e, 0, sizeof e);
    e.kind = AM_DEN_KIND_REG; e.phase = AM_DEN_PHASE_CPU; e.words = 0xFFFFu;
    if (k == 0u) {          /* DIWSTRT: a new HSTART; VSTART on either side of the line */
        unsigned vs = rnd(2u) ? 0x10u : 0xF0u;
        e.select = AM_CHIPSET_CUSTOM_DIWSTRT; e.value = (uint16_t)((vs << 8) | rnd(256u)); o->diwstrt = e.value;
    } else if (k == 1u) {   /* DIWSTOP: a new HSTOP; VSTOP past the line or before it */
        unsigned vs = rnd(2u) ? 0x2Cu : 0x05u;
        e.select = AM_CHIPSET_CUSTOM_DIWSTOP; e.value = (uint16_t)((vs << 8) | rnd(256u)); o->diwstop = e.value;
    } else if (k == 2u || k == 3u) {   /* a BPL1DAT load (REG) or a landing: the gate opens */
        unsigned i;
        for (i = 0u; i < 6u; i++) g_rec.words[0][i] = (uint16_t)rnd(65536u);
        e.words = 0u;
        if (k == 2u) { e.select = AM_CHIPSET_CUSTOM_BPL1DAT; } else { e.kind = AM_DEN_KIND_LANDING; e.phase = AM_DEN_PHASE_ENGINE; }
        o->pgate = 1u;
    } else if (k == 4u) {   /* a reset (the machine's): the four bytes and the window's registers to 0 */
        e.kind = AM_DEN_KIND_RESET_MACHINE;
        o->hdiw = 0u; o->pgate = 0u; o->vprev = 0u; o->vlast = 0u; o->diwstrt = 0u; o->diwstop = 0u;
    } else {                /* a COLOR write: no window input */
        e.select = (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + rnd(32u)); e.value = (uint16_t)rnd(4096u);
    }
    den_apply_entry(&g_d, &g_rec, &e, ws_until);
    g_lwrites++;
    return (od != o->diwstrt || oe != o->diwstop || op != o->pgate || k == 4u) ? 1 : 0;
}

static void line(unsigned hstart, unsigned hstop, unsigned s, unsigned vo, int writes)
{
    unsigned v = vo ? V_OPEN : V_CLOSED;
    lst_t o;
    unsigned ws_until = 0u, ws_pair = 0u;   /* born invalid, as at den_replay_range's start */
    unsigned h, q, wat[3], nw = 0u, k, changed = 0u;
    o.hdiw = s & 1u; o.pgate = (s >> 1) & 1u; o.vprev = (s >> 2) & 1u; o.vlast = (s >> 3) & 1u;
    o.diwstrt = 0x4000u | hstart; o.diwstop = 0x2C00u | (hstop - 256u);
    memset(&g_d, 0, sizeof g_d);
    den_collide_rebuild(&g_d);
    g_d.den_hdiw = (uint8_t)o.hdiw; g_d.den_pgate = (uint8_t)o.pgate; g_d.den_vprev = (uint8_t)o.vprev; g_d.den_vlast = (uint8_t)o.vlast;
    g_d.diwstrt = (uint16_t)o.diwstrt; g_d.diwstop = (uint16_t)o.diwstop;
    if (writes) {
        g_rng = (hstart * 2654435761u) ^ (hstop * 40503u) ^ (s * 977u) ^ (vo * 131u) ^ (B * 7919u);
        nw = 1u + rnd(3u);
        for (k = 0u; k < nw; k++) wat[k] = rnd(227u);
    }
    for (h = 0u; h <= 226u; h++) {
        unsigned in[4], hs = o.diwstrt & 0xFFu, he = (o.diwstop & 0xFFu) + 256u, vop = o_vopen(o.diwstrt, o.diwstop, v), bad = 0u;
        int from_span = (h < ws_until);
        /* the oracle's clock */
        if (h == 0u) o.vprev = o.vlast;
        for (q = 0u; q < 4u; q++) {
            unsigned p = 2u * h + ((q >= 2u) ? 1u : 0u);
            unsigned c = (h == 0u) ? 454u + ((q >= 2u) ? 1u : 0u) : p;
            if (p == B && (q & 1u) == 0u) o.pgate = 0u;
            if (c == hs) { o.hdiw = 1u; o.pgate = 1u; }
            if (c == he) o.hdiw = 0u;
            in[q] = (((p < B) ? o.vprev : vop) && o.hdiw && o.pgate) ? 1u : 0u;
        }
        o.vlast = vop;
        /* the machine's clock */
        g_d.den_units = 0u;
        g_nwin = 0u;
        den_tick(&g_d, h, v, &ws_until, &ws_pair);
        g_lclocks++;
        if (g_nwin != 4u) {
            if (g_hook_bad++ < 5u) printf("  *** T-STEP-EQ B hook: fired %u times in one colour clock (want 4)\n", g_nwin);
            return;
        }
        for (q = 0u; q < 4u; q++) if (g_win[q] != in[q]) bad = 1u;
        if (g_d.den_hdiw != o.hdiw || g_d.den_pgate != o.pgate || g_d.den_vprev != o.vprev || g_d.den_vlast != o.vlast) bad = 1u;
        if (from_span) { g_lspan++; if (in[0] && in[3]) g_lspan_in++; else g_lspan_out++; }
        if (changed) g_lchanged++;   /* the clock right after a write that moved a window input while a span stood */
        changed = 0u;
        if (bad && g_bad++ < 10u)
            printf("  *** T-STEP-EQ B line HSTART %u HSTOP %u state %u vo %u writes %d, clock %u (%s): den_tick (in %u%u%u%u hdiw %u pgate %u vprev %u vlast %u), "
                   "rule (in %u%u%u%u hdiw %u pgate %u vprev %u vlast %u)\n", hstart, hstop, s, vo, writes, h, from_span ? "span" : "step 4",
                   g_win[0], g_win[1], g_win[2], g_win[3], g_d.den_hdiw, g_d.den_pgate, g_d.den_vprev, g_d.den_vlast,
                   in[0], in[1], in[2], in[3], o.hdiw, o.pgate, o.vprev, o.vlast);
        for (k = 0u; k < nw; k++) {
            if (wat[k] == h) {
                unsigned u0 = ws_until;
                int ch = write_one(&o, &ws_until);
                if (ch && u0 > h + 1u && ws_until == 0u) { g_lcut++; changed = 1u; }
            }
        }
    }
}

int main(int argc, char **argv)
{
    int full = (argc > 1 && strcmp(argv[1], "--full") == 0);
    unsigned hpos, hstart, hstop, i;
    uint16_t hs, he;
    int vopen;

    printf("R0580 T-STEP-EQ the machine tree, B = %u, %s grid: den_tick's period pairs and window span against the per-period rule\n", B, full ? "FULL" : "QUICK");
    memset(&g_d, 0, sizeof(g_d));
    den_collide_rebuild(&g_d);
    /* the harness's vertical lines, checked through den_window itself (as T-QUIET-EQ) */
    g_d.diwstrt = 0x4081u; g_d.diwstop = 0x2CC1u;
    den_window(&g_d, V_OPEN, &hs, &he, &vopen);
    if (!vopen) { printf("  *** T-STEP-EQ harness: line %u is not open\n", V_OPEN); g_vbad++; }
    den_window(&g_d, V_CLOSED, &hs, &he, &vopen);
    if (vopen) { printf("  *** T-STEP-EQ harness: line %u is not closed\n", V_CLOSED); g_vbad++; }

    for (hpos = 0u; hpos <= 227u; hpos++) {
        for (hstart = 0u; hstart <= 255u; hstart++) {
            if (full) {
                for (hstop = 256u; hstop <= 511u; hstop++) clock_all_states(hpos, hstart, hstop);
            } else {
                unsigned list[32], n = 0u, k;
                static const unsigned fixed[8] = { 256u, 257u, 453u, 454u, 455u, 456u, 510u, 511u };
                for (i = 0u; i < 8u; i++) list[n++] = fixed[i];
                for (i = 0u; i < 6u; i++) {
                    long x = 2L * (long)hpos - 2L + (long)i;
                    if (x >= 256L && x <= 511L) {
                        for (k = 0u; k < n && list[k] != (unsigned)x; k++) { }
                        if (k == n) list[n++] = (unsigned)x;
                    }
                }
                for (k = 0u; k < n; k++) clock_all_states(hpos, hstart, list[k]);
            }
        }
    }
    printf("  PART A colour clocks %llu: with an event %llu, without %llu (of which wholly in window %llu); wholly in %llu, wholly out %llu, mixed %llu\n",
           g_cases, g_ev, g_fast, g_fast_in, g_allin, g_allout, g_mixed);
    if (g_ev == 0u || g_fast == 0u || g_fast_in == 0u || g_mixed == 0u || g_allin == 0u || g_allout == 0u) {
        printf("  *** T-STEP-EQ non-vacuity: a class of clock was never seen (part A)\n");
        g_vbad++;
    }
    /* PART B */
    for (hstart = 0u; hstart <= 255u; hstart++) {
        for (hstop = 256u; hstop <= 511u; hstop++) {
            unsigned s, vo, w;
            static const unsigned fixed[8] = { 256u, 257u, 453u, 454u, 455u, 456u, 510u, 511u };
            int take = full || ((hstop - 256u) % 8u) == 0u;
            for (i = 0u; i < 8u; i++) if (hstop == fixed[i]) take = 1;
            if (!take) continue;
            for (s = 0u; s < 16u; s++) for (vo = 0u; vo < 2u; vo++) for (w = 0u; w < 2u; w++) line(hstart, hstop, s, vo, (int)w);
        }
    }
    printf("  PART B line clocks %llu: read from the span %llu (in window %llu, out %llu); writes %llu, of which moved a window input while a span stood %llu; "
           "clocks right after such a write %llu\n", g_lclocks, g_lspan, g_lspan_in, g_lspan_out, g_lwrites, g_lcut, g_lchanged);
    if (g_lspan_in == 0u || g_lspan_out == 0u || g_lcut == 0u || g_lchanged == 0u) {
        printf("  *** T-STEP-EQ non-vacuity: a class of clock was never seen (part B)\n");
        g_vbad++;
    }
    if (g_bad == 0u && g_hook_bad == 0u && g_vbad == 0u) {
        printf("  [PASS] T-STEP-EQ B = %u: every colour clock's four in_window values and the four bytes after it equal the per-period rule (part A %llu clocks, "
               "part B %llu clocks)\n", B, g_cases, g_lclocks);
        return 0;
    }
    printf("  [FAIL] T-STEP-EQ B = %u: %llu clocks differ, %llu hook failures, %llu harness failures\n", B, g_bad, g_hook_bad, g_vbad);
    return 1;
}
