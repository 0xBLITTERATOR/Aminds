/*
 * test_denise_serializer_step.c - R0484: den_shift_cck rewritten for cost,
 * proved against den_shift_reference (R0445's preserved pre-hoist steps 1-3)
 * ON THE CASES R0445's OWN TEST NEVER PRODUCES.
 *
 * test_denise_hoists draws every plane's serializer and history at random, so
 * a plane with BOTH at zero - the case R0484's loop skips, and the common case
 * of every display with fewer than six planes - occurs there with probability
 * 2^-80 per plane. This test forces it: every one of the 64 subsets of the six
 * planes is zeroed, the rest random, across hires, every den_sr_left, every
 * BPU, a spread of scroll values, and runs of consecutive clocks long enough
 * for a loaded word to drain (16 shifts) and for its history to leave the
 * tap (up to 36 more periods). Two more families pin the halves of the skip
 * test: serializer zero with history live, and history zero with serializer
 * live - each must still shift and push.
 *
 * What is compared after every clock: bq[0..3] and the four state fields the
 * function owns (den_sr, den_sr_left, den_out, den_hist) - the same contract
 * test_denise_hoists compares. The oracle is R0445's unchanged.
 *
 * Mutations this test is known to catch (each applied by hand at Gate 3 and
 * reverted, results in the release document): skipping a plane whose
 * serializer is zero but whose history is not; dropping the dry-period mask;
 * reading den_out from bit 3 of the push instead of bit 0.
 *
 * R0551 / ADR-0037 Amendment A1 (RATIFIED 2026-11-02; his Q4 (a)): RE-DERIVED
 * WHERE IT LIVES. The history is retired and the oracle is the
 * specification's per-period model of the delayed load (den_shift_reference,
 * see test_denise_hoists' header). The four families keep their purpose with
 * the history replaced by the pending words: (A) every subset of zero planes
 * with a random reachable queue; (B) a zero serializer with a word pending
 * for its parity, and a live serializer with nothing pending; (C) the drain
 * of two loaded planes over 40 clocks with a pending word that loads in the
 * middle of it and every lores scroll the pairs name (the load at up to 36
 * periods, and a missed word's extra word); (D) den_pf_quiet = 1 over live
 * state. The state compared adds den_dl (count, ages, flags, words of the live
 * entries, both bits-left counts) where den_hist was.
 */
#define AM_DENISE_HOISTS_SELFTEST
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "am_chipset.c"

/* --- benign stubs: nothing here calls these (R0443/R0445's shape) --- */
am_status_t am_cia_init(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_cia_reset(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_cia_e_tick(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_cia_tod_tick(am_cia_t *cia) { (void)cia; return AM_OK; }
am_status_t am_memory_storage_read16(const am_memory_t *m, uint32_t a, uint16_t *o)
{ (void)m; (void)a; if (o) *o = 0u; return AM_OK; }
am_status_t am_memory_storage_write16(am_memory_t *m, uint32_t a, uint16_t v)
{ (void)m; (void)a; (void)v; return AM_OK; }
am_status_t am_timing_field_is_long(const am_timing_t *t, int *o)
{ (void)t; if (o) *o = 0; return AM_OK; }

static int g_fail = 0;
static unsigned long g_clocks = 0u;

/* AM_DENISE_HOISTS_SELFTEST also compiles den_colour_reference, R0445's other
 * oracle; this test does not exercise it, and says so rather than silencing
 * -Werror=unused-function. */
static uint16_t (*const k_unused_colour_oracle)(const am_chipset_t *, uint8_t,
                                                uint8_t *, uint8_t *, uint8_t *) = den_colour_reference;

static uint64_t g_rng = 0xD1B54A32D192ED03ull;
static uint64_t rnd64(void)
{
    uint64_t x = g_rng;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    g_rng = x;
    return x * 0x2545F4914F6CDD1Dull;
}

static am_chipset_t g_a;   /* den_shift_cck */
static am_chipset_t g_b;   /* den_shift_reference */

static int state_equal(void)
{
    unsigned i, j;
    if (g_a.den_sr_left != g_b.den_sr_left || g_a.den_out != g_b.den_out) {
        return 0;
    }
    for (i = 0u; i < 6u; i++) {
        if (g_a.den_sr[i] != g_b.den_sr[i]) {
            return 0;
        }
    }
    /* R0551 / ADR-0037 A1: den_hist retired; the pending-load state compared instead (live entries only) */
    if (g_a.den_dl.n != g_b.den_dl.n || g_a.den_dl.left[0] != g_b.den_dl.left[0] || g_a.den_dl.left[1] != g_b.den_dl.left[1]) {
        return 0;
    }
    for (j = 0u; j < g_a.den_dl.n; j++) {
        if (g_a.den_dl.age[j] != g_b.den_dl.age[j] || g_a.den_dl.pend[j] != g_b.den_dl.pend[j]) {
            return 0;
        }
        for (i = 0u; i < 6u; i++) {
            if (g_a.den_dl.w[j][i] != g_b.den_dl.w[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

/* Run `clocks` consecutive colour clocks on both machines and compare after
 * each. Returns 0 on the first divergence, having printed it. */
static int run_clocks(const char *family, unsigned clocks, unsigned hires,
                      unsigned bpu, unsigned pf1h, unsigned pf2h, unsigned tag)
{
    unsigned clk;

    for (clk = 0u; clk < clocks; clk++) {
        uint8_t bq[4];
        uint8_t ref_bq[4];

        den_shift_cck(&g_a, (int)hires, (uint8_t)bpu, (uint8_t)pf1h, (uint8_t)pf2h, bq);
        den_shift_reference(&g_b, (int)hires, (uint8_t)bpu, (uint8_t)pf1h, (uint8_t)pf2h, ref_bq);
        g_clocks++;
        if (memcmp(bq, ref_bq, 4u) != 0 || !state_equal()) {
            if (g_fail < 8) {
                printf("  [FAIL] %s tag=%u hires=%u bpu=%u pf1h=%u pf2h=%u clock=%u: "
                       "bq %02X%02X%02X%02X ref %02X%02X%02X%02X sr_left %u/%u out %02X/%02X\n",
                       family, tag, hires, bpu, pf1h, pf2h, clk,
                       bq[0], bq[1], bq[2], bq[3], ref_bq[0], ref_bq[1], ref_bq[2], ref_bq[3],
                       (unsigned)g_a.den_sr_left, (unsigned)g_b.den_sr_left,
                       (unsigned)g_a.den_out, (unsigned)g_b.den_out);
            }
            g_fail++;
            return 0;
        }
    }
    return 1;
}

/* Seed both machines identically. R0551 / ADR-0037 A1: plane i's serializer from `mode` - 0 = zero, 1 = random (2 and 3 named the
 * history and are re-read: 2 = zero, 3 = random, the queue saying the rest); both parities' bits-left counts = sl; den_sr_left their
 * larger; the queue: `nq` entries (0..3), ages non-increasing multiples of 4 from `age0` down, pending for `pend` (1..3), random words. */
static void seed_planes(const unsigned mode[6], unsigned sl, unsigned pfq, unsigned nq, unsigned age0, unsigned pend)
{
    unsigned i, j, age = age0;
    am_den_dl_t dl;

    for (i = 0u; i < 6u; i++) {
        uint16_t sr = 0u;
        if (mode[i] == 1u || mode[i] == 3u) { sr = (uint16_t)rnd64(); if (sr == 0u) sr = 0x8001u; }
        g_a.den_sr[i] = sr;     g_b.den_sr[i] = sr;
    }
    {
        uint8_t out = (uint8_t)(rnd64() & 0x3Fu);
        g_a.den_out = out; g_b.den_out = out;
    }
    memset(&dl, 0, sizeof dl);
    dl.n = (uint8_t)nq;
    for (j = 0u; j < nq; j++) {
        for (i = 0u; i < 6u; i++) dl.w[j][i] = (uint16_t)rnd64();
        dl.age[j] = (uint8_t)age;
        dl.pend[j] = (uint8_t)pend;
        age = (age >= 8u) ? age - 8u : 0u;
    }
    dl.left[0] = (uint8_t)sl; dl.left[1] = (uint8_t)sl;
    g_a.den_dl = dl; g_b.den_dl = dl;
    g_a.den_sr_left = (uint8_t)sl; g_b.den_sr_left = (uint8_t)sl;
    g_a.den_pf_quiet = (uint8_t)pfq; g_b.den_pf_quiet = (uint8_t)pfq;
}

/* A: every subset of zero planes, the rest random. 64 subsets x hires x
 * sl 0..16 x bpu 0..7 x four scroll pairs, 3 clocks each. */
static void family_a(void)
{
    static const unsigned scroll[4][2] = { {0u, 0u}, {15u, 15u}, {3u, 12u}, {8u, 1u} };
    unsigned subset, hires, sl, bpu, sc;

    for (subset = 0u; subset < 64u; subset++)
    for (hires = 0u; hires < 2u; hires++)
    for (sl = 0u; sl <= 16u; sl++)
    for (bpu = 0u; bpu < 8u; bpu++)
    for (sc = 0u; sc < 4u; sc++) {
        unsigned mode[6], i;
        for (i = 0u; i < 6u; i++) mode[i] = ((subset >> i) & 1u) ? 0u : 1u;
        seed_planes(mode, sl, 0u, (unsigned)(rnd64() % 4u), 4u * (unsigned)(rnd64() % 18u), 1u + (unsigned)(rnd64() % 3u));   /* R0551 */
        if (!run_clocks("A zero-subset", 3u, hires, bpu, scroll[sc][0], scroll[sc][1], subset)) return;
    }
}

/* B: serializer zero, history live - and the converse - on every plane
 * alone and on all six at once; every sl; both resolutions; BPU 6 so every
 * plane is shown; 4 clocks. */
static void family_b(void)
{
    unsigned which, half, hires, sl;

    for (half = 2u; half <= 3u; half++)
    for (which = 0u; which < 7u; which++)
    for (hires = 0u; hires < 2u; hires++)
    for (sl = 0u; sl <= 16u; sl++) {
        unsigned mode[6], i;
        for (i = 0u; i < 6u; i++) mode[i] = (which == 6u || which == i) ? half : 1u;
        /* R0551: half 2 = serializer zero with a word pending for both parities (age 4, loads within the 4 clocks at pf1h 5 / pf2h 10
         * in hires, 16 and 26 periods), half 3 = serializer live with nothing pending */
        if (half == 2u) seed_planes(mode, sl, 0u, 1u, 4u, 3u); else seed_planes(mode, sl, 0u, 0u, 0u, 0u);
        if (!run_clocks(half == 2u ? "B sr0/word pending" : "B sr live/nothing pending", 4u, hires, 6u, 5u, 10u, which)) return;
    }
}

/* C: the drain. A loaded word (sl = 16) on two planes, the other four zero -
 * the two-plane display's exact state - run for 40 clocks with nothing
 * reloaded: through the sixteen shifts, the dry periods, and until the last
 * bit has left the widest tap (6 + 30 + 3 periods). Every BPU, both
 * resolutions, four scroll pairs, 8 random words. */
static void family_c(void)
{
    static const unsigned scroll[4][2] = { {0u, 0u}, {15u, 15u}, {0u, 15u}, {7u, 7u} };
    unsigned hires, bpu, sc, seed;

    for (hires = 0u; hires < 2u; hires++)
    for (bpu = 0u; bpu < 8u; bpu++)
    for (sc = 0u; sc < 4u; sc++)
    for (seed = 0u; seed < 8u; seed++) {
        unsigned mode[6] = { 3u, 3u, 0u, 0u, 0u, 0u };
        seed_planes(mode, 16u, 0u, 1u, 0u, 3u);   /* R0551: and one word pending from age 0, which loads during the drain */
        if (!run_clocks("C drain", 40u, hires, bpu, scroll[sc][0], scroll[sc][1], seed)) return;
    }
}

/* D: the guard. den_pf_quiet = 1 with live state behind it: nothing may
 * move and bq must be zero, on both sides. */
static void family_d(void)
{
    unsigned hires, seed;

    for (hires = 0u; hires < 2u; hires++)
    for (seed = 0u; seed < 16u; seed++) {
        unsigned mode[6] = { 1u, 1u, 1u, 1u, 1u, 1u };
        seed_planes(mode, 16u, 1u, 2u, 8u, 3u);   /* R0551: with words pending behind the guard too */
        if (!run_clocks("D quiet guard", 2u, hires, 6u, 4u, 4u, seed)) return;
    }
}

int main(void)
{
    (void)k_unused_colour_oracle;
    printf("R0484 Denise serializer step - den_shift_cck vs den_shift_reference on the zero-plane, half-zero, drain and guard cases\n");
    memset(&g_a, 0, sizeof(g_a));
    memset(&g_b, 0, sizeof(g_b));

    family_a();
    family_b();
    family_c();
    family_d();

    if (g_fail == 0) {
        printf("  [PASS] A: 64 zero-plane subsets x hires x sr_left 0..16 x BPU x 4 scroll pairs, 3 clocks each\n");
        printf("  [PASS] B: serializer-zero with a word pending and serializer-live with nothing pending (R0551), per plane and all six, every sr_left\n");
        printf("  [PASS] C: two loaded planes drained over 40 clocks with the other four at zero and a word loading mid-drain (R0551), every BPU\n");
        printf("  [PASS] D: den_pf_quiet = 1 over live state - no movement, bq zero\n");
        printf("  [PASS] %lu colour clocks compared, state and bq identical throughout\n", g_clocks);
        printf("RESULT: ALL CHECKS PASSED\n");
        return 0;
    }
    printf("RESULT: %d FAILURE(S)\n", g_fail);
    return 1;
}
