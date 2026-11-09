/*
 * test_denise_hoists.c - R0445 (ADR-0053 D3.ii) acceptance test, host side.
 *
 * Proves the two per-colour-clock hoists are BIT-IDENTICAL to the pre-R0445
 * code, against PRESERVED oracles (ADR-0051's C-M2 rule: the pre-change
 * computation itself, mechanically extracted, never a re-typed copy):
 *
 *   D1  den_shift_cck (ADR-0037 D3's steps 1-3 for the colour clock's four
 *       periods at once) vs den_shift_reference (the per-period block
 *       extracted from main:src/machine/am_chipset.c @ 1826cc62, lines
 *       7627-7760). Two identical chipset states are driven for THREE
 *       CONSECUTIVE COLOUR CLOCKS per case - a single clock would miss
 *       den_out carried across a clock boundary and den_sr_left crossing
 *       zero between clocks rather than within one - and after EVERY clock
 *       bq[0..3], den_sr[6], den_sr_left, den_out and den_hist[6] must be
 *       equal. This is the ONLY direct check on den_sr and den_hist: the
 *       denise_state_* goldens record den_out and den_sr_left per clock but
 *       not the registers themselves. Domain: hires x den_pf_quiet x
 *       den_sr_left 0..16 x bpu 0..7 x pf1h 0..15 x pf2h 0..15 x NSEEDS
 *       random serialiser/history/latch contents (fixed PRNG seed).
 *
 *   D2  den_cpath (the ONE spelling of ADR-0037 D4's precedence) vs the
 *       pre-change decode chain over ALL 65,536 bplcon0; and den_colour fed
 *       by den_cpath + PF2PRI vs den_colour_reference (main 6792-6934, the
 *       pre-change den_colour wholesale) in (rgb, code, pf1, pf2) over all
 *       65,536 bplcon0 x 2 PF2PRI x 64 b x six den_hold values. The domain
 *       is pinned against aliasing: den_color[0..31] pairwise distinct and
 *       every den_hold value's three nibbles pairwise distinct and non-zero
 *       (both asserted at start), so a wrong palette index or a wrong HAM
 *       modify arm cannot pass.
 *
 * THE RECORDED EXTRACTION DIFFS (ADR-0053 D3.ii's obligation). The two
 * reference functions live in am_chipset.c under AM_DENISE_HOISTS_SELFTEST
 * and are compiled into no shipped or host build. Their bodies differ from
 * main's text by exactly the permitted edits:
 *
 *   --- main:1826cc62 am_chipset.c 7627-7760
 *   +++ den_shift_reference body
 *   @@ -3,10 +3,2 @@
 *            uint8_t b = 0u;
 *   -        uint8_t code = 0u;
 *   -        uint8_t pf1 = 0u;
 *   -        uint8_t pf2 = 0u;
 *   -        uint8_t present = 0u;
 *   -        uint16_t rgb;
 *   -        uint16_t merged;
 *   -        uint16_t p;
 *   -        int in_window;
 *
 *   @@ -134 +126,3 @@
 *            }
 *   +        ref_bq[q] = b;
 *   +    }
 *
 *   (edit 3: the eight tail-only locals, unused by the reference, deleted -
 *    they fail -Werror=unused-variable; edit 2: ref_bq[q] = b; edit 1: the
 *    loop closed after step 3 - the wrapper also supplies the signature and
 *    `unsigned q;`, den_tick's loop variable, which the range does not
 *    declare.)
 *
 *   --- main:1826cc62 am_chipset.c 6792-6934
 *   +++ den_colour_reference
 *   @@ -1,2 +1,2 @@
 *   -static uint16_t den_colour(const am_chipset_t *chipset, uint8_t b, uint8_t *out_code,
 *   +static uint16_t den_colour_reference(const am_chipset_t *chipset, uint8_t b, uint8_t *out_code,
 *                               uint8_t *out_pf1, uint8_t *out_pf2)
 *
 *   (the one edit is the name.)
 *
 * R0551 / ADR-0037 Amendment A1 (RATIFIED 2026-11-02; his Q4 (a): "rewritten
 * where it lives"): D1 IS RE-DERIVED. A1 retires den_hist and its tap, so the
 * preserved pre-R0445 block can no longer be the oracle; den_shift_reference
 * is now the SPECIFICATION's per-period model (specs/scroll_delayed_load.md
 * R2, written from its text in am_chipset.c under AM_DENISE_HOISTS_SELFTEST),
 * and D1 compares den_shift_cck - which still computes the four periods at
 * once - with it, on random REACHABLE pending-load states: up to three
 * entries, oldest first, ages non-increasing multiples of 4 in 0..68 (every
 * entry is created at a colour clock's first period), pending flags 1..3,
 * both parities' bits-left counts 0..16 (den_sr_left their larger), random
 * words and serializers. The state compared after every clock: bq, den_sr,
 * den_sr_left, den_out and den_dl (count, ages, flags and words of the live
 * entries, both counts). The extraction diffs below are the history of the
 * oracle R0551 replaced; D2's den_colour_reference is unchanged.
 *
 * It reaches the STATIC helpers and references by #including the sink TU
 * with AM_DENISE_HOISTS_SELFTEST defined; am_chipset.c references seven
 * symbols from sibling TUs (cia/memory/timing) that nothing here calls,
 * stubbed benignly below so the single TU links standalone (R0443's shape).
 */
#define AM_DENISE_HOISTS_SELFTEST
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "am_chipset.c"

/* --- benign stubs: nothing here calls these (see header) --- */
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

/* xorshift64*, fixed seed: the domain is reproducible run to run. */
static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static uint64_t rnd64(void)
{
    uint64_t x = g_rng;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    g_rng = x;
    return x * 0x2545F4914F6CDD1Dull;
}

/* Two 1.3 MB machines: static, not on the stack. Only the fields the two
 * blocks read and write are set per case, identically in both, and only
 * those are compared - so a case costs nanoseconds, not a 1.3 MB memcpy. */
static am_chipset_t g_a;
static am_chipset_t g_b;

#define NSEEDS 6u
#define NCLOCKS 3u

static int d1_state_equal(const am_chipset_t *a, const am_chipset_t *b)
{
    unsigned i, j;
    if (a->den_sr_left != b->den_sr_left || a->den_out != b->den_out) {
        return 0;
    }
    for (i = 0u; i < 6u; i++) {
        if (a->den_sr[i] != b->den_sr[i]) {
            return 0;
        }
    }
    /* R0551 / ADR-0037 A1: den_hist retired; the pending-load state compared instead (live entries only) */
    if (a->den_dl.n != b->den_dl.n || a->den_dl.left[0] != b->den_dl.left[0] || a->den_dl.left[1] != b->den_dl.left[1]) {
        return 0;
    }
    for (j = 0u; j < a->den_dl.n; j++) {
        if (a->den_dl.age[j] != b->den_dl.age[j] || a->den_dl.pend[j] != b->den_dl.pend[j]) {
            return 0;
        }
        for (i = 0u; i < 6u; i++) {
            if (a->den_dl.w[j][i] != b->den_dl.w[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

/* R0551 / ADR-0037 A1: a random REACHABLE pending-load state, the same in both machines (see the header) */
static void d1_seed_queue(unsigned left0)
{
    unsigned j, i, n = (unsigned)(rnd64() % 4u), age = 4u * (unsigned)(rnd64() % 18u);   /* 0..68 */
    am_den_dl_t dl;

    memset(&dl, 0, sizeof dl);
    dl.n = (uint8_t)n;
    for (j = 0u; j < n; j++) {
        unsigned step = 4u * (unsigned)(rnd64() % 5u);   /* the next-younger entry: 0..16 periods younger */
        for (i = 0u; i < 6u; i++) dl.w[j][i] = (uint16_t)rnd64();
        dl.age[j] = (uint8_t)age;
        dl.pend[j] = (uint8_t)(1u + (unsigned)(rnd64() % 3u));
        age = (age >= step) ? age - step : 0u;
    }
    dl.left[0] = (uint8_t)left0;
    dl.left[1] = (uint8_t)(rnd64() % 17u);
    g_a.den_dl = dl; g_b.den_dl = dl;
    g_a.den_sr_left = (uint8_t)(dl.left[0] > dl.left[1] ? dl.left[0] : dl.left[1]);
    g_b.den_sr_left = g_a.den_sr_left;
}

static unsigned long test_d1(void)
{
    unsigned long cases = 0u;
    unsigned hires, pfq, sl, bpu, pf1h, pf2h, seed;

    for (hires = 0u; hires < 2u; hires++)
    for (pfq = 0u; pfq < 2u; pfq++)
    for (sl = 0u; sl <= 16u; sl++)
    for (bpu = 0u; bpu < 8u; bpu++)
    for (pf1h = 0u; pf1h < 16u; pf1h++)
    for (pf2h = 0u; pf2h < 16u; pf2h++)
    for (seed = 0u; seed < NSEEDS; seed++) {
        unsigned i, clk;

        for (i = 0u; i < 6u; i++) {
            uint16_t sr = (uint16_t)rnd64();
            g_a.den_sr[i] = sr;   g_b.den_sr[i] = sr;
        }
        {
            uint8_t out = (uint8_t)(rnd64() & 0x3Fu);
            g_a.den_out = out; g_b.den_out = out;
        }
        d1_seed_queue(sl);   /* R0551: sl is parity 0's bits-left count; parity 1's and the queue are random */
        g_a.den_pf_quiet = (uint8_t)pfq; g_b.den_pf_quiet = (uint8_t)pfq;

        for (clk = 0u; clk < NCLOCKS; clk++) {
            uint8_t bq[4];
            uint8_t ref_bq[4];

            den_shift_cck(&g_a, (int)hires, (uint8_t)bpu, (uint8_t)pf1h, (uint8_t)pf2h, bq);
            den_shift_reference(&g_b, (int)hires, (uint8_t)bpu, (uint8_t)pf1h, (uint8_t)pf2h, ref_bq);
            cases++;
            if (memcmp(bq, ref_bq, 4u) != 0 || !d1_state_equal(&g_a, &g_b)) {
                if (g_fail < 8) {
                    printf("  [FAIL] D1 hires=%u pfq=%u left0=%u bpu=%u pf1h=%u pf2h=%u "
                           "seed=%u clock=%u: bq %02X%02X%02X%02X ref %02X%02X%02X%02X "
                           "sr_left %u/%u out %02X/%02X n %u/%u\n",
                           hires, pfq, sl, bpu, pf1h, pf2h, seed, clk,
                           bq[0], bq[1], bq[2], bq[3], ref_bq[0], ref_bq[1], ref_bq[2], ref_bq[3],
                           (unsigned)g_a.den_sr_left, (unsigned)g_b.den_sr_left,
                           (unsigned)g_a.den_out, (unsigned)g_b.den_out,
                           (unsigned)g_a.den_dl.n, (unsigned)g_b.den_dl.n);
                }
                g_fail++;
                break;
            }
        }
    }
    return cases;
}

/*
 * The pre-change decode chain, as den_colour tested it per call (main
 * 6795-6798 declare the four values; the three `if` heads at 6805, 6849
 * and 6887 test them in this order; the fourth case is the fall-through).
 * Kept as the D2(a) oracle for den_cpath alone; D2(b) is the end-to-end
 * check against den_colour_reference, which carries the same chain inside.
 * [R0556 / ADR-0037 Amendment A2 (RATIFIED by Francesco 2026-11-08), re-derived
 * where it lives: the EHB head also admits BPU = 7 with HIRES = 0 (D-A2 item
 * 3, C-DN3 re-decided), as den_cpath and den_colour_reference now do. Was:
 * "if (!homod && bpu == 6u) { return 3u; }" - on the 1,024 bplcon0 values
 * with BPU = 7, HIRES = 0, HOMOD = 0 and DBLPF = 0 the old head returned 0.]
 */
static uint8_t ref_chain(uint16_t bplcon0)
{
    int hires = (bplcon0 & AM_CHIPSET_BPLCON0_HIRES) != 0u;
    int homod = (bplcon0 & AM_CHIPSET_BPLCON0_HOMOD) != 0u;
    int dblpf = (bplcon0 & AM_CHIPSET_BPLCON0_DBLPF) != 0u;
    uint8_t bpu = (uint8_t)((bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);

    if (dblpf) { return 1u; }
    if (homod && !hires && bpu >= 5u) { return 2u; }
    if (!homod && (bpu == 6u || (bpu == 7u && !hires))) { return 3u; }   /* R0556 / ADR-0037 A2 */
    return 0u;
}

static const uint16_t k_holds[6] = { 0x0123u, 0x0456u, 0x0789u, 0x0ABCu, 0x0DEFu, 0x0F21u };

static unsigned long test_d2(void)
{
    unsigned long cases = 0u;
    unsigned long v;
    unsigned i, j;

    /* the domain's pinning, asserted rather than assumed */
    for (i = 0u; i < 32u; i++) {
        g_a.den_color[i] = (uint16_t)((0x0111u * (i + 1u)) & 0x0FFFu);
    }
    for (i = 0u; i < 32u; i++) {
        for (j = i + 1u; j < 32u; j++) {
            if (g_a.den_color[i] == g_a.den_color[j]) {
                printf("  [FAIL] D2 domain: den_color[%u] == den_color[%u]\n", i, j);
                g_fail++;
            }
        }
    }
    for (i = 0u; i < 6u; i++) {
        unsigned n0 = k_holds[i] & 0xFu, n1 = (k_holds[i] >> 4) & 0xFu, n2 = (k_holds[i] >> 8) & 0xFu;
        if (n0 == 0u || n1 == 0u || n2 == 0u || n0 == n1 || n1 == n2 || n0 == n2) {
            printf("  [FAIL] D2 domain: den_hold $%03X nibbles not distinct/non-zero\n",
                   (unsigned)k_holds[i]);
            g_fail++;
        }
    }

    /* (a) den_cpath vs the pre-change chain, all bplcon0 */
    for (v = 0u; v <= 0xFFFFu; v++) {
        if (den_cpath((uint16_t)v) != ref_chain((uint16_t)v)) {
            if (g_fail < 8) {
                printf("  [FAIL] D2a bplcon0=0x%04lX: den_cpath %u != chain %u\n",
                       v, (unsigned)den_cpath((uint16_t)v), (unsigned)ref_chain((uint16_t)v));
            }
            g_fail++;
        }
    }

    /* (b) den_colour(den_cpath, pf2pri) vs den_colour_reference, end to end */
    for (v = 0u; v <= 0xFFFFu; v++) {
        unsigned pf2pri, h, b;

        g_a.bplcon0 = (uint16_t)v;
        for (pf2pri = 0u; pf2pri < 2u; pf2pri++) {
            g_a.bplcon2 = pf2pri ? (uint16_t)AM_CHIPSET_BPLCON2_PF2PRI : 0u;
            for (h = 0u; h < 6u; h++) {
                g_a.den_hold = k_holds[h];
                for (b = 0u; b < 64u; b++) {
                    uint8_t c1 = 0xFFu, p1 = 0xFFu, q1 = 0xFFu, c2 = 0xEEu, p2 = 0xEEu, q2 = 0xEEu;
                    uint16_t rgb1 = den_colour(&g_a, (uint8_t)b, den_cpath(g_a.bplcon0),
                                               (int)pf2pri, &c1, &p1, &q1);
                    uint16_t rgb2 = den_colour_reference(&g_a, (uint8_t)b, &c2, &p2, &q2);
                    cases++;
                    if (rgb1 != rgb2 || c1 != c2 || p1 != p2 || q1 != q2) {
                        if (g_fail < 8) {
                            printf("  [FAIL] D2b bplcon0=0x%04lX pf2pri=%u hold=$%03X b=0x%02X: "
                                   "new (%03X,%02X,%u,%u) ref (%03X,%02X,%u,%u)\n",
                                   v, pf2pri, (unsigned)k_holds[h], b,
                                   (unsigned)rgb1, c1, p1, q1, (unsigned)rgb2, c2, p2, q2);
                        }
                        g_fail++;
                    }
                }
            }
        }
    }
    return cases;
}

int main(void)
{
    unsigned long d1, d2;

    printf("R0445 Denise pipeline hoists - host equivalence vs the per-period oracles (D1 re-derived by R0551)\n");
    memset(&g_a, 0, sizeof(g_a));
    memset(&g_b, 0, sizeof(g_b));

    d1 = test_d1();
    d2 = test_d2();

    if (g_fail == 0) {
        printf("  [PASS] D1: %lu colour clocks (%u consecutive per case) - bq, den_sr, "
               "den_sr_left, den_out, den_dl identical to den_shift_reference "
               "(R0551: the specification's per-period model of the delayed load)\n",
               d1, (unsigned)NCLOCKS);
        printf("  [PASS] D2: den_cpath == pre-change chain on all 65536 bplcon0; "
               "%lu (bplcon0, PF2PRI, den_hold, b) cases identical to den_colour_reference\n",
               d2);
        printf("RESULT: ALL CHECKS PASSED\n");
        return 0;
    }
    printf("RESULT: %d FAILURE(S)\n", g_fail);
    return 1;
}
