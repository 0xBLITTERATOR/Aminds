/*
 * am_audio_rs_window.c - see am_audio_rs_window.h for what each statistic
 * is for (ADR-0056 D8.5 as amended by A3).
 *
 * Pure arithmetic, by construction: no MMIO, no timer, no print. The
 * boot-image check asserts that (tools/check_rpi4_boot_image.sh), because
 * the producer runs inside the UART's and the mailbox's wait hooks and
 * anything that printed here would recurse.
 */
#include "am_audio_rs_window.h"

void am_audio_rs_window_reset(am_audio_rs_window_t *w)
{
    if (w == NULL) {
        return;
    }
    w->fields = 0u;
    w->step_min = AM_AUDIO_RS_WINDOW_NO_STEP;
    w->step_max = 0u;
    w->step_min5 = AM_AUDIO_RS_WINDOW_NO_STEP;
    w->step_max5 = 0u;
    w->step_end = AM_AUDIO_RS_WINDOW_NO_STEP;
    w->step_sum5 = 0u;
    w->step_n5 = 0u;
    w->lead_min5_us = 0;
    w->lead_end_us = 0;
    w->lead_at_step_min5_us = 0;
    w->lead_n5 = 0u;
    w->qdl_min5 = 0;
    w->qdl_max5 = 0;
    w->qdl_dmax5 = 0u;
    w->qdl_prev = 0;
    w->qdl_n5 = 0u;
    w->pending_fill = 0u;
    w->pending = 0;
    w->pending_new_min5 = 0;
}

int64_t am_audio_rs_window_qdl(uint32_t fill, int32_t lead_us)
{
    int64_t pairs = ((int64_t)lead_us * (int64_t)AM_AUDIO_RS_WINDOW_PAIRS_NUM)
                    / (int64_t)AM_AUDIO_RS_WINDOW_PAIRS_DEN;

    return (int64_t)fill - pairs;
}

void am_audio_rs_window_field(am_audio_rs_window_t *w,
                              uint32_t step, uint32_t fill)
{
    if (w == NULL) {
        return;
    }
    /* Since the prime (A2, unchanged). */
    if (step < w->step_min) {
        w->step_min = step;
    }
    if (step > w->step_max) {
        w->step_max = step;
    }
    w->step_end = step;

    /* From 250 fields after the prime (A2.2(3), unchanged), and A3's mean.
     * The count saturates: the window is "the 251st field onwards". */
    if (w->fields < AM_AUDIO_RS_WINDOW_SETTLE_FIELDS) {
        w->fields++;
        w->pending = 0;   /* pre-window fields carry no lead statistics */
        return;
    }
    /* A3.5's companion: the lead of the field that SET step_min5, filled
     * in by am_audio_rs_window_lead if this field is paced. "<" and not
     * "<=", so the FIRST field to reach the minimum keeps it - and a later
     * field that only TIES it does not take the companion away. */
    w->pending_new_min5 = 0;
    if (step < w->step_min5) {
        w->step_min5 = step;
        w->lead_at_step_min5_us = 0;
        w->pending_new_min5 = 1;
    }
    if (step > w->step_max5) {
        w->step_max5 = step;
    }
    w->step_sum5 += (uint64_t)step;
    w->step_n5++;

    w->pending_fill = fill;
    w->pending = 1;
}

void am_audio_rs_window_lead(am_audio_rs_window_t *w, int32_t lead_us)
{
    int64_t qdl;

    if (w == NULL || !w->pending) {
        return;   /* an unpaced field, or a lead with no field of its own */
    }
    w->pending = 0;

    if (w->lead_n5 == 0u || lead_us < w->lead_min5_us) {
        w->lead_min5_us = lead_us;
    }
    w->lead_end_us = lead_us;
    if (w->pending_new_min5) {
        w->lead_at_step_min5_us = lead_us;
        w->pending_new_min5 = 0;
    }
    w->lead_n5++;

    qdl = am_audio_rs_window_qdl(w->pending_fill, lead_us);
    if (w->qdl_n5 == 0u) {
        w->qdl_min5 = qdl;
        w->qdl_max5 = qdl;
    } else {
        int64_t d = qdl - w->qdl_prev;

        if (d < 0) {
            d = -d;
        }
        if ((uint64_t)d > (uint64_t)w->qdl_dmax5) {
            w->qdl_dmax5 = (uint32_t)d;
        }
        if (qdl < w->qdl_min5) {
            w->qdl_min5 = qdl;
        }
        if (qdl > w->qdl_max5) {
            w->qdl_max5 = qdl;
        }
    }
    w->qdl_prev = qdl;
    w->qdl_n5++;
}

void am_audio_rs_window_snapshot(const am_audio_rs_window_t *w,
                                 am_audio_rs_snapshot_t *out)
{
    if (w == NULL || out == NULL) {
        return;
    }
    out->step_min = w->step_min;
    out->step_max = w->step_max;
    out->step_min5 = w->step_min5;
    out->step_max5 = w->step_max5;
    out->step_end = w->step_end;
    out->step_mean5 = (w->step_n5 != 0u)
                      ? (uint32_t)(w->step_sum5 / (uint64_t)w->step_n5)
                      : AM_AUDIO_RS_WINDOW_NO_STEP;
    out->lead_min5_us = w->lead_min5_us;
    out->lead_end_us = w->lead_end_us;
    out->lead_at_step_min5_us = w->lead_at_step_min5_us;
    out->lead_n5 = w->lead_n5;
    out->qdl_min5 = w->qdl_min5;
    out->qdl_max5 = w->qdl_max5;
    out->qdl_dmax5 = w->qdl_dmax5;
    out->qdl_n5 = w->qdl_n5;
}
