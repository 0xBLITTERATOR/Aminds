/*
 * R0583 T-DEN-DIFF (specs/neon_paths.md revision 4, NP-10.1; ADR-0094 D2, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)").
 *
 * THE CONTRACT IS THE SCALAR TEXT (NP-2.1): den_spr_step_scalar (src/machine/am_denise.c, STEP 1 and STEP 2 moved verbatim into a function)
 * and the kernel am_den_spr_step_neon (src/machine/am_den_neon.S, THIS host assembling THE SAME FILE the image assembles, NP-5.1 (ii)) are
 * run on two copies of the same am_denise_t and must leave the same bytes and return the same presence byte, for EVERY state and argument,
 * reachable or not.
 *
 * A SINGLE TRANSLATION UNIT (the R0443 / R0553 shape): this file #includes am_denise.c with AM_SIMD_NEON and AM_DENISE_SPR_NEON_SELFTEST, so
 * the static den_spr_step_scalar and den_sprites are reachable and the scalar text is compiled beside the kernel call; the kernel object is
 * linked in (CMake: src/machine/am_den_neon.S and r0583_den_shim.S on this target's sources). No aminds_machine link.
 *
 * PARTS (each prints one line; any mismatch prints the first case and the part fails; exit 1 if any part fails):
 *   (a) random states, three modes, >= 3,000,000 draws each: 0 reachable-shaped (counter 0..16, armed 0 or ANY non-zero byte, codes 0..3);
 *       1 the same with half the lanes' data words both zero (R0553's armed-with-zero-data shape); 2 ANY byte / halfword in every member of
 *       the two blocks (the unreachable states). The comparator forced to fire in about a third of the draws; q in 0..3; c in 0..511, and
 *       in an eighth of the draws any 16-bit value. Half the calls go through the DIRTY SHIM (bits 32-63 of q and 16-63 of c garbage:
 *       AAPCS64 leaves them unspecified; mutant MS22).
 *   (b) the exhaustive comparator: per lane, all 512 (pos & 0xFF, ctl & 1) x every c in 0..511 x armed in {0, 1, 2, 0x80, 0xFF}, the data
 *       words at the corners; even q (the comparator runs only there); 10,485,760 calls.
 *   (c) the exhaustive counter: per lane, all 256 counter values x both parities x match / no match.
 *   (d) the shifter sweep: per lane, spr_sr_a over all 65,536 values, spr_sr_b a mixed function of it, the counter 1..16 and 0.
 *   (e) the sequence: 2,000 whole lines of 908 periods, c as den_tick forms it (p = 2 hpos + (q >= 2); c = p + 454 in hpos 0, R0580), the
 *       two machines stepped in lock step and compared after EVERY period; a register write (pos/ctl/data/datb/armed) between periods with
 *       probability 1/64, as the replay's entries do.
 *   (f) the unit level (Gate 2 N-12): den_sprites itself with a POISONED *out_present and a state whose presence is 0 (MD16) and whose
 *       returned colour must be rgb (MD15); and the WHOLE sprite state byte for byte across a QUIET period, with a counter left non-zero on
 *       zero shifters (MD20: the kernel called where the scalar skips changes only that counter).
 *   (g) the selftest comparator inside den_sprites (the one T-REPLAY arms): 300,000 random calls of den_sprites, the hook must never fire.
 *
 * WHAT IS COMPARED PER CALL: the returned byte, and the bytes of the two blocks with 64 guard bytes on each side (the window holds every byte
 * either form writes); the WHOLE am_denise_t (memcmp) every 1,024th call of (a) and (e), and after every line of (e).
 *
 * Model in force: Opus 5.5 (gate-new-mechanism-implementation). Gate 3, 2026-12-08.
 */
#ifndef AM_SIMD_NEON
#define AM_SIMD_NEON 1
#endif
#define AM_DENISE_SPR_NEON_SELFTEST 1
#include "am_denise.c"

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

/* the comparator's hook (am_denise.c declares it under the selftest macro): counted here, never fatal */
static unsigned long g_hook_fired;
static unsigned g_hook_q;
static uint16_t g_hook_c;
void am_den_spr_neon_selftest_fail(const am_denise_t *den, unsigned q, uint16_t c, uint8_t present_neon, uint8_t present_scalar)
{
    (void)den;
    (void)present_neon;
    (void)present_scalar;
    if (g_hook_fired == 0u) {
        g_hook_q = q;
        g_hook_c = c;
    }
    g_hook_fired++;
}

/* r0583_den_shim.S: sets bits 32-63 of x2 and bits 16-63 of x3 from `garbage`, then branches to the kernel */
uint8_t r0583_den_dirty(const void *blk1, void *blk2, unsigned q, uint16_t c, uint64_t garbage);

static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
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

static am_denise_t g_s;   /* scalar machine */
static am_denise_t g_v;   /* NEON machine   */
static unsigned long g_calls;
static int g_dirty_toggle;

#define W_LO (offsetof(am_denise_t, spr_pos) - 64u)
#define W1_HI (offsetof(am_denise_t, spr_armed) + 8u + 64u)
#define W2_LO (offsetof(am_denise_t, spr_sr_a) - 64u)
#define W2_HI (offsetof(am_denise_t, spr_out) + 8u + 64u)

/* the two windows only: the two machines are equal outside them (they start equal and neither form writes outside its blocks, which the
 * periodic whole-struct memcmp checks); copying 16 KB per call would make the exhaustive parts take hours */
static void copy_win(am_denise_t *dst, const am_denise_t *src)
{
    memcpy((uint8_t *)dst + W_LO, (const uint8_t *)src + W_LO, W1_HI - W_LO);
    memcpy((uint8_t *)dst + W2_LO, (const uint8_t *)src + W2_LO, W2_HI - W2_LO);
}

static uint8_t neon_call(am_denise_t *d, unsigned q, uint16_t c)
{
    g_dirty_toggle ^= 1;
    if (g_dirty_toggle) {
        return r0583_den_dirty(&d->spr_pos[0], &d->spr_sr_a[0], q, c, rnd64() | 0x8000000000000001ull);
    }
    return am_den_spr_step_neon(&d->spr_pos[0], &d->spr_sr_a[0], q, c);
}

/* one step on both machines; returns 0 on equality */
static int step_both(unsigned q, uint16_t c, int full)
{
    uint8_t ps = den_spr_step_scalar(&g_s, q, c);
    uint8_t pv = neon_call(&g_v, q, c);
    const uint8_t *a = (const uint8_t *)&g_s;
    const uint8_t *b = (const uint8_t *)&g_v;

    g_calls++;
    if (ps != pv) {
        return 1;
    }
    if (memcmp(a + W_LO, b + W_LO, W1_HI - W_LO) != 0 || memcmp(a + W2_LO, b + W2_LO, W2_HI - W2_LO) != 0) {
        return 2;
    }
    if (full || (g_calls & 1023u) == 0u) {
        if (memcmp(a, b, sizeof(am_denise_t)) != 0) {
            return 3;
        }
    }
    return 0;
}

static void dump_lane_state(const char *tag, const am_denise_t *d)
{
    unsigned n;
    fprintf(stderr, "  %s:", tag);
    for (n = 0u; n < 8u; n++) {
        fprintf(stderr, " [%u pos=%04x ctl=%04x d=%04x db=%04x arm=%02x a=%04x b=%04x left=%02x out=%02x]", n, d->spr_pos[n], d->spr_ctl[n],
                d->spr_data[n], d->spr_datb[n], d->spr_armed[n], d->spr_sr_a[n], d->spr_sr_b[n], d->spr_sr_left[n], d->spr_out[n]);
    }
    fprintf(stderr, "\n");
}

static uint16_t hstart_of(const am_denise_t *d, unsigned n)
{
    return (uint16_t)(((d->spr_pos[n] & 0x00FFu) << 1) | (d->spr_ctl[n] & 1u));
}

static void draw_state(am_denise_t *d, int mode)
{
    unsigned n;
    for (n = 0u; n < 8u; n++) {
        d->spr_pos[n] = (uint16_t)rnd64();
        d->spr_ctl[n] = (uint16_t)rnd64();
        d->spr_data[n] = (uint16_t)rnd64();
        d->spr_datb[n] = (uint16_t)rnd64();
        d->spr_sr_a[n] = (uint16_t)rnd64();
        d->spr_sr_b[n] = (uint16_t)rnd64();
        if (mode == 2) {
            d->spr_armed[n] = (uint8_t)rnd64();
            d->spr_sr_left[n] = (uint8_t)rnd64();
            d->spr_out[n] = (uint8_t)rnd64();
        } else {
            d->spr_armed[n] = (rnd64() & 1u) ? 0u : (uint8_t)(1u + rndn(255u));
            d->spr_sr_left[n] = (uint8_t)rndn(17u);
            d->spr_out[n] = (uint8_t)rndn(4u);
            if (mode == 1 && (rnd64() & 1u)) {
                d->spr_data[n] = 0u;
                d->spr_datb[n] = 0u;
            }
        }
    }
}

static uint16_t draw_c(const am_denise_t *d)
{
    unsigned r = rndn(24u);
    if (r < 8u) {                       /* about a third: force a lane's comparator to fire */
        return hstart_of(d, r);
    }
    if (r < 11u) {                      /* an eighth: any 16-bit value */
        return (uint16_t)rnd64();
    }
    return (uint16_t)rndn(512u);
}

static int fail_report(const char *part, unsigned long i, unsigned q, uint16_t c, int why, const am_denise_t *before)
{
    fprintf(stderr, "[FAIL] %s: call %lu q=%u c=%u (0x%04x): %s\n", part, i, q, c, c,
            why == 1 ? "presence byte differs" : why == 2 ? "block bytes differ" : "whole am_denise_t differs");
    if (before != NULL) {
        dump_lane_state("before", before);
    }
    dump_lane_state("scalar", &g_s);
    dump_lane_state("neon  ", &g_v);
    return 1;
}

static am_denise_t g_before;

/* (a) */
static int part_a(int mode, unsigned long draws)
{
    unsigned long i;
    for (i = 0u; i < draws; i++) {
        unsigned q = rndn(4u);
        uint16_t c;
        int why;
        draw_state(&g_s, mode);
        c = draw_c(&g_s);
        if (mode != 2 && rndn(3u) == 0u) {
            /* make sure the forced lane is armed in the reachable-shaped modes */
            unsigned n;
            for (n = 0u; n < 8u; n++) {
                if (hstart_of(&g_s, n) == c && g_s.spr_armed[n] == 0u) {
                    g_s.spr_armed[n] = (uint8_t)(1u + rndn(255u));
                }
            }
        }
        copy_win(&g_v, &g_s);
        copy_win(&g_before, &g_s);
        why = step_both(q, c, 0);
        if (why != 0) {
            char tag[32];
            snprintf(tag, sizeof tag, "(a) mode %d", mode);
            return fail_report(tag, i, q, c, why, &g_before);
        }
    }
    printf("[PASS] T-DEN-DIFF (a) mode %d: %lu random draws, presence and bytes equal\n", mode, draws);
    return 0;
}

/* (b) */
static int part_b(void)
{
    static const uint8_t armed[5] = { 0u, 1u, 2u, 0x80u, 0xFFu };
    static const uint16_t corners[4] = { 0x0000u, 0xFFFFu, 0x8000u, 0x0001u };
    unsigned long count = 0u;
    unsigned lane, h, cc, ai;

    draw_state(&g_s, 0);
    for (lane = 0u; lane < 8u; lane++) {
        for (h = 0u; h < 512u; h++) {
            for (ai = 0u; ai < 5u; ai++) {
                for (cc = 0u; cc < 512u; cc++) {
                    unsigned q = (rnd64() & 1u) ? 0u : 2u;
                    int why;
                    draw_state(&g_s, 0);
                    g_s.spr_pos[lane] = (uint16_t)((rnd64() & 0xFF00u) | (h >> 1));
                    g_s.spr_ctl[lane] = (uint16_t)((rnd64() & 0xFFFEu) | (h & 1u));
                    g_s.spr_armed[lane] = armed[ai];
                    g_s.spr_data[lane] = corners[cc & 3u];
                    g_s.spr_datb[lane] = corners[(cc >> 2) & 3u];
                    copy_win(&g_v, &g_s);
                    copy_win(&g_before, &g_s);
                    why = step_both(q, (uint16_t)cc, 0);
                    count++;
                    if (why != 0) {
                        return fail_report("(b) exhaustive comparator", count, q, (uint16_t)cc, why, &g_before);
                    }
                }
            }
        }
    }
    printf("[PASS] T-DEN-DIFF (b) exhaustive comparator: %lu calls (8 lanes x 512 hstart x 5 armed x 512 c)\n", count);
    return 0;
}

/* (c) */
static int part_c(void)
{
    unsigned long count = 0u;
    unsigned lane, left, par, m;
    for (lane = 0u; lane < 8u; lane++) {
        for (left = 0u; left < 256u; left++) {
            for (par = 0u; par < 2u; par++) {
                for (m = 0u; m < 2u; m++) {
                    unsigned q = par + 2u * (unsigned)(rnd64() & 1u);
                    uint16_t c;
                    int why;
                    draw_state(&g_s, 0);
                    g_s.spr_sr_left[lane] = (uint8_t)left;
                    g_s.spr_armed[lane] = m ? (uint8_t)(1u + rndn(255u)) : 0u;
                    c = hstart_of(&g_s, lane);
                    copy_win(&g_v, &g_s);
                    copy_win(&g_before, &g_s);
                    why = step_both(q, c, 0);
                    count++;
                    if (why != 0) {
                        return fail_report("(c) exhaustive counter", count, q, c, why, &g_before);
                    }
                }
            }
        }
    }
    printf("[PASS] T-DEN-DIFF (c) exhaustive counter: %lu calls (8 lanes x 256 counters x 2 parities x match / no match)\n", count);
    return 0;
}

/* (d) */
static int part_d(void)
{
    unsigned long count = 0u;
    unsigned lane, v;
    for (lane = 0u; lane < 8u; lane++) {
        for (v = 0u; v < 65536u; v++) {
            uint16_t c;
            int why;
            draw_state(&g_s, 0);
            g_s.spr_sr_a[lane] = (uint16_t)v;
            g_s.spr_sr_b[lane] = (uint16_t)((v * 40503u) ^ (v >> 3) ^ 0x5A5Au);
            g_s.spr_sr_left[lane] = (uint8_t)((v & 15u) == 0u ? 0u : 1u + (v % 16u));
            g_s.spr_armed[lane] = 0u;          /* no reload on this lane: the sweep is of the shifter */
            c = (uint16_t)rndn(512u);
            copy_win(&g_v, &g_s);
            copy_win(&g_before, &g_s);
            why = step_both(0u, c, 0);
            count++;
            if (why != 0) {
                return fail_report("(d) shifter sweep", count, 0u, c, why, &g_before);
            }
        }
    }
    printf("[PASS] T-DEN-DIFF (d) shifter sweep: %lu calls (8 lanes x 65,536 values)\n", count);
    return 0;
}

/* (e) */
static int part_e(unsigned lines)
{
    unsigned line, hpos, q;
    unsigned long periods = 0u;
    for (line = 0u; line < lines; line++) {
        draw_state(&g_s, (line % 3u == 2u) ? 1 : 0);
        memcpy(&g_v, &g_s, sizeof g_s);
        for (hpos = 0u; hpos < 227u; hpos++) {
            uint16_t koff = (hpos == 0u) ? 454u : 0u;
            for (q = 0u; q < 4u; q++) {
                uint16_t p = (uint16_t)(2u * hpos + ((q >= 2u) ? 1u : 0u));
                uint16_t c = (uint16_t)(p + koff);
                int why;
                if (rndn(64u) == 0u) {
                    /* a register write between periods, applied to both machines alike */
                    unsigned n = rndn(8u);
                    unsigned which = rndn(5u);
                    uint16_t val = (uint16_t)rnd64();
                    if (which == 0u) { g_s.spr_pos[n] = g_v.spr_pos[n] = val; }
                    else if (which == 1u) { g_s.spr_ctl[n] = g_v.spr_ctl[n] = val; g_s.spr_armed[n] = g_v.spr_armed[n] = 0u; }
                    else if (which == 2u) { g_s.spr_data[n] = g_v.spr_data[n] = val; g_s.spr_armed[n] = g_v.spr_armed[n] = 1u; }
                    else if (which == 3u) { g_s.spr_datb[n] = g_v.spr_datb[n] = val; }
                    else { g_s.spr_pos[n] = g_v.spr_pos[n] = (uint16_t)((val & 0xFF00u) | (p >> 1)); }
                }
                copy_win(&g_before, &g_s);
                why = step_both(q, c, 0);
                periods++;
                if (why != 0) {
                    fprintf(stderr, "  line %u hpos %u q %u\n", line, hpos, q);
                    return fail_report("(e) sequence", periods, q, c, why, &g_before);
                }
            }
        }
        if (memcmp(&g_s, &g_v, sizeof g_s) != 0) {
            return fail_report("(e) sequence, line end", periods, 0u, 0u, 3, NULL);
        }
    }
    printf("[PASS] T-DEN-DIFF (e) sequence: %u lines x 908 periods = %lu periods, compared after every period\n", lines, periods);
    return 0;
}

/* (f) */
static int part_f(void)
{
    uint8_t present;
    uint16_t rgb;
    unsigned n;
    int fails = 0;

    /* MD16 / MD15: presence 0 on a non-quiet state, *out_present poisoned; the colour returned must be rgb */
    memset(&g_v, 0, sizeof g_v);
    g_v.den_spr_quiet = 0u;
    for (n = 0u; n < 8u; n++) {
        g_v.spr_pos[n] = 0x00FFu;          /* hstart 510: c = 100 never matches */
        g_v.spr_armed[n] = 1u;
        g_v.spr_data[n] = 0x1234u;
    }
    present = 0xA5u;
    rgb = den_sprites(&g_v, 0u, 100u, 1, 0x0ABCu, 3u, 1u, 0u, &present);
    if (present != 0u) {
        fprintf(stderr, "[FAIL] T-DEN-DIFF (f) MD16: *out_present left at 0x%02x (must be written 0 before the early return)\n", present);
        fails++;
    }
    if (rgb != 0x0ABCu) {
        fprintf(stderr, "[FAIL] T-DEN-DIFF (f) MD15: the presence-0 return gave 0x%04x, not rgb 0x0abc\n", rgb);
        fails++;
    }
    /* the same on an odd period (STEP 1 does not run) */
    present = 0x5Au;
    rgb = den_sprites(&g_v, 3u, 101u, 0, 0x0123u, 0u, 0u, 0u, &present);
    if (present != 0u || rgb != 0x0123u) {
        fprintf(stderr, "[FAIL] T-DEN-DIFF (f) MD15/MD16 odd q: present 0x%02x rgb 0x%04x\n", present, rgb);
        fails++;
    }

    /* MD20: a QUIET period with a counter non-zero on zero shifters and a matching armed zero-data channel: the WHOLE sprite state must be
     * unchanged (the scalar skips; the kernel would reload and decrement) */
    memset(&g_v, 0, sizeof g_v);
    g_v.den_spr_quiet = 1u;
    g_v.spr_sr_left[0] = 5u;
    g_v.spr_sr_left[3] = 16u;
    g_v.spr_pos[2] = 0x0010u;
    g_v.spr_armed[2] = 1u;               /* armed, data 0: admitted by D1-A1's predicate */
    memcpy(&g_before, &g_v, sizeof g_v);
    present = 0x77u;
    rgb = den_sprites(&g_v, 0u, 0x20u, 1, 0x0F00u, 0u, 0u, 0u, &present);
    if (memcmp(&g_before, &g_v, sizeof g_v) != 0) {
        fprintf(stderr, "[FAIL] T-DEN-DIFF (f) MD20: a quiet period changed Denise's state (left[0]=%u left[3]=%u left[2]=%u)\n",
                g_v.spr_sr_left[0], g_v.spr_sr_left[3], g_v.spr_sr_left[2]);
        fails++;
    }
    if (present != 0u || rgb != 0x0F00u) {
        fprintf(stderr, "[FAIL] T-DEN-DIFF (f) quiet period: present 0x%02x rgb 0x%04x\n", present, rgb);
        fails++;
    }
    if (fails == 0) {
        printf("[PASS] T-DEN-DIFF (f) unit level: poisoned *out_present written 0, rgb returned, a quiet period leaves the whole state unchanged\n");
    }
    return fails != 0;
}

/* (g) */
static int part_g(unsigned long calls)
{
    unsigned long i;
    g_hook_fired = 0u;
    for (i = 0u; i < calls; i++) {
        uint8_t present = 0xEEu;
        unsigned q = rndn(4u);
        uint16_t c;
        draw_state(&g_v, (int)(i % 3u));
        g_v.den_spr_quiet = 0u;
        c = draw_c(&g_v);
        (void)den_sprites(&g_v, q, c, (int)(rnd64() & 1u), (uint16_t)rnd64(), (uint8_t)rndn(64u), (uint8_t)rndn(8u), (uint8_t)rndn(8u),
                          &present);
    }
    if (g_hook_fired != 0u) {
        fprintf(stderr, "[FAIL] T-DEN-DIFF (g) the selftest comparator fired %lu times (first q=%u c=%u)\n", g_hook_fired, g_hook_q, g_hook_c);
        return 1;
    }
    printf("[PASS] T-DEN-DIFF (g) den_sprites' selftest comparator: %lu calls, never fired\n", calls);
    return 0;
}

int main(int argc, char **argv)
{
    unsigned long draws = 3000000u;
    unsigned lines = 2000u;
    int fails = 0;
    int quick = (argc > 1 && strcmp(argv[1], "--quick") == 0);

    if (quick) {
        draws = 200000u;
        lines = 100u;
    }
    printf("R0583 T-DEN-DIFF: den_spr_step_scalar vs am_den_spr_step_neon (am_den_neon.S assembled on this host)%s\n", quick ? " --quick" : "");
    fails += part_a(0, draws);
    fails += part_a(1, draws);
    fails += part_a(2, draws);
    fails += quick ? 0 : part_b();
    fails += part_c();
    fails += part_d();
    fails += part_e(lines);
    fails += part_f();
    fails += part_g(quick ? 30000u : 300000u);
    if (fails != 0) {
        printf("[FAIL] T-DEN-DIFF: %d part(s) failed\n", fails);
        return 1;
    }
    printf("[PASS] T-DEN-DIFF: every part, %lu kernel calls compared\n", g_calls);
    return 0;
}
