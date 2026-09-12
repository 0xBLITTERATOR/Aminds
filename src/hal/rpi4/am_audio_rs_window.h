/*
 * am_audio_rs_window.h - the elastic controller's per-field instrument
 * window (ADR-0056 D8.5 as amended by A3, RATIFIED 2026-09-12).
 *
 * WHY THIS IS ITS OWN TRANSLATION UNIT (A3.5). Everything here is
 * arithmetic on numbers the caller supplies: no MMIO, no timer read, no
 * print. That is what lets it be compiled for the host and checked by
 * releases/R0454_Audio_DMA_Delivery/tests/host/test_audio_rs_window.c,
 * which A2's rs_step window never was (gate3_addendum_a2.md). The device
 * (am_audio_rpi4.c) feeds it the step and the fill it sampled; the
 * governor (main.c) feeds it that field's LEAD.
 *
 * WHAT IT RECORDS, and why each one exists:
 *  - the step's range since the prime, and from 250 fields after it
 *    (A2.2(3)'s rs_step_min5/max5, moved here unchanged);
 *  - rs_step_end, the step of the last field before the run's end. A3's
 *    binding clause reads THIS against R0447's end-of-run band, because
 *    R0447's band is itself made of end-of-run values;
 *  - rs_step_mean5, reported (A3.4 alternative (f));
 *  - the LEAD (the field's deadline minus the instant the controller
 *    sampled the queue, signed microseconds) and, from it, q_dl - the
 *    queue referred to the deadline:
 *
 *        q_dl = fill - lead_us * 55,441.5 / 1e6 pairs
 *
 *    The controller samples after the field's compute and its flip, so a
 *    field that finishes late samples a queue that the PWM has drained
 *    further: 55.44 pairs per ms of lead, 35.5 rs_step units per ms
 *    (A3.1). q_dl removes that term by construction, so what is left is
 *    the queue's own motion.
 *  - q_dl's range and its largest field-to-field jump, q_dl_dmax5. A3.5
 *    reads it in three zones: at or under the correct-run bound (39
 *    pairs, 46 on Kickstart) the lead account is confirmed; between that
 *    and 86 there is an unmodelled term; at or above 86 - the ring-only
 *    sawtooth's wrap jump is about 173 - a D6 regression, a failed lead
 *    account, or a drop or read anomaly. It is REPORT-ONLY at the first
 *    reading (Francesco, 2026-09-12: "Non vincolante").
 */
#ifndef AM_AUDIO_RS_WINDOW_H
#define AM_AUDIO_RS_WINDOW_H

#include <stddef.h>
#include <stdint.h>

/* A2.2(3): the from-5 s statistics start after this many fields, counted
 * in Amiga time by the per-field controller itself (no timer read). */
#define AM_AUDIO_RS_WINDOW_SETTLE_FIELDS 250u

/* 55,441.5 pairs/s as an exact integer ratio of microseconds:
 * 110,883 / 2,000,000 pairs per µs (27 MHz / 487, ADR-0056 D8/R0447). */
#define AM_AUDIO_RS_WINDOW_PAIRS_NUM 110883
#define AM_AUDIO_RS_WINDOW_PAIRS_DEN 2000000

/* "No value": the same sentinels D8's line already prints as `none`. */
#define AM_AUDIO_RS_WINDOW_NO_STEP 0xFFFFFFFFu

typedef struct am_audio_rs_window {
    uint32_t fields;        /* fields since the prime, saturating at SETTLE_FIELDS */
    uint32_t step_min;      /* since the prime; NO_STEP = no field yet */
    uint32_t step_max;
    uint32_t step_min5;     /* from SETTLE_FIELDS on; NO_STEP = none */
    uint32_t step_max5;
    uint32_t step_end;      /* the last field's step; NO_STEP = no field yet */
    uint64_t step_sum5;     /* the from-5 s mean's sum and count */
    uint32_t step_n5;
    int32_t  lead_min5_us;      /* the smallest lead in the window */
    int32_t  lead_end_us;       /* the last paced field's lead */
    int32_t  lead_at_step_min5_us;  /* the lead of the field that set step_min5 */
    uint32_t lead_n5;           /* paced fields counted in the window */
    int64_t  qdl_min5;
    int64_t  qdl_max5;
    uint32_t qdl_dmax5;     /* the largest |delta q_dl| between consecutive counted fields */
    int64_t  qdl_prev;
    uint32_t qdl_n5;
    /* The field just recorded, waiting for its lead: A3.5's contract says
     * the lead pairs with the fill and step of the controller call just
     * made, never with a fresh read. */
    uint32_t pending_fill;
    int      pending;
    int      pending_new_min5;  /* this field SET step_min5, so its lead is the companion */
} am_audio_rs_window_t;

/* The snapshot D8's line prints, taken at the run's end. */
typedef struct am_audio_rs_snapshot {
    uint32_t step_min;
    uint32_t step_max;
    uint32_t step_min5;
    uint32_t step_max5;
    uint32_t step_end;
    uint32_t step_mean5;    /* NO_STEP when the window counted no field */
    int32_t  lead_min5_us;
    int32_t  lead_end_us;
    int32_t  lead_at_step_min5_us;
    uint32_t lead_n5;       /* 0 = no paced field in the window: the leads print `none` */
    int64_t  qdl_min5;
    int64_t  qdl_max5;
    uint32_t qdl_dmax5;
    uint32_t qdl_n5;        /* 0 = no q_dl in the window */
} am_audio_rs_snapshot_t;

/* The prime, and am_audio_rpi4_reset_counters. */
void am_audio_rs_window_reset(am_audio_rs_window_t *w);

/* One controller field: the step it just set, and the queue fill it
 * sampled. Called on EVERY field, paced or not. */
void am_audio_rs_window_field(am_audio_rs_window_t *w,
                              uint32_t step, uint32_t fill);

/* That field's lead, in signed microseconds, on a PACED field only. A
 * field with no lead contributes to the step statistics and to nothing
 * else. */
void am_audio_rs_window_lead(am_audio_rs_window_t *w, int32_t lead_us);

/* q_dl for one (fill, lead) pair, exposed for the host test. */
int64_t am_audio_rs_window_qdl(uint32_t fill, int32_t lead_us);

void am_audio_rs_window_snapshot(const am_audio_rs_window_t *w,
                                 am_audio_rs_snapshot_t *out);

#endif /* AM_AUDIO_RS_WINDOW_H */
