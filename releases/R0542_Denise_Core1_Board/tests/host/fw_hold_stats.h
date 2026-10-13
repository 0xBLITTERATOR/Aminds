/*
 * fw_hold_stats.h - R0542 A1 (ADR-0081 Amendment A1 D19.8, D21.4 (iii)-(iv), RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti
 * i gruppi; A1-Q2 a; A1-Q4 a."): THE HOLD'S STATISTICS, FOR THE HOST COPY ONLY. The image's wrapper (src/hal/rpi4/smp_den_worker_main_fw.c)
 * carries no counter and no knob (D19.8). test_den_worker_asm_w32 links a CONFIGURE-TIME COPY of that unit (CMakeLists.txt, the R0542 A1
 * block) in which, each substitution counted exactly once and a drifted source stopping the configure: cntpct_el0 is read as cntvct_el0 (as
 * test_den_worker_asm's copy); this header is included after "aminds/am_denise.h"; fw_stat_entry(p, g_fw.pprev) precedes `g_fw.pprev = p;`;
 * fw_stat_begin(p, r) follows `t0 = cntpct();` (a hold begins); fw_stat_exit(k, now - t0) precedes each of the three exits' `break;`
 * (k = 0 full, 1 quiet, 2 bound). Nothing else of the unit is changed: the code the counters observe is the image's.
 *
 * Written by the worker thread only (relaxed atomics); read by core 0's thread after am_machine_cores_stop.
 */
#ifndef R0542_FW_HOLD_STATS_H
#define R0542_FW_HOLD_STATS_H
#include <stdint.h>

typedef struct fw_hold_stats {
    uint64_t entries;      /* fw_hold calls */
    uint64_t holds;        /* holds begun */
    uint64_t unmoved;      /* holds begun although pub equalled the value the previous iteration saw (D19.1 forbids: must stay 0) */
    uint64_t below_trig;   /* holds begun at a lag below 4 (D19.1 forbids: must stay 0) */
    uint64_t by[3];        /* holds ended by (a) a full queue, (b) the quiet rule, (c) the bound */
    uint64_t ticks_total;  /* the counter's ticks spent holding */
    uint64_t ticks_max;    /* the longest hold */
    uint64_t last_unmoved; /* the current entry's pub equalled the previous iteration's (the shadow of `moved`, set at entry) */
} fw_hold_stats_t;
extern fw_hold_stats_t g_fwh;

static inline __attribute__((always_inline)) void fwh_add(uint64_t *w, uint64_t v) { __atomic_fetch_add(w, v, __ATOMIC_RELAXED); }
static inline __attribute__((always_inline)) void fw_stat_entry(uint64_t p, uint64_t prev)
{
    fwh_add(&g_fwh.entries, 1u);
    __atomic_store_n(&g_fwh.last_unmoved, (uint64_t)(p == prev), __ATOMIC_RELAXED);
}
static inline __attribute__((always_inline)) void fw_stat_begin(uint64_t p, uint64_t r)
{
    fwh_add(&g_fwh.holds, 1u);
    if (__atomic_load_n(&g_fwh.last_unmoved, __ATOMIC_RELAXED)) fwh_add(&g_fwh.unmoved, 1u);
    if (p <= r || p - r < 4u) fwh_add(&g_fwh.below_trig, 1u);
}
static inline __attribute__((always_inline)) void fw_stat_exit(unsigned k, uint64_t dt)
{
    uint64_t m = __atomic_load_n(&g_fwh.ticks_max, __ATOMIC_RELAXED);
    fwh_add(&g_fwh.by[k], 1u);
    fwh_add(&g_fwh.ticks_total, dt);
    if (dt > m) __atomic_store_n(&g_fwh.ticks_max, dt, __ATOMIC_RELAXED);
}
#endif
