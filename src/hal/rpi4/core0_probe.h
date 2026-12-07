/*
 * core0_probe.h - R0562 (his Q2 a, "R0562: Q1 a; Q2 a; Q3 a", Francesco 2026-11-15; releases/R0562_Core0_HAL/specs/core0_probe.md): THE CORE-0 PROBE.
 * A research option (AMINDS_CORE0_PROBE, OFF by default; AM_CORES_C0P) on the flip-core image: PMCCNTR_EL0 brackets around nine pieces of core 0's work, per 5 s window,
 * printed as [C0P] lines after the status line. Core 0 only. It reads one system register (through am_pmu_rpi4_c0p_now, the PMU's one home) and writes its own statics:
 * no machine word, no cross-core word. Whole-file guarded: with the option OFF this file is empty and core0_probe.c is not a source.
 * The slot order is the S line's order (one copy: core0_probe.c's k_c0p_names and tests/target/r0562_map.py's SLOTS; rule P6).
 */
#ifdef AM_CORES_C0P
#ifndef AMINDS_HAL_RPI4_CORE0_PROBE_H
#define AMINDS_HAL_RPI4_CORE0_PROBE_H

#include <stdint.h>
#include "am_pmu_rpi4.h"

enum c0p_slot {
    C0P_STEP,    /* am_machine_step whole (guest.c) */
    C0P_PRES,    /* am_bus_present, exclusive of the draw and the sink called inside it (__wrap_am_bus_present) */
    C0P_DRAW,    /* fb_on_line (am_fb_rpi4.c) */
    C0P_SINK,    /* audio_on_sample (am_audio_rpi4.c) */
    C0P_DRAIN,   /* ks_drain (guest.c) */
    C0P_BOUND,   /* on_boundary (guest.c) */
    C0P_FIELD,   /* on_field (guest.c) */
    C0P_CLEAN,   /* the dc cvac loop of am_fb_rpi4_fc_publish_closing (am_fb_rpi4.c); R0582 (ADR-0084 A-4, CC-9.5): that loop moved to core 2 and its bracket
                    was removed - the slot stays and prints 0 */
    C0P_PACE,    /* gov_field_at's throttle loop (main.c) */
    C0P_NSLOT
};

typedef struct c0p_acc {
    uint64_t n;      /* brackets closed */
    uint64_t sum;    /* cycles */
    uint64_t max;    /* the longest bracket, cycles */
} c0p_acc_t;

extern c0p_acc_t g_c0p[C0P_NSLOT];
extern uint64_t g_c0p_inner;    /* the cycles the draw and the sink spent: the present bracket's exclusion */
extern uint64_t g_c0p_lines;    /* line boundaries the loop saw in this window */

static inline uint64_t c0p_begin(void)
{
    return am_pmu_rpi4_c0p_now();
}

static inline void c0p_acc(unsigned s, uint64_t d)
{
    c0p_acc_t *a = &g_c0p[s];

    a->n++;
    a->sum += d;
    if (d > a->max) {
        a->max = d;
    }
}

static inline void c0p_end(unsigned s, uint64_t t0)
{
    c0p_acc(s, am_pmu_rpi4_c0p_now() - t0);
}

/* a bracket that sits inside the present drain: its call is added to the present bracket's exclusion */
static inline void c0p_end_inner(unsigned s, uint64_t t0)
{
    uint64_t d = am_pmu_rpi4_c0p_now() - t0;

    c0p_acc(s, d);
    g_c0p_inner += d;
}

/* the present bracket: (end - begin) less what the draw and the sink spent inside it since `inner0` */
static inline void c0p_end_excl(unsigned s, uint64_t t0, uint64_t inner0)
{
    c0p_acc(s, am_pmu_rpi4_c0p_now() - t0 - (g_c0p_inner - inner0));
}

static inline void c0p_line(void)
{
    g_c0p_lines++;
}

void c0p_calibrate(void);                   /* once, before the first window: the [C0P] cal line (specs/core0_probe.md section 6) */
void c0p_window_print(uint64_t t_sec);      /* at each status line: the W and S lines, then the accumulators cleared (section 5) */

#endif /* AMINDS_HAL_RPI4_CORE0_PROBE_H */
#endif /* AM_CORES_C0P */
