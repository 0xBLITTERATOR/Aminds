/* R0559 Gate 0 scratch harness (NOT repository tooling; the release's T2 is specified in the draft ADR's D8): a differential test of the audio engine.
 * One source, built twice: against aminds_machine (the candidate, -DR0559_LAZY: the exact counters are read through am_chipset_aud_percnt) and against aminds_reference (the stepping
 * engine, the Frozen Reference's chipset). A seeded random program of audio-register, DMACON, ADKCON, INTREQ and INTENA writes at random colour clocks
 * drives a bare chipset + clock + a machine's memory (the audio DMA fetches from chip RAM); at EVERY colour clock a digest of every non-deferred audio
 * field plus the interrupt and slot state is written to the trace; the exact counters (the accessor in the candidate) are observed after every register write, after every reset and after every colour clock, and the draft's
 * three invariants are asserted at each observation. The two traces are compared with cmp.
 * usage: audio_diff <seed0> <nseeds> <cck_per_seed> <out-trace>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"

static am_machine_t m;
static uint64_t rng;
static uint64_t cov_out, cov_dma, cov_ir, cov_slot, cov_ticks, cov_nq;
static uint32_t rnd(void) { rng = rng * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(rng >> 33); }
static uint64_t fnv(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) h = (h ^ *b++) * 1099511628211ULL; return h; }

#ifdef R0559_LAZY
#define EXACT(c) am_chipset_aud_percnt(&m.chipset, (c))
#else
#define EXACT(c) (m.chipset.aud_percnt[(c)])
#endif
static uint64_t H;           /* the running trace hash of the current seed */
static uint64_t viol, vi[6];        /* invariant violations (lazy build only) */
static uint64_t prev_sum, prev_debt; static int have_prev;
static uint32_t l_debt, l_left; static uint64_t ev_sum;
static uint64_t n_reset, n_reset_mid, n_quiet_ticks;
/* invariant 1 AS STATED in the draft (revision 3): every skipped colour clock moves exactly one from left to debt; the only other changes to either field are
 * O1 (an evaluated clock: debt = 0, left recomputed), O2 and O3 (an AUDx or DMACON write: both 0) and O6 (a reset: both 0); hence between two consecutive
 * events among O1, O2, O3, O6 the sum debt + left is constant. kind: 0 after a tick, 1 after an AUDx/DMACON write, 2 after any other write, 3 after a reset. */
static void inv1(int kind)
{
#ifdef R0559_LAZY
    uint32_t d = m.chipset.aud_lazy_debt, l = m.chipset.aud_lazy_left; uint64_t sum = (uint64_t)d + l;
    if (kind == 1 || kind == 3) { if (d != 0u || l != 0u) { viol++; vi[3]++; } ev_sum = 0; }
    else if (kind == 2) { if (d != l_debt || l != l_left) { viol++; vi[3]++; } }
    else if (d == 0u) { ev_sum = sum; }                                   /* O1 (or an all-quiet clock: both 0) */
    else { if (!(d == l_debt + 1u && l + 1u == l_left)) { viol++; vi[3]++; } if (sum != ev_sum) { viol++; vi[3]++; } }
    l_debt = d; l_left = l;
#else
    (void)kind;
#endif
}
/* the exact audio state an observer could read at this instant: every deferred counter through the accessor, plus every non-deferred field */
static void observe(void)
{
    const am_chipset_t *c = &m.chipset; unsigned q;
    for (q = 0; q < 4; q++) { uint16_t e = EXACT(q); H = fnv(H, &e, sizeof e); }
    H = fnv(H, c->aud_state, sizeof c->aud_state); H = fnv(H, c->aud_dr, sizeof c->aud_dr); H = fnv(H, &c->intreq, sizeof c->intreq);
#ifdef R0559_LAZY
    /* invariants of the draft (revision 4): (1) is checked as stated in inv1() above; (2) while debt or left is non-zero every
     * non-quiet channel is in 010/011 and its exact counter is at least left + 1; (3) a quiet channel's stored counter equals its period. */
    if (c->aud_lazy_debt != 0u || c->aud_lazy_left != 0u) {
        for (q = 0; q < 4; q++) { if (!(c->aud_quiet & (1u << q))) {
            if (!(c->aud_state[q] == 2 || c->aud_state[q] == 3) || (uint32_t)EXACT(q) < c->aud_lazy_left + 1u) { viol++; vi[0]++; } } }
    }
    for (q = 0; q < 4; q++) { if ((c->aud_quiet & (1u << q)) && c->aud_percnt[q] != c->aud_per[q]) { viol++; vi[1]++; } }
#endif
}
static void wr(uint8_t reg, uint16_t v)
{
    (void)am_chipset_custom_write(&m.chipset, reg, v);
    observe();   /* an observer between the write and the next tick: the window the draft's first revision missed */
#ifdef R0559_LAZY
    if (reg == AM_CHIPSET_CUSTOM_DMACON || (reg >= AM_CHIPSET_CUSTOM_AUD0LCH && reg < AM_CHIPSET_CUSTOM_AUD0LCH + 24)) {
        if (m.chipset.aud_lazy_debt != 0u || m.chipset.aud_lazy_left != 0u) { viol++; vi[2]++; }   /* an AUDx or DMACON write pays and clears the horizon */
        have_prev = 0;
        inv1(1);
    } else { inv1(2); }
#endif
}

int main(int argc, char **argv)
{
    uint32_t seed0, nseeds, ncck, s; FILE *out; static am_timing_t clk; uint64_t grand = 1469598103934665603ULL;
    if (argc < 5) { return 2; }
    seed0 = (uint32_t)atol(argv[1]); nseeds = (uint32_t)atol(argv[2]); ncck = (uint32_t)atol(argv[3]); out = fopen(argv[4], "w");
    if (out == NULL) { return 2; }
    for (s = 0; s < nseeds; s++) {
        uint32_t k, density, perset, i, mode; H = 1469598103934665603ULL; have_prev = 0; l_debt = 0; l_left = 0; ev_sum = 0;
        rng = 0x9E3779B97F4A7C15ULL ^ (uint64_t)(seed0 + s) * 0xD1B54A32D192ED03ULL; (void)rnd(); (void)rnd();
        memset(&m, 0, sizeof m);
        if (am_machine_init(&m) != AM_OK) { return 3; }
        if (am_timing_init(&clk, am_machine_profile_a500_pal.video_standard) != AM_OK) { return 3; }
        /* chip RAM holds random words so the DMA path fetches varying data */
        for (i = 0; i < 0x2000u; i += 2) { (void)am_memory_storage_write16(&m.memory, 0x1000u + i, (uint16_t)rnd()); }
        mode = rnd() % 3u;
        if (mode != 0u) {   /* a playing machine first: four channels, DMA on, then the random program perturbs it */
            unsigned c;
            for (c = 0; c < 4; c++) {
                wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * c), 0u); wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCL + 6u * c), (uint16_t)(0x1000u + 0x400u * c));
                wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LEN + 6u * c), (uint16_t)(2u + rnd() % 30u)); wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0PER + 6u * c), (uint16_t)(124u + rnd() % 300u));
                wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * c), 64u);
            }
            if (mode == 2u) { wr(AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(0x8000u | (rnd() & 0x00FFu))); }
            wr(AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | 0x000Fu));
        }
        density = 1u << (rnd() % 12u);              /* one write per ~1 .. 2048 colour clocks */
        perset = rnd() % 5u;                        /* which period family this seed favours */
        for (k = 0; k < ncck; k++) {
            if (rnd() % density == 0u) {
                unsigned x = rnd() % 4u; uint32_t r = rnd() % 100u;
                if (r < 14) { wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * x), (uint16_t)(rnd() & 1u)); wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCL + 6u * x), (uint16_t)(0x1000u + (rnd() % 0x1800u))); }
                else if (r < 26) { static const uint16_t lens[] = {0, 1, 2, 3, 4, 7, 16, 100}; wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LEN + 6u * x), lens[rnd() % 8u]); }
                else if (r < 42) {
                    uint16_t p; uint32_t q = rnd() % 10u;
                    if (perset == 0u) { p = (uint16_t)(124u + rnd() % 400u); }
                    else if (perset == 1u) { p = (uint16_t)(rnd() % 6u); }
                    else if (perset == 2u) { p = (uint16_t)(rnd()); }
                    else { p = (q < 4u) ? (uint16_t)(124u + rnd() % 200u) : (q < 7u) ? (uint16_t)(rnd() % 130u) : (uint16_t)rnd(); }
                    wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0PER + 6u * x), p);
                }
                else if (r < 50) { wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * x), (uint16_t)(rnd() & 0x7Fu)); }
                else if (r < 62) { wr((uint8_t)(AM_CHIPSET_CUSTOM_AUD0DAT + 6u * x), (uint16_t)rnd()); }
                else if (r < 78) {
                    uint16_t bits = (uint16_t)((rnd() & 1u) ? (AM_CHIPSET_DMACON_DMAEN) : 0u); unsigned c;
                    for (c = 0; c < 4; c++) { if (rnd() & 1u) { bits = (uint16_t)(bits | (AM_CHIPSET_DMACON_AUD0 << c)); } }
                    if (mode != 0u && (rnd() % 8u) != 0u) { bits = (uint16_t)(AM_CHIPSET_DMACON_DMAEN | 0x000Fu); }
                    wr(AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(((rnd() % 3u) ? 0x8000u : 0u) | bits));
                }
                else if (r < 86) { wr(AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(((rnd() & 1u) ? 0x8000u : 0u) | (rnd() & 0x00FFu))); }
                else if (r < 94) { wr(AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(((rnd() % 5u == 0u) ? 0x8000u : 0u) | (AM_CHIPSET_INT_AUD0 << x) | (rnd() & 0x0780u))); }
                else { wr(AM_CHIPSET_CUSTOM_INTENA, (uint16_t)(0x8000u | 0x4000u | (rnd() & 0x0780u))); }
            }
            if (rnd() % 40000u == 0u) {
#ifdef R0559_LAZY
                n_reset++; if (m.chipset.aud_lazy_debt + m.chipset.aud_lazy_left != 0u) { n_reset_mid++; }
#endif
                (void)am_chipset_reset(&m.chipset); observe(); inv1(3); }   /* the RESET instruction's chipset reset, mid-run */
#ifdef R0559_LAZY
            int allq = (m.chipset.aud_quiet == 0x0Fu);
#endif
            (void)am_timing_tick(&clk);
            (void)am_chipset_tick(&m.chipset, &clk, rnd() % 4000u == 0u ? NULL : &m.memory);
            observe();
#ifdef R0559_LAZY
            if (allq) { n_quiet_ticks++; if (m.chipset.aud_lazy_debt != 0u || m.chipset.aud_lazy_left != 0u) { viol++; vi[3]++; } }   /* an all-quiet clock leaves both fields at 0 */
#endif
            inv1(0);
            /* every colour clock: every NON-deferred audio field, the slot claim, the interrupt state */
            {
                const am_chipset_t *c = &m.chipset; uint64_t g = 1469598103934665603ULL;
                g = fnv(g, c->aud_state, sizeof c->aud_state); g = fnv(g, c->aud_dr, sizeof c->aud_dr); g = fnv(g, c->aud_dmasen, sizeof c->aud_dmasen);
                g = fnv(g, c->aud_intreq2, sizeof c->aud_intreq2); g = fnv(g, c->aud_datpend, sizeof c->aud_datpend); g = fnv(g, c->aud_lencnt, sizeof c->aud_lencnt);
                g = fnv(g, c->aud_ptr, sizeof c->aud_ptr); g = fnv(g, c->aud_outbuf, sizeof c->aud_outbuf); g = fnv(g, c->aud_outsample, sizeof c->aud_outsample);
                g = fnv(g, c->aud_per, sizeof c->aud_per); g = fnv(g, c->aud_vol, sizeof c->aud_vol); g = fnv(g, c->aud_dat, sizeof c->aud_dat); g = fnv(g, c->aud_lc, sizeof c->aud_lc);
                g = fnv(g, &c->intreq, sizeof c->intreq); g = fnv(g, &c->intena, sizeof c->intena); g = fnv(g, &c->dmacon, sizeof c->dmacon); g = fnv(g, &c->adkcon, sizeof c->adkcon);
                g = fnv(g, &c->dma_slot_taken, sizeof c->dma_slot_taken);
                H = fnv(H, &g, sizeof g);
                cov_ticks++; { unsigned q; int o = 0, d = 0; for (q = 0; q < 4; q++) { if (c->aud_state[q] == 2 || c->aud_state[q] == 3) o++; if (c->aud_state[q] == 1 || c->aud_state[q] == 5) d++; } if (o) cov_out++; if (d) cov_dma++; } if (c->intreq & 0x0780u) cov_ir++; if (c->dma_slot_taken) cov_slot++; if (c->aud_quiet != 0x0Fu) cov_nq++;
                /* an observer reads the exact counters at random colour clocks (in the candidate: through the accessor, which does not pay) */
                if (rnd() % 61u == 0u) {
                    { uint16_t e4[4]; unsigned q4; for (q4 = 0; q4 < 4; q4++) { e4[q4] = EXACT(q4); } H = fnv(H, e4, sizeof e4); }
                    fprintf(out, "%u %u %016llx P %u %u %u %u\n", s, k, (unsigned long long)H, (unsigned)EXACT(0), (unsigned)EXACT(1), (unsigned)EXACT(2), (unsigned)EXACT(3));
                } else if ((k & 0x3FFu) == 0u) {
                    fprintf(out, "%u %u %016llx\n", s, k, (unsigned long long)H);
                }
            }
        }
        { uint16_t e4[4]; unsigned q4; for (q4 = 0; q4 < 4; q4++) { e4[q4] = EXACT(q4); } H = fnv(H, e4, sizeof e4); }
        fprintf(out, "SEED %u END %016llx\n", s, (unsigned long long)H);
        grand = fnv(grand, &H, sizeof H);
    }
    fprintf(out, "GRAND %016llx\n", (unsigned long long)grand);
    fclose(out);
    printf("resets %llu, resets with debt + left > 0: %llu, all-quiet ticks %llu\n", (unsigned long long)n_reset, (unsigned long long)n_reset_mid, (unsigned long long)n_quiet_ticks);
    printf("grand %016llx\n", (unsigned long long)grand);
    printf("invariant violations (lazy build only): %llu (inv2 %llu, inv3 %llu, write %llu, inv1 %llu)\n", (unsigned long long)viol,(unsigned long long)vi[0],(unsigned long long)vi[1],(unsigned long long)vi[2],(unsigned long long)vi[3]);
    printf("coverage: ticks %llu non-quiet %llu with a channel in 010/011 %llu with a channel in 001/101 %llu audio INTREQ bit set %llu audio slot claimed %llu\n", (unsigned long long)cov_ticks, (unsigned long long)cov_nq, (unsigned long long)cov_out, (unsigned long long)cov_dma, (unsigned long long)cov_ir, (unsigned long long)cov_slot);
    return 0;
}
