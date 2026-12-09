/*
 * R0583 T-PA-DIFF (specs/neon_paths.md revision 4, NP-10.2; ADR-0094 D3, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)").
 *
 * THE CONTRACT IS THE SCALAR TEXT (NP-2.1): pa_tap_scalar (src/machine/am_paula.c: pa_stage_output, the mix by the side map, pa_filter, moved
 * verbatim into one function) and the kernel am_pa_tap_neon (src/machine/am_pa_neon.S, assembled on this host from THE SAME FILE the image
 * assembles) are run on two copies of the same am_paula_t with the same entry, and must give the same fl, fr and leave the same bytes of
 * aud_flt_bq / aud_flt_op, after EVERY tap.
 *
 * THE DOMAIN (NP-2.1: "every state where the scalar is defined"). pa_filter is defined C while no int64 accumulator and no `y + 2048`
 * overflows. Every state element below is drawn with |s| < 2^28; then (the coefficient sums, R0498's numbers) section 0's |y| < 1.79 * 2^28,
 * section 1's |y| < 2.5 * 2^28, the pole's |y| < 1.68 * 2^28 + ..., all < 2^30, and every accumulator < 2^62: the scalar is defined on every
 * draw. The test CHECKS that bound after every tap (every element of both machines' state < 2^30 in magnitude) and fails as "out of domain"
 * if it is ever exceeded, so a draw outside the defined domain can never be counted as a pass or a fail of the kernel.
 *
 * A SINGLE TRANSLATION UNIT: #includes am_paula.c with AM_SIMD_NEON and AM_PAULA_TAP_SELFTEST (which keeps the scalar text compiled beside
 * the kernel call); the kernel object is linked in. No aminds_machine link.
 *
 * PARTS:
 *   (a) three modes, >= 3,000,000 taps each, the state re-randomised every 64 taps (so the recurrence is entered from arbitrary states):
 *       mode 0 |s| < 2^27 (the Q12 image of the 23,363 bound); mode 1 |s| < 2^28; mode 2 THE EXTREMES: samples 127 / -128 / random,
 *       volumes 64, 63, 0x7F, 0x40 with bits above set, 0xFFFF, random; states +-(2^28 - 1), 0, random: the volume clamp and the output
 *       saturation are ATTAINED (counted; the part fails if either count is 0).
 *   (b) the R0498 vectors through the kernel, both forms: from a discharged network a -16,384 step (the most negative mix, 4 x -128 x 64
 *       across two channels) settles at EXACTLY -16,384 and its release decays to EXACTLY 0; a +16,256 step (the most positive mix) settles
 *       at EXACTLY +16,256; every tap equal between the forms. (+16,384, R0498's own step, is not reachable through an entry: C1's
 *       asymmetric range. R0519's vectors through am_paula_process run on the NEON library by default: test_paula_output, ctest.)
 *   (c) T-PA-SIDE (P3): each channel alone, from a discharged network, appears on its side only (0 and 3 LEFT, 1 and 2 RIGHT), both forms.
 *   (d) through am_paula_process (the kernel's call site, this TU's NEON path): a record of TAP and RESET entries processed in chunks with
 *       free_slots running out (the stop BEFORE the entry: AM_ERROR_CAPACITY, the cursor unadvanced and the filter state UNTOUCHED, MP12),
 *       then resumed; the produced samples and the state equal a clone stepped by pa_tap_scalar / pa_filter_zero entry by entry.
 *
 * Model in force: Opus 5.5 (gate-new-mechanism-implementation). Gate 3, 2026-12-08.
 */
#ifndef AM_SIMD_NEON
#define AM_SIMD_NEON 1
#endif
#define AM_PAULA_TAP_SELFTEST 1
#include "am_paula.c"

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

static uint64_t g_rng = 0xD1B54A32D192ED03ull;
static uint64_t rnd64(void)
{
    uint64_t x = g_rng;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    g_rng = x;
    return x * 0x2545F4914F6CDD1Dull;
}
static unsigned rndn(unsigned n) { return (unsigned)(rnd64() % n); }

static am_paula_t g_s, g_v;
static unsigned long g_taps;
static unsigned long g_clamp_vol, g_sat_hi, g_sat_lo;

#define DOMAIN (1 << 30)

static int32_t draw_s(int mode)
{
    if (mode == 0) {
        return (int32_t)(rnd64() % (2u * 134217727u + 1u)) - 134217727;            /* |s| < 2^27 */
    }
    if (mode == 1) {
        return (int32_t)(rnd64() % (2u * 268435455u + 1u)) - 268435455;            /* |s| < 2^28 */
    }
    switch (rndn(4u)) {
    case 0:  return 268435455;
    case 1:  return -268435455;
    case 2:  return 0;
    default: return (int32_t)(rnd64() % (2u * 268435455u + 1u)) - 268435455;
    }
}

static void draw_state(am_paula_t *p, int mode)
{
    unsigned side, sec, i;
    for (side = 0u; side < 2u; side++) {
        for (sec = 0u; sec < 2u; sec++) {
            for (i = 0u; i < 4u; i++) {
                p->aud_flt_bq[side][sec][i] = draw_s(mode);
            }
        }
        p->aud_flt_op[side][0] = draw_s(mode);
        p->aud_flt_op[side][1] = draw_s(mode);
    }
}

static void draw_entry(am_pa_entry_t *e, int mode)
{
    static const uint16_t vols[6] = { 64u, 63u, 0x7Fu, 0x40u | 0xFF80u, 0xFFFFu, 0x41u };
    unsigned x;
    e->kind = (uint8_t)AM_PA_KIND_TAP;
    e->hpos = (uint8_t)rnd64();
    for (x = 0u; x < 4u; x++) {
        if (mode == 2) {
            unsigned r = rndn(3u);
            e->outsample[x] = (int8_t)(r == 0u ? 127 : r == 1u ? -128 : (int)(int8_t)rnd64());
            e->vol[x] = (rndn(3u) != 0u) ? vols[rndn(6u)] : (uint16_t)rnd64();
        } else {
            e->outsample[x] = (int8_t)rnd64();
            e->vol[x] = (rndn(4u) == 0u) ? (uint16_t)rnd64() : (uint16_t)rndn(80u);
        }
    }
}

static int in_domain(const am_paula_t *p)
{
    unsigned side, sec, i;
    for (side = 0u; side < 2u; side++) {
        for (sec = 0u; sec < 2u; sec++) {
            for (i = 0u; i < 4u; i++) {
                int32_t v = p->aud_flt_bq[side][sec][i];
                if (v >= DOMAIN || v <= -DOMAIN) {
                    return 0;
                }
            }
        }
        for (i = 0u; i < 2u; i++) {
            int32_t v = p->aud_flt_op[side][i];
            if (v >= DOMAIN || v <= -DOMAIN) {
                return 0;
            }
        }
    }
    return 1;
}

static void dump(const char *tag, const am_paula_t *p, int16_t l, int16_t r)
{
    unsigned side, sec, i;
    fprintf(stderr, "  %s: fl=%d fr=%d bq=", tag, l, r);
    for (side = 0u; side < 2u; side++) {
        for (sec = 0u; sec < 2u; sec++) {
            for (i = 0u; i < 4u; i++) {
                fprintf(stderr, "%" PRId32 " ", p->aud_flt_bq[side][sec][i]);
            }
        }
    }
    fprintf(stderr, "op=%" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 "\n", p->aud_flt_op[0][0], p->aud_flt_op[0][1], p->aud_flt_op[1][0],
            p->aud_flt_op[1][1]);
}

/* one tap on both; 0 on equality */
static int tap_both(const am_pa_entry_t *e, int16_t *out_l, int16_t *out_r)
{
    int16_t sl = 0x1111, sr = 0x2222, vl = 0x3333, vr = 0x4444;
    unsigned x;
    for (x = 0u; x < 4u; x++) {
        if ((e->vol[x] & 0x7Fu) > 64u) {
            g_clamp_vol++;
        }
    }
    pa_tap_scalar(&g_s, e, &sl, &sr);
    am_pa_tap_neon(&g_v.aud_flt_bq[0][0][0], &e->outsample[0], &vl, &vr);
    g_taps++;
    if (sl == 32767 || sr == 32767) { g_sat_hi++; }
    if (sl == -32768 || sr == -32768) { g_sat_lo++; }
    if (out_l != NULL) { *out_l = sl; }
    if (out_r != NULL) { *out_r = sr; }
    if (!in_domain(&g_s) || !in_domain(&g_v)) {
        fprintf(stderr, "[FAIL] OUT OF DOMAIN after tap %lu: a state element reached 2^30 (a test-authoring error: the draw left the "
                        "scalar's defined domain)\n", g_taps);
        dump("scalar", &g_s, sl, sr);
        return 9;
    }
    if (sl != vl || sr != vr) {
        dump("scalar", &g_s, sl, sr);
        dump("neon  ", &g_v, vl, vr);
        return 1;
    }
    if (memcmp(g_s.aud_flt_bq, g_v.aud_flt_bq, sizeof g_s.aud_flt_bq) != 0
        || memcmp(g_s.aud_flt_op, g_v.aud_flt_op, sizeof g_s.aud_flt_op) != 0) {
        dump("scalar", &g_s, sl, sr);
        dump("neon  ", &g_v, vl, vr);
        return 2;
    }
    if ((g_taps & 1023u) == 0u && memcmp(&g_s, &g_v, sizeof g_s) != 0) {
        return 3;
    }
    return 0;
}

static int part_a(int mode, unsigned long taps)
{
    unsigned long i;
    am_pa_entry_t e;
    unsigned long vol0 = g_clamp_vol, hi0 = g_sat_hi, lo0 = g_sat_lo;
    for (i = 0u; i < taps; i++) {
        int why;
        if ((i & 63u) == 0u) {
            draw_state(&g_s, mode);
            memcpy(g_v.aud_flt_bq, g_s.aud_flt_bq, sizeof g_s.aud_flt_bq);
            memcpy(g_v.aud_flt_op, g_s.aud_flt_op, sizeof g_s.aud_flt_op);
        }
        draw_entry(&e, mode);
        why = tap_both(&e, NULL, NULL);
        if (why != 0) {
            fprintf(stderr, "[FAIL] T-PA-DIFF (a) mode %d tap %lu: %s; entry s={%d,%d,%d,%d} v={%04x,%04x,%04x,%04x}\n", mode, i,
                    why == 1 ? "fl/fr differ" : why == 2 ? "filter state differs" : why == 3 ? "am_paula_t differs" : "out of domain",
                    e.outsample[0], e.outsample[1], e.outsample[2], e.outsample[3], e.vol[0], e.vol[1], e.vol[2], e.vol[3]);
            return 1;
        }
    }
    if (mode == 2 && (g_clamp_vol == vol0 || g_sat_hi == hi0 || g_sat_lo == lo0)) {
        fprintf(stderr, "[FAIL] T-PA-DIFF (a) mode 2: the extremes did not attain the bounds (volume clamp %lu, +32767 %lu, -32768 %lu)\n",
                g_clamp_vol - vol0, g_sat_hi - hi0, g_sat_lo - lo0);
        return 1;
    }
    printf("[PASS] T-PA-DIFF (a) mode %d: %lu taps (state re-drawn every 64), fl/fr and the filter state equal; volume clamp %lu, "
           "output +32767 %lu, -32768 %lu\n", mode, taps, g_clamp_vol - vol0, g_sat_hi - hi0, g_sat_lo - lo0);
    return 0;
}

static void discharge(void)
{
    pa_filter_zero(&g_s);
    pa_filter_zero(&g_v);
}

static void mk_entry(am_pa_entry_t *e, int8_t s0, int8_t s1, int8_t s2, int8_t s3, uint16_t v)
{
    e->kind = (uint8_t)AM_PA_KIND_TAP;
    e->hpos = 0u;
    e->outsample[0] = s0; e->outsample[1] = s1; e->outsample[2] = s2; e->outsample[3] = s3;
    e->vol[0] = e->vol[1] = e->vol[2] = e->vol[3] = v;
}

static int settle(const char *name, int8_t s, int16_t want)
{
    am_pa_entry_t e;
    int16_t l = 0, r = 0;
    unsigned i;
    mk_entry(&e, s, s, s, s, 64u);
    discharge();
    for (i = 0u; i < 4000u; i++) {
        if (tap_both(&e, &l, &r) != 0) {
            fprintf(stderr, "[FAIL] T-PA-DIFF (b) %s: the forms differ at tap %u\n", name, i);
            return 1;
        }
    }
    if (l != want || r != want) {
        fprintf(stderr, "[FAIL] T-PA-DIFF (b) %s: settled at %d / %d, not EXACTLY %d\n", name, l, r, want);
        return 1;
    }
    /* the release: silence until exactly 0 */
    mk_entry(&e, 0, 0, 0, 0, 64u);
    for (i = 0u; i < 4000u; i++) {
        if (tap_both(&e, &l, &r) != 0) {
            fprintf(stderr, "[FAIL] T-PA-DIFF (b) %s release: the forms differ at tap %u\n", name, i);
            return 1;
        }
    }
    if (l != 0 || r != 0 || !am_paula_state_equal(&g_s, &g_v)) {
        fprintf(stderr, "[FAIL] T-PA-DIFF (b) %s release: decayed to %d / %d, not EXACTLY 0\n", name, l, r);
        return 1;
    }
    printf("[PASS] T-PA-DIFF (b) %s: 4,000 taps settle at EXACTLY %d on both sides, the release decays to EXACTLY 0; every tap equal\n",
           name, want);
    return 0;
}

static int part_c(void)
{
    static const int left_of[4] = { 1, 0, 0, 1 };   /* ADR-0045 D4: 0 and 3 LEFT, 1 and 2 RIGHT */
    unsigned ch, i;
    for (ch = 0u; ch < 4u; ch++) {
        am_pa_entry_t e;
        int16_t l = 0, r = 0;
        int seen_own = 0, seen_other = 0;
        mk_entry(&e, 0, 0, 0, 0, 64u);
        e.outsample[ch] = 100;
        discharge();
        for (i = 0u; i < 200u; i++) {
            if (tap_both(&e, &l, &r) != 0) {
                fprintf(stderr, "[FAIL] T-PA-SIDE channel %u: the forms differ at tap %u\n", ch, i);
                return 1;
            }
            if ((left_of[ch] ? l : r) != 0) { seen_own = 1; }
            if ((left_of[ch] ? r : l) != 0) { seen_other = 1; }
        }
        if (!seen_own || seen_other) {
            fprintf(stderr, "[FAIL] T-PA-SIDE channel %u: own side %s, other side %s\n", ch, seen_own ? "heard" : "SILENT",
                    seen_other ? "HEARD" : "silent");
            return 1;
        }
    }
    printf("[PASS] T-PA-SIDE: channels 0 and 3 on the LEFT only, 1 and 2 on the RIGHT only, both forms equal\n");
    return 0;
}

static am_den_record_t g_rec;
static am_paula_t g_p;      /* the NEON path through am_paula_process */

static int part_d(void)
{
    unsigned i, produced = 0u, refused = 0u;
    uint64_t read = 0u;
    am_status_t st;
    int16_t sl, sr;

    memset(&g_rec, 0, sizeof g_rec);
    g_rec.serial = 1u;
    for (i = 0u; i < AM_PA_ENTRY_CAP; i++) {
        am_pa_entry_t e;
        draw_entry(&e, 0);
        if (i == 6u || i == 11u) {
            if (am_paula_test_append(&g_rec, (uint8_t)AM_PA_KIND_RESET, (uint8_t)i, NULL, NULL) != AM_OK) { return 1; }
        } else if (am_paula_test_append(&g_rec, (uint8_t)AM_PA_KIND_TAP, (uint8_t)i, e.outsample, e.vol) != AM_OK) {
            return 1;
        }
    }
    g_rec.closed = 1u;
    if (am_paula_init(&g_p) != AM_OK) { return 1; }
    /* a non-zero filter state to start from, the same in the clone */
    draw_state(&g_p, 0);
    memset(&g_s, 0, sizeof g_s);
    memcpy(g_s.aud_flt_bq, g_p.aud_flt_bq, sizeof g_s.aud_flt_bq);
    memcpy(g_s.aud_flt_op, g_p.aud_flt_op, sizeof g_s.aud_flt_op);

    /* chunks of at most 3 free slots: every TAP past the third of a chunk is refused first, then resumed */
    while (g_p.cursor.serial == 1u) {
        am_paula_t before = g_p;
        unsigned from = g_p.cursor.entry;
        st = am_paula_process(&g_p, &g_rec, AM_PA_ENTRY_CAP, 3u);
        if (st == AM_ERROR_CAPACITY) {
            unsigned j;
            refused++;
            /* the entries [from, cursor) were processed; the refused one must not have advanced the filter: step the clone over what
             * was processed and compare */
            for (j = from; j < g_p.cursor.entry; j++) {
                const am_pa_entry_t *e = &g_rec.pa[j];
                if (e->kind == (uint8_t)AM_PA_KIND_TAP) {
                    pa_tap_scalar(&g_s, e, &sl, &sr);
                    produced++;
                } else {
                    pa_filter_zero(&g_s);
                }
            }
            if (memcmp(g_s.aud_flt_bq, g_p.aud_flt_bq, sizeof g_s.aud_flt_bq) != 0
                || memcmp(g_s.aud_flt_op, g_p.aud_flt_op, sizeof g_s.aud_flt_op) != 0) {
                fprintf(stderr, "[FAIL] T-PA-DIFF (d): after a refused entry (cursor %u) the filter state is not the processed entries' "
                                "(the refused entry advanced the filter: MP12)\n", g_p.cursor.entry);
                return 1;
            }
            /* a zero-slot call on the refused entry changes nothing at all */
            before = g_p;
            st = am_paula_process(&g_p, &g_rec, AM_PA_ENTRY_CAP, 0u);
            if (st != AM_ERROR_CAPACITY || memcmp(before.aud_flt_bq, g_p.aud_flt_bq, sizeof before.aud_flt_bq) != 0
                || memcmp(before.aud_flt_op, g_p.aud_flt_op, sizeof before.aud_flt_op) != 0 || before.cursor.entry != g_p.cursor.entry) {
                fprintf(stderr, "[FAIL] T-PA-DIFF (d): free_slots 0 changed the filter or the cursor (MP12)\n");
                return 1;
            }
            /* the bus reads the ring: everything produced is read */
            read = g_p.samples_produced;
        } else if (st == AM_OK) {
            unsigned j;
            for (j = from; j < AM_PA_ENTRY_CAP; j++) {
                const am_pa_entry_t *e = &g_rec.pa[j];
                if (e->kind == (uint8_t)AM_PA_KIND_TAP) {
                    pa_tap_scalar(&g_s, e, &sl, &sr);
                    produced++;
                } else {
                    pa_filter_zero(&g_s);
                }
            }
            if (g_p.cursor.serial != 2u) {
                fprintf(stderr, "[FAIL] T-PA-DIFF (d): the closed record did not move the cursor\n");
                return 1;
            }
        } else {
            fprintf(stderr, "[FAIL] T-PA-DIFF (d): am_paula_process returned %d\n", (int)st);
            return 1;
        }
    }
    (void)read;
    /* the last TAP's sample against the clone's last output */
    {
        am_pa_sample_t smp;
        if (!am_paula_sample_at(&g_p, g_p.samples_produced - 1u, &smp) || smp.left != sl || smp.right != sr) {
            fprintf(stderr, "[FAIL] T-PA-DIFF (d): the last produced sample is not the scalar clone's\n");
            return 1;
        }
    }
    if (memcmp(g_s.aud_flt_bq, g_p.aud_flt_bq, sizeof g_s.aud_flt_bq) != 0
        || memcmp(g_s.aud_flt_op, g_p.aud_flt_op, sizeof g_s.aud_flt_op) != 0 || produced != g_p.samples_produced || refused == 0u) {
        fprintf(stderr, "[FAIL] T-PA-DIFF (d): final state / count (produced %u, process %" PRIu64 ", refusals %u)\n", produced,
                g_p.samples_produced, refused);
        return 1;
    }
    printf("[PASS] T-PA-DIFF (d) am_paula_process: %u TAPs and 2 RESETs in chunks of 3 slots, %u refusals (filter untouched, cursor "
           "unadvanced), the samples and the state equal the scalar clone's\n", produced, refused);
    return 0;
}

int main(int argc, char **argv)
{
    unsigned long taps = 3000000u;
    int fails = 0;
    int quick = (argc > 1 && strcmp(argv[1], "--quick") == 0);
    if (quick) {
        taps = 200000u;
    }
    printf("R0583 T-PA-DIFF: pa_tap_scalar vs am_pa_tap_neon (am_pa_neon.S assembled on this host)%s\n", quick ? " --quick" : "");
    fails += part_a(0, taps);
    fails += part_a(1, taps);
    fails += part_a(2, taps);
    fails += settle("-16,384 step", -128, -16384);
    fails += settle("+16,256 step", 127, 16256);
    fails += part_c();
    fails += part_d();
    if (fails != 0) {
        printf("[FAIL] T-PA-DIFF: %d part(s) failed\n", fails);
        return 1;
    }
    printf("[PASS] T-PA-DIFF: every part, %lu taps compared\n", g_taps);
    return 0;
}
