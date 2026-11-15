/*
 * R0559 - T2, THE AUDIO DIFFERENTIAL HARNESS (ADR-0041 Amendment A1 D8 T2,
 * RATIFIED by Francesco 2026-11-15: "R0559 A1: ratifico; ordine audio; Q1 a;
 * Q2 a; Oracolo no; Q3 b". Q1 a makes this harness mandatory for Gate 4).
 *
 * ONE SOURCE, THREE BUILDS:
 *   - against aminds_machine (the candidate, A1): the exact counters are read
 *     through am_chipset_aud_percnt (D4, O7) and the draft's three invariants
 *     (D2) are asserted at every observation;
 *   - with R0559_TREE_REFERENCE, against aminds_reference (the Frozen
 *     Reference's chipset, whose aud_percnt is the model's value at every
 *     colour clock);
 *   - with R0559_PRE_A1, against the UNCHANGED machine (the tests-first run:
 *     the unchanged header has neither the accessor nor the two fields, so
 *     the counter is read directly and the invariants are not evaluated).
 * Each build writes a TRACE: every observation's record (below) is folded,
 * in order, into a running FNV-1a 64 chain, and the chain is written every
 * 256 colour clocks and at every seed's end. Two traces are equal byte for
 * byte (cmp) iff every observation's record was equal (up to a 64-bit hash
 * collision). run_audio_diff.sh runs the builds and compares them.
 *
 * THE RECORD (one per observation): a tag (tick, write, reset), the four
 * exact counters (accessor / field), aud_state, aud_dr, aud_dmasen,
 * aud_intreq2, aud_datpend, aud_lencnt, aud_ptr, aud_outbuf, aud_outsample,
 * aud_per, aud_vol, aud_dat, aud_lc, aud_len, aud_quiet, intreq, intena,
 * dmacon, adkcon, the IPL and dma_slot_taken.
 *
 * THE OBSERVATIONS: after every colour clock (am_chipset_tick), IMMEDIATELY
 * after every register write (am_chipset_custom_write: the write-then-barrier
 * window of D7.5), and immediately after every reset (am_chipset_reset, the
 * RESET instruction's chipset reset, mid-run).
 *
 * THE INVARIANTS, AS STATED (D2), in the candidate build only:
 *   (1) every skipped colour clock moves exactly one from left to debt; the
 *       only other changes are O1 (an evaluated clock: debt = 0, left set),
 *       O2/O3 (an AUDx or DMACON write: both 0) and O6 (reset: both 0); the
 *       sum debt + left is tracked from the last of O1, O2, O3, O6 and
 *       asserted at every observation, with the exact form of every change;
 *       every other register write changes neither field; an all-quiet clock
 *       (aud_quiet == 0x0F BEFORE the tick) leaves both unchanged (R3-C8);
 *   (2) while debt != 0 or left != 0, every non-quiet channel is in 010 or
 *       011 and its exact counter is at least left + 1;
 *   (3) a quiet channel's STORED counter equals its period register: this
 *       file is the one test admitted to name aud_percnt_stored (D6 (a),
 *       R3-C2), and only here.
 * Two D3 checks are asserted beside them (they are D3's text, not D2's): a
 * clock is skipped iff left was non-zero before it and hpos is outside the
 * slot window $0D..$13; an evaluated clock sets left to D3's formula on the
 * state it leaves.
 *
 * THE PROGRAMS. Family R (random): every seed starts with four channels
 * playing by DMA and a random program perturbs it - AUDxLC/LEN/PER/VOL/DAT,
 * DMACON (set and clear, biased to re-enable so that play is sustained),
 * ADKCON (all attach combinations, set and clear), INTREQ, INTENA, the
 * chipset reset - at densities from one write per colour clock to one per
 * 2,048; periods 0-5, 124-523, 124-65535, the full range; lengths 0, 1, 2, 3,
 * 4, 7, 16, 100 and random; AUDxDAT in direct mode (DMA off) included; the
 * storage view NULL now and then in one seed in ten only (dedicated seeds).
 * Family L (long gap, R3-C5): after setup (a channel of period 65,535 in an
 * output state, the others quiet or also at 65,535), NO AUDx or DMACON write
 * for more than 65,536 colour clocks (INTREQ, INTENA and ADKCON writes may
 * continue), then a random phase, then another gap; half of the seeds park
 * the beam outside the slot window (hpos $80, the clock not advanced: a
 * chipset ticked with a hand-built timing, which the model is defined for),
 * so that a debt of 65,534 accrues and is paid in ONE payment; the other
 * half run the real beam, whose slot window pays every line.
 * Family P (period 1; added 2026-11-15 by R0559's rework after the board
 * visit of 2026-11-15, Francesco's "Q1 a"; the research on branch
 * research-t10, c15c7539, docs/research/t10_spooky/findings.md): Spooky
 * Town's t = 10 state, in which about 79 fields run all four channels by DMA
 * at AUDxPER = 1, so every counter is always 1 and the horizon always 0 (no
 * clock is skipped; every clock runs the loop and the horizon pass). Three
 * seeds in four play all four channels at period 1 throughout; the fourth
 * plays a random non-empty mask of channels at period 1 and the others at a
 * period of 0-5 or 124-523, so that the counter-1 channel that ends the
 * horizon pass (P1: the pass stops when the horizon reaches 0) sits before,
 * between and after channels in other states. The beam is real, the storage
 * view present, and the writes are sparse and keep every masked channel at
 * period 1 (AUDxVOL, AUDxLEN, AUDxPER rewritten to the channel's own period,
 * AUDxDAT, DMACON re-enabling play, INTREQ, INTENA, ADKCON clearing the
 * attach bits); no reset, no attach. The record and the comparison are T2's;
 * P1 changes no value, so this family must read the same trace before and
 * after it (the Reference's).
 *
 * usage: test_audio_lazy_diff <R|L|P> <seed0> <nseeds> <cck_per_seed> <trace>
 * Exit 0 iff the run completed, no invariant was violated (candidate), and
 * the L family's coverage target holds (candidate): every seed completed a
 * full 65,534-clock horizon, and in the parked-beam seeds a debt of 65,534
 * was paid at once; and (every build) the P family's coverage target holds:
 * in every all-four seed, the colour clocks after which all four channels
 * are non-quiet in 010/011 with counter 1 (P1's path) are at least
 * nine in ten of the seed's colour clocks, and in every mixed seed P1's
 * early exit passes over a later non-quiet channel at least once.
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(R0559_TREE_REFERENCE) || defined(R0559_PRE_A1)
#define EXACT(c) (g_m.chipset.aud_percnt[(c)])
#define R0559_LAZY 0
#else
#define EXACT(c) am_chipset_aud_percnt(&g_m.chipset, (c))
#define R0559_LAZY 1
#endif

static am_machine_t g_m;
static am_timing_t g_clk;
static uint64_t g_rng;
static uint64_t g_h;                  /* the running chain of the current seed */
static FILE *g_out;

static uint32_t rnd(void)
{
    g_rng = g_rng * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(g_rng >> 33);
}
static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    while (n--) { h = (h ^ *b++) * 1099511628211ULL; }
    return h;
}

/* ---- coverage (every build computes the same; printed) ---- */
static uint64_t c_ticks, c_nq, c_out, c_dmast, c_ir, c_slot, c_null, c_writes, c_resets;
static uint64_t c_per[6], c_len[4], c_dat_direct, c_dma_off_out, c_arcs;
/* P1's path (the state an evaluated clock leaves, read through EXACT): every non-quiet channel in 010/011 with counter 1 (c_p1),
 * with all four non-quiet (c_p1_4), and the clocks on which the horizon pass, walked in channel order, reaches a counter-1 channel
 * before any channel that ends it otherwise AND a later non-quiet channel exists (c_p1_skip: P1's exit passes over work) */
static uint64_t c_p1, c_p1_4, c_p1_skip, seed_p1_4, seed_p1_skip;
static uint8_t  c_adk_seen[256];

/* ---- the candidate's invariant state ---- */
static uint64_t v_inv[6];             /* 0 inv1, 1 inv2, 2 inv3, 3 all-quiet, 4 D3 skip rule, 5 D3 horizon formula */
static uint32_t i_debt, i_left;       /* the fields at the previous observation */
static uint64_t i_sum;                /* debt + left at the last O1/O2/O3/O6 */
static uint64_t n_reset_mid, n_full_h, max_paid, max_left, max_debt, n_paid_65534;
static int64_t  h_start;              /* the clock an O1 set left = 65,534, or -1 */
static uint64_t seed_full_h, seed_paid_65534;
#if !R0559_LAZY
static void unused_in_this_tree(void)
{
    (void)v_inv; (void)i_debt; (void)i_left; (void)i_sum; (void)n_reset_mid; (void)n_full_h; (void)max_paid;
    (void)max_left; (void)max_debt; (void)n_paid_65534; (void)h_start; (void)seed_full_h; (void)seed_paid_65534;
}
#endif

/* one observation: the record, folded into the chain */
static void observe(char tag)
{
    const am_chipset_t *c = &g_m.chipset;
    uint16_t e[4];
    unsigned q;

    for (q = 0u; q < 4u; q++) { e[q] = EXACT(q); }
    g_h = fnv(g_h, &tag, 1);
    g_h = fnv(g_h, e, sizeof e);
    g_h = fnv(g_h, c->aud_state, sizeof c->aud_state);
    g_h = fnv(g_h, c->aud_dr, sizeof c->aud_dr);
    g_h = fnv(g_h, c->aud_dmasen, sizeof c->aud_dmasen);
    g_h = fnv(g_h, c->aud_intreq2, sizeof c->aud_intreq2);
    g_h = fnv(g_h, c->aud_datpend, sizeof c->aud_datpend);
    g_h = fnv(g_h, c->aud_lencnt, sizeof c->aud_lencnt);
    g_h = fnv(g_h, c->aud_ptr, sizeof c->aud_ptr);
    g_h = fnv(g_h, c->aud_outbuf, sizeof c->aud_outbuf);
    g_h = fnv(g_h, c->aud_outsample, sizeof c->aud_outsample);
    g_h = fnv(g_h, c->aud_per, sizeof c->aud_per);
    g_h = fnv(g_h, c->aud_vol, sizeof c->aud_vol);
    g_h = fnv(g_h, c->aud_dat, sizeof c->aud_dat);
    g_h = fnv(g_h, c->aud_lc, sizeof c->aud_lc);
    g_h = fnv(g_h, c->aud_len, sizeof c->aud_len);
    g_h = fnv(g_h, &c->aud_quiet, sizeof c->aud_quiet);
    g_h = fnv(g_h, &c->intreq, sizeof c->intreq);
    g_h = fnv(g_h, &c->intena, sizeof c->intena);
    g_h = fnv(g_h, &c->dmacon, sizeof c->dmacon);
    g_h = fnv(g_h, &c->adkcon, sizeof c->adkcon);
    g_h = fnv(g_h, &c->ipl, sizeof c->ipl);
    g_h = fnv(g_h, &c->dma_slot_taken, sizeof c->dma_slot_taken);
#if R0559_LAZY
    /* (2) while debt or left is non-zero: every non-quiet channel in 010/011, exact counter >= left + 1 */
    if (c->aud_lazy_debt != 0u || c->aud_lazy_left != 0u) {
        for (q = 0u; q < 4u; q++) {
            if ((c->aud_quiet & (1u << q)) == 0u) {
                if (!(c->aud_state[q] == (uint8_t)AM_CHIPSET_AUD_OUT_HI || c->aud_state[q] == (uint8_t)AM_CHIPSET_AUD_OUT_LO)
                        || (uint32_t)e[q] < c->aud_lazy_left + 1u) {
                    v_inv[1]++;
                }
            }
        }
    }
    /* (3) a quiet channel's STORED counter equals its period register (the one admitted reader, D6 (a)) */
    for (q = 0u; q < 4u; q++) {
        if ((c->aud_quiet & (1u << q)) != 0u && c->aud_percnt_stored[q] != c->aud_per[q]) { v_inv[2]++; }
    }
    if (c->aud_lazy_left > max_left) { max_left = c->aud_lazy_left; }
    if (c->aud_lazy_debt > max_debt) { max_debt = c->aud_lazy_debt; }
#endif
}

#if R0559_LAZY
/* D3's horizon on the state an evaluated clock leaves */
static uint32_t d3_left(void)
{
    const am_chipset_t *c = &g_m.chipset;
    uint32_t m = UINT32_MAX;
    unsigned q;
    for (q = 0u; q < 4u; q++) {
        if ((c->aud_quiet & (1u << q)) != 0u) { continue; }
        if (!(c->aud_state[q] == (uint8_t)AM_CHIPSET_AUD_OUT_HI || c->aud_state[q] == (uint8_t)AM_CHIPSET_AUD_OUT_LO)
                || c->aud_percnt_stored[q] == 0u) {
            return 0u;
        }
        if (c->aud_percnt_stored[q] < m) { m = c->aud_percnt_stored[q]; }
    }
    return (m == UINT32_MAX) ? 0u : m - 1u;
}
/* invariant (1) as stated, at an observation. kind: 'T' a tick, 'P' an AUDx/DMACON write (O2/O3), 'W' any other write, 'R' a reset (O6) */
static void inv1(char kind, int allq_before, uint32_t left_before, uint16_t hpos, uint64_t k)
{
    uint32_t d = g_m.chipset.aud_lazy_debt, l = g_m.chipset.aud_lazy_left;
    if (kind == 'P' || kind == 'R') {
        if (d != 0u || l != 0u) { v_inv[0]++; }
        i_sum = 0u; h_start = -1;
    } else if (kind == 'W') {
        if (d != i_debt || l != i_left) { v_inv[0]++; }
    } else if (allq_before) {
        if (d != i_debt || l != i_left) { v_inv[3]++; }        /* R3-C8 */
    } else {
        int in_window = (unsigned)((unsigned)hpos - (unsigned)AM_CHIPSET_AUD_SLOT0) <= 2u * (4u - 1u);
        int skip_expected = (left_before != 0u) && !in_window;
        if (d == 0u) {                                           /* O1: paid, left set */
            if (skip_expected) { v_inv[4]++; }
            if (l != d3_left()) { v_inv[5]++; }
            if (i_debt > max_paid) { max_paid = i_debt; }
            if (i_debt == 65534u) { n_paid_65534++; seed_paid_65534++; }
            i_sum = l;
            if (l == 65534u && h_start < 0) { h_start = (int64_t)k; }
        } else {                                                 /* a skipped clock: exactly one moved */
            if (!skip_expected) { v_inv[4]++; }
            if (!(d == i_debt + 1u && l + 1u == i_left)) { v_inv[0]++; }
            if ((uint64_t)d + l != i_sum) { v_inv[0]++; }
        }
        if (h_start >= 0 && (int64_t)k - h_start >= 65535) { n_full_h++; seed_full_h++; h_start = -1; }
    }
    i_debt = d; i_left = l;
}
#endif

static void wr(uint8_t reg, uint16_t v)
{
    int pays = (reg == (uint8_t)AM_CHIPSET_CUSTOM_DMACON)
            || (reg >= (uint8_t)AM_CHIPSET_CUSTOM_AUD0LCH && reg < (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 24u));
    c_writes++;
    (void)am_chipset_custom_write(&g_m.chipset, reg, v);
    observe('W');
#if R0559_LAZY
    inv1(pays ? 'P' : 'W', 0, 0u, 0u, 0u);
#else
    (void)pays;
#endif
}

static void chip_reset(void)
{
#if R0559_LAZY
    if (g_m.chipset.aud_lazy_debt + g_m.chipset.aud_lazy_left != 0u) { n_reset_mid++; }
#endif
    c_resets++;
    (void)am_chipset_reset(&g_m.chipset);
    observe('R');
#if R0559_LAZY
    inv1('R', 0, 0u, 0u, 0u);
#endif
}

static void tick(int parked, int null_storage, uint64_t k)
{
    const am_chipset_t *c = &g_m.chipset;
    int allq = (c->aud_quiet == 0x0Fu);
    unsigned q;
#if R0559_LAZY
    uint32_t left_before = c->aud_lazy_left;
#endif
    uint8_t st_before[4];
    memcpy(st_before, c->aud_state, sizeof st_before);
    if (!parked) { (void)am_timing_tick(&g_clk); }
    (void)am_chipset_tick(&g_m.chipset, &g_clk, null_storage ? NULL : &g_m.memory);
    observe('T');
#if R0559_LAZY
    inv1('T', allq, left_before, g_clk.hpos, k);
#else
    (void)allq; (void)k;
#endif
    c_ticks++;
    if (null_storage) { c_null++; }
    if (c->aud_quiet != 0x0Fu) { c_nq++; }
    {
        int o = 0, d = 0;
        for (q = 0u; q < 4u; q++) {
            if (c->aud_state[q] == 2u || c->aud_state[q] == 3u) { o = 1; }
            if (c->aud_state[q] == 1u || c->aud_state[q] == 5u) { d = 1; }
            if (c->aud_state[q] != st_before[q]) { c_arcs++; }
        }
        if (o) { c_out++; }
        if (d) { c_dmast++; }
        if (o) { c_adk_seen[c->adkcon & 0xFFu] = 1u; }
    }
    if ((c->intreq & 0x0780u) != 0u) { c_ir++; }
    if (c->dma_slot_taken) { c_slot++; }
    {
        unsigned nq = 0u, all1 = 1u, walk_done = 0u, hit = 0u;
        for (q = 0u; q < 4u; q++) {
            if ((c->aud_quiet & (1u << q)) != 0u) { continue; }
            nq++;
            {
                int out = (c->aud_state[q] == (uint8_t)AM_CHIPSET_AUD_OUT_HI || c->aud_state[q] == (uint8_t)AM_CHIPSET_AUD_OUT_LO);
                uint16_t e = EXACT(q);
                if (!(out && e == 1u)) { all1 = 0u; }
                if (!walk_done) {
                    if (!out || e == 0u) { walk_done = 1u; }          /* the pass ends by its other branch */
                    else if (e == 1u) { walk_done = 1u; hit = 1u; }   /* P1's exit */
                } else if (hit == 1u) {
                    hit = 2u;                                        /* a later non-quiet channel the exit passes over */
                }
            }
        }
        if (nq != 0u && all1) { c_p1++; if (nq == 4u) { c_p1_4++; seed_p1_4++; } }
        if (hit == 2u) { c_p1_skip++; seed_p1_skip++; }
    }
}

static void emit(uint32_t s, uint64_t k)
{
    fprintf(g_out, "%u %llu %016llx\n", s, (unsigned long long)k, (unsigned long long)g_h);
}

static uint16_t pick_period(uint32_t fam)
{
    uint32_t q = rnd() % 10u;
    switch (fam) {
    case 0u: return (uint16_t)(124u + rnd() % 400u);
    case 1u: return (uint16_t)(rnd() % 6u);
    case 2u: return (uint16_t)rnd();
    case 3u: return (uint16_t)(124u + rnd() % (65536u - 124u));
    default: return (q < 4u) ? (uint16_t)(124u + rnd() % 200u) : (q < 7u) ? (uint16_t)(rnd() % 130u) : (uint16_t)rnd();
    }
}
static void count_period(uint16_t p)
{
    if (p <= 3u) { c_per[p]++; } else if (p < 124u) { c_per[4]++; } else { c_per[5]++; }
}

/* one random write of family R (or of the random phase of L) */
static void random_write(uint32_t perset, int gap)
{
    unsigned x = rnd() % 4u;
    uint32_t r = rnd() % 100u;
    if (gap) { r = 78u + rnd() % 22u; }      /* L's gap: ADKCON, INTREQ, INTENA only (gap 2: a parking seed's, ADKCON never attaching channel 0) */
    if (r < 14u) {
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * x), (uint16_t)(rnd() & 1u));
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 1u + 6u * x), (uint16_t)(0x1000u + (rnd() % 0x1800u)));
    } else if (r < 26u) {
        static const uint16_t lens[] = { 0u, 1u, 2u, 3u, 4u, 7u, 16u, 100u };
        uint16_t l = (rnd() % 9u == 0u) ? (uint16_t)rnd() : lens[rnd() % 8u];
        c_len[l <= 2u ? l : 3u]++;
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 2u + 6u * x), l);
    } else if (r < 42u) {
        uint16_t p = pick_period((rnd() % 4u) == 0u ? perset : 0u);   /* the seed's family one write in four: play stays sustained */
        count_period(p);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u + 6u * x), p);
    } else if (r < 50u) {
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u + 6u * x), (uint16_t)(rnd() & 0x7Fu));
    } else if (r < 62u) {
        if ((g_m.chipset.dmacon & (uint16_t)(AM_CHIPSET_DMACON_AUD0 << x)) == 0u
                || (g_m.chipset.dmacon & AM_CHIPSET_DMACON_DMAEN) == 0u) { c_dat_direct++; }
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 5u + 6u * x), (uint16_t)rnd());
    } else if (r < 78u) {
        uint16_t bits = (uint16_t)((rnd() & 1u) ? AM_CHIPSET_DMACON_DMAEN : 0u);
        unsigned c, set = (rnd() % 3u) != 0u;
        for (c = 0u; c < 4u; c++) { if (rnd() & 1u) { bits = (uint16_t)(bits | (AM_CHIPSET_DMACON_AUD0 << c)); } }
        if ((rnd() % 8u) != 0u) { bits = (uint16_t)(AM_CHIPSET_DMACON_DMAEN | 0x000Fu); set = 1u; }   /* sustained play */
        if (!set) {
            for (c = 0u; c < 4u; c++) {
                if ((bits & (AM_CHIPSET_DMACON_AUD0 << c)) != 0u
                        && (g_m.chipset.aud_state[c] == 2u || g_m.chipset.aud_state[c] == 3u)) { c_dma_off_out++; }
            }
        }
        wr((uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)((set ? 0x8000u : 0u) | bits));
    } else if (r < 86u) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(((rnd() & 1u) ? 0x8000u : 0u) | (rnd() & (gap == 2 ? 0x00EEu : 0x00FFu))));
    } else if (r < 94u) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_INTREQ,
           (uint16_t)(((rnd() % 5u == 0u) ? 0x8000u : 0u) | (AM_CHIPSET_INT_AUD0 << x) | (rnd() & 0x0780u)));
    } else {
        wr((uint8_t)AM_CHIPSET_CUSTOM_INTENA, (uint16_t)(0x8000u | 0x4000u | (rnd() & 0x0780u)));
    }
}

static void play_four(int long_gap)
{
    unsigned c;
    for (c = 0u; c < 4u; c++) {
        uint16_t p;
        if (long_gap) {
            if (c != 0u) { continue; }            /* the gap's one channel; the others stay quiet (a 65,534 horizon needs one minimum) */
            p = 65535u;
        } else {
            p = pick_period(0u);                                               /* sustained play at an audible rate, 124-523 */
        }
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * c), 0u);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 1u + 6u * c), (uint16_t)(0x1000u + 0x400u * c));
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 2u + 6u * c), (uint16_t)(2u + rnd() % 30u));
        count_period(p);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u + 6u * c), p);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u + 6u * c), 64u);
    }
    if (!long_gap && (rnd() % 2u) == 0u) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(0x8000u | (rnd() & 0x00FFu)));
    }
    if (long_gap) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(AM_CHIPSET_DMACON_AUD0 << 1 | AM_CHIPSET_DMACON_AUD0 << 2 | AM_CHIPSET_DMACON_AUD0 << 3));   /* CLR: channels 1-3 off */
        wr((uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_AUD0));
    } else {
        wr((uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | 0x000Fu));
    }
}

/* family P: one sparse write that keeps every masked channel at period 1 (p[x] is channel x's own period) */
static void p_write(const uint16_t *p)
{
    unsigned x = rnd() % 4u;
    uint32_t r = rnd() % 100u;
    if (r < 20u) {
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u + 6u * x), (uint16_t)(rnd() & 0x7Fu));
    } else if (r < 32u) {
        static const uint16_t lens[] = { 1u, 2u, 3u, 4u, 7u, 16u, 100u };
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 2u + 6u * x), lens[rnd() % 7u]);
    } else if (r < 50u) {
        count_period(p[x]);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u + 6u * x), p[x]);
    } else if (r < 56u) {
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 5u + 6u * x), (uint16_t)rnd());
    } else if (r < 66u) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | 0x000Fu));
    } else if (r < 80u) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_INTREQ,
           (uint16_t)(((rnd() % 5u == 0u) ? 0x8000u : 0u) | (AM_CHIPSET_INT_AUD0 << x) | (rnd() & 0x0780u)));
    } else if (r < 92u) {
        wr((uint8_t)AM_CHIPSET_CUSTOM_INTENA, (uint16_t)(0x8000u | 0x4000u | (rnd() & 0x0780u)));
    } else {
        wr((uint8_t)AM_CHIPSET_CUSTOM_ADKCON, 0x00FFu);                  /* CLR every attach bit: no attach in this family */
    }
}
/* family P: four channels played by DMA, channel x at period p[x] */
static void play_p(const uint16_t *p)
{
    unsigned c;
    wr((uint8_t)AM_CHIPSET_CUSTOM_ADKCON, 0x00FFu);
    for (c = 0u; c < 4u; c++) {
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * c), 0u);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 1u + 6u * c), (uint16_t)(0x1000u + 0x400u * c));
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 2u + 6u * c), (uint16_t)(2u + rnd() % 30u));
        count_period(p[c]);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u + 6u * c), p[c]);
        wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u + 6u * c), 64u);
    }
    wr((uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | 0x000Fu));
}

int main(int argc, char **argv)
{
    uint32_t seed0, nseeds, ncck, s;
    char fam;
    uint64_t grand = 1469598103934665603ULL, fail_seeds = 0u, p_fail_seeds = 0u;
    unsigned i, adk_n = 0u;
    int bad = 0;

    if (argc < 6 || (argv[1][0] != 'R' && argv[1][0] != 'L' && argv[1][0] != 'P')) {
        fprintf(stderr, "usage: %s <R|L|P> <seed0> <nseeds> <cck_per_seed> <trace>\n", argv[0]);
        return 2;
    }
    fam = argv[1][0];
    seed0 = (uint32_t)strtoul(argv[2], NULL, 10);
    nseeds = (uint32_t)strtoul(argv[3], NULL, 10);
    ncck = (uint32_t)strtoul(argv[4], NULL, 10);
    g_out = fopen(argv[5], "w");
    if (g_out == NULL) { return 2; }
    for (s = 0u; s < nseeds; s++) {
        uint32_t density, perset, k, seed = seed0 + s;
        int parks = 0, parked = 0, null_seed = (fam == 'R') && (seed % 10u) == 9u;
        uint64_t gap_until = 0u, next_gap = 0u;
        uint16_t pp[4] = { 1u, 1u, 1u, 1u };
        int p_all4 = 0;

        g_h = 1469598103934665603ULL;
        g_rng = 0x9E3779B97F4A7C15ULL ^ ((uint64_t)seed * 0xD1B54A32D192ED03ULL) ^ (fam == 'L' ? 0x5555ULL : fam == 'P' ? 0xAAAAULL : 0ULL);
        (void)rnd(); (void)rnd();
        memset(&g_m, 0, sizeof g_m);
        if (am_machine_init(&g_m) != AM_OK) { return 3; }
        if (am_timing_init(&g_clk, am_machine_profile_a500_pal.video_standard) != AM_OK) { return 3; }
#if R0559_LAZY
        i_debt = 0u; i_left = 0u; i_sum = 0u; h_start = -1; seed_full_h = 0u; seed_paid_65534 = 0u;
#endif
        seed_p1_4 = 0u; seed_p1_skip = 0u;
        for (i = 0u; i < 0x2000u; i += 2u) { (void)am_memory_storage_write16(&g_m.memory, 0x1000u + i, (uint16_t)rnd()); }
        perset = rnd() % 5u;
        if (fam == 'L') {
            parks = (seed % 2u) == 1u;
            play_four(1);
            if (parks) { wr((uint8_t)AM_CHIPSET_CUSTOM_ADKCON, 0x0011u); }    /* CLR USE0V1|USE0P1: no attach delivery from channel 0 */
            gap_until = (parks ? 140000u : 70000u) + rnd() % 70000u;
            density = 1u << (4u + rnd() % 8u);
        } else if (fam == 'P') {
            p_all4 = (seed % 4u) != 0u;
            if (!p_all4) {
                unsigned c, mask = 1u + rnd() % 15u;
                for (c = 0u; c < 4u; c++) {
                    pp[c] = ((mask >> c) & 1u) ? 1u : pick_period((rnd() & 1u) ? 1u : 0u);
                }
            }
            play_p(pp);
            density = 1u << (6u + rnd() % 8u);
        } else {
            play_four(0);
            density = 1u << (rnd() % 12u);
        }
        for (k = 0u; k < ncck; k++) {
            int in_gap = (fam == 'L') && (uint64_t)k < gap_until;
            if (fam == 'L' && !in_gap && next_gap == 0u) {
                next_gap = (uint64_t)k + 20000u + rnd() % 100000u;
            }
            if (fam == 'L' && next_gap != 0u && (uint64_t)k == next_gap) {
                /* a second gap: re-arm a 65,535 channel, then no AUDx/DMACON write for more than 65,536 clocks */
                play_four(1);
                if (parks) { wr((uint8_t)AM_CHIPSET_CUSTOM_ADKCON, 0x0011u); }
                gap_until = (uint64_t)k + (parks ? 140000u : 70000u) + rnd() % 70000u;
                next_gap = 0u;
                in_gap = 1;
            }
            /* a parking seed parks the beam at hpos $80 inside a gap, once channel 0 is in an output state (the DMA has delivered:
             * a parked beam never reaches the slot window), and un-parks it when the gap ends */
            if (parks && in_gap && !parked && g_clk.hpos == 0x80u
                    && (g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI || g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_LO)) {
                parked = 1;
            }
            if (parked && !in_gap) { parked = 0; }
            if (fam == 'P') {
                if (rnd() % density == 0u) { p_write(pp); }
                tick(0, 0, (uint64_t)k);
                if ((k & 0xFFu) == 0xFFu) { emit(seed, k); }
                continue;
            }
            if (rnd() % density == 0u) { random_write(perset, in_gap ? (parks ? 2 : 1) : 0); }
            if (!in_gap && rnd() % 40000u == 0u) { chip_reset(); }
            tick(parked, null_seed && (rnd() % 4000u == 0u), (uint64_t)k);
            if ((k & 0xFFu) == 0xFFu) { emit(seed, k); }
        }
        fprintf(g_out, "SEED %u END %016llx\n", seed, (unsigned long long)g_h);
        grand = fnv(grand, &g_h, sizeof g_h);
        if (fam == 'P' && ((p_all4 && seed_p1_4 * 10u < (uint64_t)ncck * 9u) || (!p_all4 && seed_p1_skip == 0u))) {
            p_fail_seeds++;
            printf("  [FAIL] P seed %u (%s): clocks on P1's path with all four channels %llu of %u; clocks on which P1's exit passes over a later channel %llu\n",
                   seed, p_all4 ? "all four at period 1" : "mixed", (unsigned long long)seed_p1_4, ncck, (unsigned long long)seed_p1_skip);
        }
#if R0559_LAZY
        if (fam == 'L' && (seed_full_h == 0u || (parked && seed_paid_65534 == 0u))) {
            fail_seeds++;
            printf("  [FAIL] L seed %u: full 65,534-clock horizons %llu, debts of 65,534 paid at once %llu (%s beam)\n", seed,
                   (unsigned long long)seed_full_h, (unsigned long long)seed_paid_65534, parked ? "parked" : "real");
        }
#endif
    }
    fprintf(g_out, "GRAND %016llx\n", (unsigned long long)grand);
    fclose(g_out);
    for (i = 0u; i < 256u; i++) { adk_n += c_adk_seen[i]; }
    printf("tree: %s; family %c, seeds %u..%u, %u colour clocks each\n",
#if defined(R0559_TREE_REFERENCE)
           "the Frozen Reference",
#elif defined(R0559_PRE_A1)
           "the unchanged machine (pre-A1)",
#else
           "the machine (A1)",
#endif
           fam, seed0, seed0 + nseeds - 1u, ncck);
    printf("grand %016llx\n", (unsigned long long)grand);
    printf("coverage: ticks %llu; non-quiet %llu; a channel in 010/011 %llu; in 001/101 %llu; audio INTREQ set %llu; audio slots claimed %llu; "
           "NULL storage ticks %llu; channel state changes %llu\n",
           (unsigned long long)c_ticks, (unsigned long long)c_nq, (unsigned long long)c_out, (unsigned long long)c_dmast,
           (unsigned long long)c_ir, (unsigned long long)c_slot, (unsigned long long)c_null, (unsigned long long)c_arcs);
    printf("coverage: writes %llu; resets %llu; AUDxPER written 0:%llu 1:%llu 2:%llu 3:%llu 4-123:%llu 124-65535:%llu; AUDxLEN 0:%llu 1:%llu 2:%llu 3+:%llu; "
           "AUDxDAT with the channel's DMA off %llu; DMA cleared mid-output %llu; ADKCON low bytes seen with a channel in output %u of 256\n",
           (unsigned long long)c_writes, (unsigned long long)c_resets,
           (unsigned long long)c_per[0], (unsigned long long)c_per[1], (unsigned long long)c_per[2], (unsigned long long)c_per[3],
           (unsigned long long)c_per[4], (unsigned long long)c_per[5],
           (unsigned long long)c_len[0], (unsigned long long)c_len[1], (unsigned long long)c_len[2], (unsigned long long)c_len[3],
           (unsigned long long)c_dat_direct, (unsigned long long)c_dma_off_out, adk_n);
    printf("coverage: P1's path: clocks after which every non-quiet channel is in 010/011 with counter 1 %llu (all four non-quiet %llu); "
           "clocks on which P1's exit passes over a later non-quiet channel %llu\n",
           (unsigned long long)c_p1, (unsigned long long)c_p1_4, (unsigned long long)c_p1_skip);
    if (p_fail_seeds != 0u) { bad = 1; printf("R0559 T2 P FAMILY COVERAGE: FAIL (%llu seeds)\n", (unsigned long long)p_fail_seeds); }
#if R0559_LAZY
    printf("lazy: max left observed %llu; max debt observed %llu; largest debt paid at one O1 %llu; debts of 65,534 paid at once %llu; "
           "full 65,534-clock horizons %llu; resets with debt + left > 0: %llu\n",
           (unsigned long long)max_left, (unsigned long long)max_debt, (unsigned long long)max_paid,
           (unsigned long long)n_paid_65534, (unsigned long long)n_full_h, (unsigned long long)n_reset_mid);
    printf("invariant violations: (1) %llu, (2) %llu, (3) %llu, all-quiet clock %llu, D3 skip rule %llu, D3 horizon formula %llu\n",
           (unsigned long long)v_inv[0], (unsigned long long)v_inv[1], (unsigned long long)v_inv[2],
           (unsigned long long)v_inv[3], (unsigned long long)v_inv[4], (unsigned long long)v_inv[5]);
    for (i = 0u; i < 6u; i++) { if (v_inv[i] != 0u) { bad = 1; } }
    if (fail_seeds != 0u) { bad = 1; }
    printf("%s\n", bad ? "R0559 T2 CANDIDATE: FAIL" : "R0559 T2 CANDIDATE: invariants hold");
#else
    (void)fail_seeds;
    (void)unused_in_this_tree;
#endif
    return bad ? 1 : 0;
}
