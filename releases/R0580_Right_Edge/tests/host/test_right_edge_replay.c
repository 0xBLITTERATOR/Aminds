/*
 * R0580 Gate 3 round 2 - T-REPLAY-EQ (specs/right_edge.txt revision 5.3, RE-L.5 and 7.8; his answer of 2026-12-05, "ok a alleggerisci",
 * docs/gate4/risposte_costo.md).
 *
 * THE REPLAY LOOP'S PART OF THE WINDOW'S SPAN, AGAINST THE PER-PERIOD RULE. T-STEP-EQ (test_right_edge_step.c) proves den_tick and den_apply_entry
 * with the span carried as den_replay_range carries it; this test drives the machine's own entry point, am_denise_replay, so that what only
 * den_replay_range does is proven too: the span born invalid at every range and handed to every den_apply_entry of the range, and quiet runs
 * (den_quiet_run moves den_hdiw, den_pgate and den_vlast in closed form, T-QUIET-EQ) inside and across spans, which need no end of their own
 * (den_tick's header in am_denise.c). Records are generated (a deterministic generator,
 * seed printed): lines on either side of the vertical window, BPL1DAT loads (REG and LANDING, ENGINE and CPU phase) in bursts and gaps so that
 * the playfield goes quiet and loud, DIWSTRT and DIWSTOP writes, COLOR writes, sprite writes, and now and then a reset (the machine's or the
 * RESET instruction's, both of which end the span) - every kind of entry the replay applies.
 *
 * WHAT IS READ FROM THE REAL CODE. This file #includes src/machine/am_denise.c (a single translation unit, as T-STEP-EQ) and defines the engine
 * profile's two hooks before it, nothing else replaced: AM_ENGINE_PROF_BEGIN(DEN, 0u) before every ticked clock and (DEN, 3u) before every quiet
 * run (den_replay_range; the clock is read from den->cur_key, set just before each), and AM_ENGINE_PROF_BEGIN(DENCOL, in_window ? 1u : 0u),
 * den_tick's per-period hook. A ticked clock must fire DENCOL exactly four times. After each line, the four bytes, compared with the oracle's.
 *
 * THE ORACLE is the per-period rule of section 0 written out here (T-STEP-EQ's, the writes included: DIWSTRT / DIWSTOP set HSTART, HSTOP and the
 * vertical state, node0058's VSTOP bit 8; a load opens the gate; a reset zeroes the four bytes and the two registers), run over EVERY clock of the
 * line, the quiet ones included, in the replay's order (ENGINE entries of clock h, clock h, CPU entries of clock h); each TICKED clock's four
 * values are compared. The quiet clocks are not observed one by one (den_quiet_run emits one decision for its run, T-QUIET-EQ's); what this test
 * holds is that the state after a quiet run, and every clock ticked after it, is the rule's.
 *
 * NON-VACUITY, printed and asserted: ticked clocks read from a span... the test cannot see the span from outside, so it asserts what makes the
 * span matter: quiet runs, ticked clocks right after a quiet run that crossed an event of the window (HSTART's, HSTOP's or B's clock), DIW writes
 * inside a line, loads while the gate was closed, resets of both kinds; and ticked clocks in window and out.
 * Usage: test_right_edge_replay [--full]   (--quick default: 200,000 lines; --full: 2,000,000 lines, run once at Gate 3 and recorded)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_engine_profile.h"

#undef AM_ENGINE_PROF_BEGIN
#undef AM_ENGINE_PROF_END
struct am_denise;
static const struct am_denise *g_den_obs;
static unsigned g_ctx;              /* 0: a ticked clock; 3: a quiet run */
static unsigned g_h;                /* the clock the last DEN hook named */
static unsigned g_nwin;
static unsigned g_obs[228][4];
static unsigned char g_ticked[228];
static unsigned long long g_hook_bad;
static void t_prof_DEN(unsigned cls);
static void t_prof_DENCOL(unsigned cls)
{
    if (g_ctx != 0u) return;                       /* the quiet run's one decision for its run (T-QUIET-EQ's), not a period */
    if (g_nwin < 4u) g_obs[g_h][g_nwin] = cls;
    g_nwin++;
}
#define AM_ENGINE_PROF_BEGIN(id, cls_expr) t_prof_##id((unsigned)(cls_expr));
#define AM_ENGINE_PROF_END(id)

#include "am_denise.c"

static void t_prof_DEN(unsigned cls)
{
    if (g_ctx == 0u && g_nwin != 4u && g_ticked[g_h]) {
        if (g_hook_bad++ < 5u) printf("  *** T-REPLAY-EQ hook: clock %u fired DENCOL %u times (want 4)\n", g_h, g_nwin);
    }
    g_ctx = cls;
    g_h = (unsigned)((((const am_denise_t *)g_den_obs)->cur_key >> 8) & 0xFFu);
    g_nwin = 0u;
    if (cls == 0u) g_ticked[g_h] = 1u;
}

#define B ((unsigned)AM_DEN_PICTURE_END_P)

static am_denise_t g_d;
static am_den_record_t g_rec;
static uint32_t g_rng;
static unsigned rnd(unsigned n) { g_rng = g_rng * 1664525u + 1013904223u; return (unsigned)((g_rng >> 8) % n); }

typedef struct { unsigned hdiw, pgate, vprev, vlast, diwstrt, diwstop; } ost_t;
static ost_t o;

static unsigned o_vopen(unsigned diwstrt, unsigned diwstop, unsigned vpos)
{
    unsigned vstart = (diwstrt >> 8) & 0xFFu;
    unsigned vstop = ((diwstop >> 8) & 0xFFu) | ((((diwstop >> 15) & 1u) ^ 1u) << 8);
    return (vpos >= vstart && vpos < vstop) ? 1u : 0u;
}

static void o_apply(const am_den_entry_t *e)
{
    if (e->kind == AM_DEN_KIND_LANDING) { o.pgate = 1u; return; }
    if (e->kind == AM_DEN_KIND_RESET_MACHINE || e->kind == AM_DEN_KIND_RESET_INSTR) {
        o.hdiw = 0u; o.pgate = 0u; o.vprev = 0u; o.vlast = 0u; o.diwstrt = 0u; o.diwstop = 0u; return;
    }
    if (e->select == AM_CHIPSET_CUSTOM_DIWSTRT) o.diwstrt = e->value;
    else if (e->select == AM_CHIPSET_CUSTOM_DIWSTOP) o.diwstop = e->value;
    else if (e->select == AM_CHIPSET_CUSTOM_BPL1DAT) o.pgate = 1u;
}

static unsigned long long g_lines, g_ticks, g_quiet_runs, g_after_quiet_ev, g_bad, g_diw_mid, g_load_closed, g_resets, g_resets_instr, g_tin, g_tout;

/* one generated line: entries in key order, then the replay and the oracle */
static void one_line(uint64_t serial)
{
    unsigned h, q, n = 0u, k, vpos = rnd(2u) ? 100u : (rnd(2u) ? 30u : 290u);
    unsigned exp[227][4];
    unsigned char ev[227];
    unsigned mode = rnd(4u);   /* 0: loud (loads all along), 1: quiet with a burst, 2: quiet, 3: mixed */
    unsigned prev_ticked = 1u, quiet_crossed = 0u;
    memset(&g_rec, 0, offsetof(am_den_record_t, e));
    g_rec.serial = serial; g_rec.frame = (uint32_t)(serial / 313u); g_rec.vpos = (uint16_t)vpos; g_rec.first_hpos = 0u; g_rec.closed = 1u;
    for (h = 0u; h <= 226u && n + 4u < AM_DEN_ENTRY_CAP; h++) {
        unsigned ph;
        for (ph = 0u; ph < 2u; ph++) {
            unsigned r = rnd(1000u);
            am_den_entry_t *e = &g_rec.e[n];
            int load = (mode == 0u && (h % 4u) == ph * 2u) || (mode == 1u && h >= 60u && h < 70u && ph == 0u) || (mode == 3u && r < 60u);
            memset(e, 0, sizeof *e);
            e->hpos = (uint8_t)h; e->phase = ph ? AM_DEN_PHASE_CPU : AM_DEN_PHASE_ENGINE; e->words = 0xFFFFu; e->kind = AM_DEN_KIND_REG;
            if (load && g_rec.n_words < AM_DEN_WORDS_CAP) {
                for (k = 0u; k < 6u; k++) g_rec.words[g_rec.n_words][k] = (uint16_t)rnd(65536u);
                e->words = g_rec.n_words++;
                if (ph == 0u && rnd(2u)) e->kind = AM_DEN_KIND_LANDING; else e->select = AM_CHIPSET_CUSTOM_BPL1DAT;
                n++;
            } else if (r < 6u) {
                e->select = AM_CHIPSET_CUSTOM_DIWSTRT; e->value = (uint16_t)(((rnd(2u) ? 0x10u : 0xF0u) << 8) | rnd(256u)); n++;
            } else if (r < 12u) {
                e->select = AM_CHIPSET_CUSTOM_DIWSTOP; e->value = (uint16_t)(((rnd(2u) ? 0x2Cu : 0x05u) << 8) | rnd(256u)); n++;
            } else if (r < 30u) {
                e->select = (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + rnd(32u)); e->value = (uint16_t)rnd(4096u); n++;
            } else if (r < 32u) {
                e->select = (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + rnd(32u)); e->value = (uint16_t)rnd(65536u); n++;
            } else if (r == 999u && rnd(8u) == 0u) {
                e->kind = rnd(2u) ? AM_DEN_KIND_RESET_MACHINE : AM_DEN_KIND_RESET_INSTR; n++;   /* both resets end the span (den_apply_entry) */
            }
        }
    }
    g_rec.n = (uint16_t)n;
    /* the oracle over every clock */
    for (h = 0u, k = 0u; h <= 226u; h++) {
        unsigned hs, he, vop;
        while (k < n && g_rec.e[k].hpos == h && g_rec.e[k].phase == AM_DEN_PHASE_ENGINE) {
            if ((g_rec.e[k].select == AM_CHIPSET_CUSTOM_BPL1DAT || g_rec.e[k].kind == AM_DEN_KIND_LANDING) && o.pgate == 0u) g_load_closed++;
            if (g_rec.e[k].select == AM_CHIPSET_CUSTOM_DIWSTRT || g_rec.e[k].select == AM_CHIPSET_CUSTOM_DIWSTOP) g_diw_mid++;
            if (g_rec.e[k].kind == AM_DEN_KIND_RESET_MACHINE) g_resets++;
            if (g_rec.e[k].kind == AM_DEN_KIND_RESET_INSTR) g_resets_instr++;
            o_apply(&g_rec.e[k]); k++;
        }
        hs = o.diwstrt & 0xFFu; he = (o.diwstop & 0xFFu) + 256u; vop = o_vopen(o.diwstrt, o.diwstop, vpos);
        ev[h] = (unsigned char)(h == (hs >> 1) || h == (he >> 1) || h == (B >> 1));
        if (h == 0u) o.vprev = o.vlast;
        for (q = 0u; q < 4u; q++) {
            unsigned p = 2u * h + ((q >= 2u) ? 1u : 0u);
            unsigned c = (h == 0u) ? 454u + ((q >= 2u) ? 1u : 0u) : p;
            if (p == B && (q & 1u) == 0u) o.pgate = 0u;
            if (c == hs) { o.hdiw = 1u; o.pgate = 1u; }
            if (c == he) o.hdiw = 0u;
            exp[h][q] = (((p < B) ? o.vprev : vop) && o.hdiw && o.pgate) ? 1u : 0u;
        }
        o.vlast = vop;
        while (k < n && g_rec.e[k].hpos == h && g_rec.e[k].phase == AM_DEN_PHASE_CPU) {
            if ((g_rec.e[k].select == AM_CHIPSET_CUSTOM_BPL1DAT || g_rec.e[k].kind == AM_DEN_KIND_LANDING) && o.pgate == 0u) g_load_closed++;
            if (g_rec.e[k].select == AM_CHIPSET_CUSTOM_DIWSTRT || g_rec.e[k].select == AM_CHIPSET_CUSTOM_DIWSTOP) g_diw_mid++;
            if (g_rec.e[k].kind == AM_DEN_KIND_RESET_MACHINE) g_resets++;
            if (g_rec.e[k].kind == AM_DEN_KIND_RESET_INSTR) g_resets_instr++;
            o_apply(&g_rec.e[k]); k++;
        }
    }
    /* the machine */
    memset(g_ticked, 0, sizeof g_ticked);
    g_ctx = 3u; g_nwin = 4u;
    (void)am_denise_replay(&g_d, &g_rec);
    t_prof_DEN(3u);   /* closes the last clock's count */
    {
        am_display_line_t ln;
        while (am_denise_ring_peek(&g_d, &ln)) am_denise_ring_release(&g_d);
    }
    g_lines++;
    for (h = 0u; h <= 226u; h++) {
        if (!g_ticked[h]) {
            if (prev_ticked) quiet_crossed = 0u;
            if (ev[h]) quiet_crossed = 1u;
            prev_ticked = 0u;
            continue;
        }
        if (!prev_ticked) { g_quiet_runs++; if (quiet_crossed) g_after_quiet_ev++; }
        prev_ticked = 1u;
        g_ticks++;
        for (q = 0u; q < 4u; q++) {
            if (g_obs[h][q] != exp[h][q]) {
                if (g_bad++ < 10u) printf("  *** T-REPLAY-EQ line %llu (vpos %u, mode %u) clock %u period %u: Denise %u, rule %u\n", g_lines, vpos, mode, h, q, g_obs[h][q], exp[h][q]);
                break;
            }
        }
        if (exp[h][0] && exp[h][3]) g_tin++; else g_tout++;
    }
    if (g_d.den_hdiw != o.hdiw || g_d.den_pgate != o.pgate || g_d.den_vprev != o.vprev || g_d.den_vlast != o.vlast) {
        if (g_bad++ < 10u) printf("  *** T-REPLAY-EQ line %llu: the four bytes after the line (%u %u %u %u), rule (%u %u %u %u)\n", g_lines,
                                  g_d.den_hdiw, g_d.den_pgate, g_d.den_vprev, g_d.den_vlast, o.hdiw, o.pgate, o.vprev, o.vlast);
    }
}

int main(int argc, char **argv)
{
    int full = (argc > 1 && strcmp(argv[1], "--full") == 0);
    unsigned long long N = full ? 2000000ull : 200000ull, i;
    printf("R0580 T-REPLAY-EQ the machine tree, B = %u, %llu generated lines through am_denise_replay against the per-period rule (seed 580)\n", B, N);
    g_rng = 580u;
    if (am_denise_init(&g_d) != AM_OK) { printf("  [FAIL] T-REPLAY-EQ: am_denise_init\n"); return 1; }
    g_den_obs = (const struct am_denise *)&g_d;
    memset(&o, 0, sizeof o);
    o.diwstrt = g_d.diwstrt; o.diwstop = g_d.diwstop; o.hdiw = g_d.den_hdiw; o.pgate = g_d.den_pgate; o.vprev = g_d.den_vprev; o.vlast = g_d.den_vlast;
    for (i = 0u; i < N; i++) one_line(1000u + i);
    printf("  lines %llu, ticked clocks %llu (in window %llu, out %llu), quiet runs %llu (followed by a tick after crossing a window event %llu), "
           "DIW writes %llu, loads with the gate closed %llu, resets %llu (machine) and %llu (RESET instruction)\n", g_lines, g_ticks, g_tin, g_tout,
           g_quiet_runs, g_after_quiet_ev, g_diw_mid, g_load_closed, g_resets, g_resets_instr);
    if (g_ticks == 0u || g_tin == 0u || g_tout == 0u || g_quiet_runs == 0u || g_after_quiet_ev == 0u || g_diw_mid == 0u || g_load_closed == 0u || g_resets == 0u || g_resets_instr == 0u) {
        printf("  [FAIL] T-REPLAY-EQ non-vacuity: a class was never seen\n");
        return 1;
    }
    if (g_bad == 0u && g_hook_bad == 0u) {
        printf("  [PASS] T-REPLAY-EQ B = %u: every ticked clock's four in_window values and the four bytes after every line equal the per-period rule\n", B);
        return 0;
    }
    printf("  [FAIL] T-REPLAY-EQ B = %u: %llu differences, %llu hook failures\n", B, g_bad, g_hook_bad);
    return 1;
}
