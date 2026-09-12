/*
 * test_audio_rs_window.c - R0454, ADR-0056 Amendment A3 (RATIFIED
 * 2026-09-12), the Gate 3 addendum's host check of the elastic
 * controller's per-field instrument window.
 *
 * WHY IT EXISTS. A3's binding clause reads rs_step_end, and its whole
 * report-only apparatus - the leads, q_dl and q_dl_dmax5's three zones -
 * decides whether the account behind A3 survives its first reading on the
 * board. A2's own from-5 s pair was never host-checked, because it lived
 * inside the MMIO translation unit; A3.5 moves all of it into a pure unit
 * precisely so this test can exist.
 *
 * WHAT IT ASSERTS (A3.5): the step statistics and their 250-field edge;
 * rs_step_end; the mean; the leads, with a negative one; q_dl and its
 * largest field-to-field jump; that an unpaced field contributes to the
 * step statistics only; the reset; that the snapshot does not move under
 * later fields; and the two pre-declared sawtooth cases - a wrapping
 * ring-only sawtooth must reach the 86-pair trigger, and a no-wrap one of
 * 83-pair steps must stay under it.
 *
 * The unit is included, as test_pwm_dma_chain includes its own.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "am_audio_rs_window.c"

static int g_checks;
static int g_failures;

static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
    }
}

static void check_i64(int64_t got, int64_t want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %lld, want %lld\n", what,
               (long long)got, (long long)want);
    }
}

/* Fill the settle window: SETTLE_FIELDS fields that must count for the
 * since-prime statistics and for nothing else. */
static void settle(am_audio_rs_window_t *w, uint32_t step, uint32_t fill)
{
    unsigned i;

    for (i = 0; i < AM_AUDIO_RS_WINDOW_SETTLE_FIELDS; i++) {
        am_audio_rs_window_field(w, step, fill);
        am_audio_rs_window_lead(w, 3000);
    }
}

/* --- 1. The 250-field edge, and what crosses it ----------------------- */
static void test_settle_edge(void)
{
    am_audio_rs_window_t w;
    am_audio_rs_snapshot_t s;

    printf("1. the 250-field edge (A2.2(3), moved unchanged)\n");
    am_audio_rs_window_reset(&w);
    settle(&w, 65750u, 2400u);
    am_audio_rs_window_snapshot(&w, &s);
    check(s.step_min == 65750u && s.step_max == 65750u,
          "the since-prime range counts the settle fields");
    check(s.step_min5 == AM_AUDIO_RS_WINDOW_NO_STEP,
          "no from-5 s value before the 251st field");
    check(s.step_mean5 == AM_AUDIO_RS_WINDOW_NO_STEP,
          "no mean before the 251st field");
    check(s.lead_n5 == 0u && s.qdl_n5 == 0u,
          "no lead and no q_dl before the 251st field");

    /* The 251st field is the window's first. */
    am_audio_rs_window_field(&w, 65510u, 2265u);
    am_audio_rs_window_lead(&w, 3000);
    am_audio_rs_window_snapshot(&w, &s);
    check(s.step_min5 == 65510u && s.step_max5 == 65510u,
          "the 251st field opens the from-5 s range");
    check(s.qdl_n5 == 1u, "the 251st field's q_dl is the window's first");
    check(s.qdl_dmax5 == 0u,
          "no first difference crosses the window's edge");
}

/* --- 2. rs_step_end, the mean, and the minima's companion ------------- */
static void test_end_mean_companion(void)
{
    am_audio_rs_window_t w;
    am_audio_rs_snapshot_t s;

    printf("2. rs_step_end, rs_step_mean5, and the companion lead\n");
    am_audio_rs_window_reset(&w);
    settle(&w, 65700u, 2400u);

    am_audio_rs_window_field(&w, 65514u, 2266u);
    am_audio_rs_window_lead(&w, 3000);
    am_audio_rs_window_field(&w, 65456u, 2175u);   /* the dip: a short lead */
    am_audio_rs_window_lead(&w, 1400);
    am_audio_rs_window_field(&w, 65456u, 2266u);   /* a TIE, with another lead */
    am_audio_rs_window_lead(&w, 2900);
    am_audio_rs_window_field(&w, 65512u, 2265u);
    am_audio_rs_window_lead(&w, 3050);
    am_audio_rs_window_snapshot(&w, &s);

    check_i64(s.step_end, 65512, "rs_step_end is the last field's step");
    check_i64(s.step_min5, 65456, "the from-5 s minimum");
    check_i64(s.step_max5, 65514, "the from-5 s maximum");
    check_i64(s.step_mean5, (65514 + 65456 + 65456 + 65512) / 4,
              "the from-5 s mean");
    check_i64(s.lead_min5_us, 1400, "the smallest lead in the window");
    check_i64(s.lead_end_us, 3050, "the last paced field's lead");
    check_i64(s.lead_at_step_min5_us, 1400,
              "the companion lead is the FIRST minimum's, not the tie's");
}

/* --- 3. q_dl, with a negative lead ------------------------------------ */
static void test_qdl(void)
{
    am_audio_rs_window_t w;
    am_audio_rs_snapshot_t s;
    int64_t q_ref;

    printf("3. q_dl = fill - lead x 55,441.5/1e6, negative leads included\n");
    check_i64(am_audio_rs_window_qdl(2265u, 0), 2265, "a zero lead");
    check_i64(am_audio_rs_window_qdl(2265u, 1000),
              2265 - (1000LL * 110883) / 2000000, "a 1 ms lead is 55 pairs");
    check_i64(am_audio_rs_window_qdl(2100u, -10000),
              2100 - (-10000LL * 110883) / 2000000,
              "a Kickstart status field's negative lead RAISES q_dl");

    am_audio_rs_window_reset(&w);
    settle(&w, 65700u, 2400u);
    /* The A3.1 case: a field that finishes 2.9 ms late samples a queue
     * 161 pairs lower, and its step drops by about 104 units - but q_dl
     * barely moves, because the lead accounts for it. */
    am_audio_rs_window_field(&w, 65512u, 2265u);
    am_audio_rs_window_lead(&w, 3600);
    q_ref = am_audio_rs_window_qdl(2265u, 3600);
    am_audio_rs_window_field(&w, 65408u, 2265u - 161u);
    am_audio_rs_window_lead(&w, 700);
    am_audio_rs_window_snapshot(&w, &s);
    check(s.qdl_dmax5 <= 3u,
          "a pure lead dip leaves q_dl within a couple of pairs");
    check_i64(s.qdl_max5, q_ref, "q_dl's maximum is the first field's");
}

/* --- 4. An unpaced field, and the reset ------------------------------- */
static void test_unpaced_and_reset(void)
{
    am_audio_rs_window_t w;
    am_audio_rs_snapshot_t s;

    printf("4. an unpaced field counts for the step statistics only\n");
    am_audio_rs_window_reset(&w);
    settle(&w, 65700u, 2400u);
    am_audio_rs_window_field(&w, 65400u, 2200u);   /* no lead: unpaced */
    am_audio_rs_window_field(&w, 65510u, 2265u);
    am_audio_rs_window_lead(&w, 3000);
    am_audio_rs_window_snapshot(&w, &s);
    check_i64(s.step_min5, 65400, "the unpaced field is in the step range");
    check_i64(s.lead_n5, 1, "the unpaced field brought no lead");
    check_i64(s.qdl_n5, 1, "the unpaced field brought no q_dl");
    check_i64(s.lead_at_step_min5_us, 0,
              "an unpaced minimum has no companion lead");

    am_audio_rs_window_reset(&w);
    am_audio_rs_window_snapshot(&w, &s);
    check(s.step_min == AM_AUDIO_RS_WINDOW_NO_STEP && s.step_max == 0u
          && s.step_min5 == AM_AUDIO_RS_WINDOW_NO_STEP
          && s.step_end == AM_AUDIO_RS_WINDOW_NO_STEP
          && s.lead_n5 == 0u && s.qdl_n5 == 0u && s.qdl_dmax5 == 0u,
          "the reset clears every statistic (the prime, and reset_counters)");
}

/* --- 5. The snapshot does not move under later fields ----------------- */
static void test_snapshot_frozen(void)
{
    am_audio_rs_window_t w;
    am_audio_rs_snapshot_t s, s2;

    printf("5. the snapshot is a copy: Kickstart runs on after t = 60 s\n");
    am_audio_rs_window_reset(&w);
    settle(&w, 65700u, 2400u);
    am_audio_rs_window_field(&w, 65512u, 2265u);
    am_audio_rs_window_lead(&w, 3000);
    am_audio_rs_window_snapshot(&w, &s);
    /* The stage keeps running, as Kickstart's does after its declared run
     * end (A2.2(1)); the snapshot must not follow it. */
    am_audio_rs_window_field(&w, 64000u, 1000u);
    am_audio_rs_window_lead(&w, -12000);
    am_audio_rs_window_snapshot(&w, &s2);
    check_i64(s.step_end, 65512, "the taken snapshot keeps its end step");
    check(s2.step_end == 64000u, "a later snapshot does see the new field");
}

/* --- 6. The two pre-declared sawtooth cases (A3.5) -------------------- */
/*
 * A ring-only observable carries D6's 256-pair segment sawtooth. With the
 * model's PAL field (70,824 CCK = 19.968 ms) and a segment of 4.6175 ms,
 * the sample's phase advances 0.32441 of a segment each field: every field
 * jumps by 83.05 pairs, and a wrapping field - about one in three - by
 * 172.95. q_dl_dmax5 is a maximum, so the regression shows through the
 * wrap jumps, and the trigger at 86 pairs sits inside the separation
 * interval (39, 134].
 */
static void test_sawtooth(void)
{
    am_audio_rs_window_t w;
    am_audio_rs_snapshot_t s;
    unsigned i;
    double phase;

    printf("6. the sawtooth cases: the wrap fires 86, a no-wrap run does not\n");

    /* (a) The regression, at the derived phase advance. */
    am_audio_rs_window_reset(&w);
    settle(&w, 65510u, 2265u);
    phase = 0.0;
    for (i = 0; i < 400u; i++) {
        uint32_t fill;

        phase += 0.32441;
        while (phase >= 1.0) {
            phase -= 1.0;
        }
        fill = (uint32_t)(2100.0 + 256.0 * phase);
        am_audio_rs_window_field(&w, 65510u, fill);
        am_audio_rs_window_lead(&w, 3000);
    }
    am_audio_rs_window_snapshot(&w, &s);
    check(s.qdl_dmax5 >= 86u,
          "the wrapping sawtooth reaches the 86-pair trigger");
    check(s.qdl_dmax5 >= 170u && s.qdl_dmax5 <= 174u,
          "and it reaches it through the wrap jump, about 173 pairs");

    /* (b) A no-wrap sawtooth of 83-pair steps: the case that tests the
     * threshold's semantics, 83.05 < 86 < 134. */
    am_audio_rs_window_reset(&w);
    settle(&w, 65510u, 2265u);
    for (i = 0; i < 400u; i++) {
        uint32_t fill = (i & 1u) ? 2100u : 2183u;   /* 83 pairs apart */

        am_audio_rs_window_field(&w, 65510u, fill);
        am_audio_rs_window_lead(&w, 3000);
    }
    am_audio_rs_window_snapshot(&w, &s);
    check_i64(s.qdl_dmax5, 83, "a no-wrap 83-pair sawtooth reads 83");
    check(s.qdl_dmax5 < 86u, "and it stays under the trigger");
}

int main(void)
{
    printf("=== R0454 / ADR-0056 A3.5: the controller's instrument window ===\n");
    test_settle_edge();
    test_end_mean_companion();
    test_qdl();
    test_unpaced_and_reset();
    test_snapshot_frozen();
    test_sawtooth();
    printf("checks=%d failures=%d\n", g_checks, g_failures);
    if (g_failures != 0) {
        printf("FAIL\n");
        return 1;
    }
    printf("PASS\n");
    return 0;
}
