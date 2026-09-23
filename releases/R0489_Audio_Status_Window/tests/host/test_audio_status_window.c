/*
 * test_audio_status_window.c - R0489, the audio status window (R-AUD1).
 *
 * WHY IT EXISTS. The Kickstart status line's `ratio` is a 5 s average; the
 * gaps Francesco hears at ratio=100 live inside the window. This release
 * adds a per-window block to ADR-0056 A3.5's pure instrument unit - the
 * ring's low-water mark, the rate controller's step range, the smallest
 * paced lead and the count of late fields - taken and emptied by the
 * status hook. The unit is pure arithmetic, so the block is checked here,
 * on the host, exactly as R0454's test_audio_rs_window.c checks the rest.
 *
 * WHAT IT ASSERTS (specs/audio_status_window.md §5): the min/max/count
 * arithmetic over a synthetic window; a negative lead counted as late;
 * the take returns the window and empties it; an unpaced field counts in
 * fields/fill_min/step and not in lead_n/late; the sentinels with no
 * field; a pre-settle field counts (no 250-field gate here); the take does
 * not disturb the A3.5 statistics; the reset clears the block.
 *
 * The unit is included, as test_audio_rs_window.c includes it.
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
    } else {
        printf("  [PASS] %s\n", what);
    }
}

static int snap_equal(const am_audio_rs_snapshot_t *a, const am_audio_rs_snapshot_t *b)
{
    return memcmp(a, b, sizeof *a) == 0;
}

int main(void)
{
    am_audio_rs_window_t w;
    am_audio_status_window_t sw;
    am_audio_rs_snapshot_t before, after;
    uint32_t i;

    printf("R0489 audio status window\n");

    /* 1. Empty window: sentinels. */
    am_audio_rs_window_reset(&w);
    am_audio_rs_window_status_take(&w, &sw);
    check(sw.fields == 0u && sw.lead_n == 0u && sw.late == 0u,
          "empty window counts nothing");
    check(sw.fill_min == AM_AUDIO_RS_WINDOW_NO_STEP &&
          sw.step_min == AM_AUDIO_RS_WINDOW_NO_STEP && sw.step_max == 0u,
          "empty window prints none for fill_min and step");

    /* 2. A synthetic window of 250 paced fields (pre-settle for A3.5, which
     *    must NOT matter here): fill descends 2,000 -> 1,751, step climbs
     *    65,500 -> 65,749, leads +500 us except three late fields. */
    for (i = 0u; i < 250u; i++) {
        int32_t lead = 500;

        if (i == 17u) lead = -120;
        if (i == 99u) lead = -3;
        if (i == 200u) lead = -4000;
        am_audio_rs_window_field(&w, 65500u + i, 2000u - i);
        am_audio_rs_window_lead(&w, lead);
    }
    am_audio_rs_window_status_take(&w, &sw);
    check(sw.fields == 250u, "250 fields counted, pre-settle included");
    check(sw.fill_min == 1751u, "fill_min is the window's low-water mark (1751)");
    check(sw.step_min == 65500u && sw.step_max == 65749u,
          "step range is the window's own (65500..65749)");
    check(sw.lead_n == 250u, "every paced field's lead counted");
    check(sw.late == 3u, "three fields with lead < 0 are late");
    check(sw.lead_min_us == -4000, "lead_min_us is the worst overrun (-4000)");

    /* 3. The take emptied it. */
    am_audio_rs_window_status_take(&w, &sw);
    check(sw.fields == 0u && sw.lead_n == 0u && sw.late == 0u &&
          sw.fill_min == AM_AUDIO_RS_WINDOW_NO_STEP &&
          sw.step_min == AM_AUDIO_RS_WINDOW_NO_STEP,
          "the take is the window boundary: the next take is empty");

    /* 4. Unpaced fields (no lead call) count in fields/fill/step only. */
    am_audio_rs_window_field(&w, 65530u, 1900u);
    am_audio_rs_window_field(&w, 65540u, 1800u);
    am_audio_rs_window_status_take(&w, &sw);
    check(sw.fields == 2u && sw.fill_min == 1800u &&
          sw.step_min == 65530u && sw.step_max == 65540u,
          "unpaced fields count in fields, fill_min and step");
    check(sw.lead_n == 0u && sw.late == 0u,
          "unpaced fields count in neither lead_n nor late");

    /* 5. A late lead of exactly 0 is NOT late; -1 is. */
    am_audio_rs_window_field(&w, 65536u, 1950u);
    am_audio_rs_window_lead(&w, 0);
    am_audio_rs_window_field(&w, 65536u, 1950u);
    am_audio_rs_window_lead(&w, -1);
    am_audio_rs_window_status_take(&w, &sw);
    check(sw.lead_n == 2u && sw.late == 1u && sw.lead_min_us == -1,
          "lead 0 is on time, lead -1 is late");

    /* 6. The take does not disturb A3.5's statistics: drive the unit past
     *    the settle edge, snapshot, take, snapshot again - identical. */
    am_audio_rs_window_reset(&w);
    for (i = 0u; i < 300u; i++) {
        am_audio_rs_window_field(&w, 65520u + (i % 7u), 1900u + (i % 11u));
        am_audio_rs_window_lead(&w, (int32_t)(300 - (int32_t)i));
    }
    am_audio_rs_window_snapshot(&w, &before);
    am_audio_rs_window_status_take(&w, &sw);
    am_audio_rs_window_snapshot(&w, &after);
    check(snap_equal(&before, &after),
          "the take leaves the A3.5 snapshot byte-identical");
    check(sw.fields == 300u && sw.lead_n == 300u && sw.late == 0u,
          "and the status window saw all 300 fields");
    check(w.step_n5 == 50u && before.lead_n5 == 50u,
          "A3.5's from-5 s window still starts at field 251 (50 counted)");

    /* 7. The reset clears the block. */
    am_audio_rs_window_field(&w, 65536u, 1000u);
    am_audio_rs_window_lead(&w, -50);
    am_audio_rs_window_reset(&w);
    am_audio_rs_window_status_take(&w, &sw);
    check(sw.fields == 0u && sw.late == 0u &&
          sw.fill_min == AM_AUDIO_RS_WINDOW_NO_STEP,
          "the reset clears the status window");

    printf("R0489 audio status window: %d checks, %d failures\n",
           g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
