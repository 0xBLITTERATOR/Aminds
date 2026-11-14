/*
 * board_cores.h - R0542 (ADR-0081 D7, D17, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."):
 * THE HAL PRINTERS OF THE CORES STAGE and its deadline hook. Compiled only into images built with AMINDS_SMP_CORES.
 *
 * IT TAKES NO MACHINE POINTER (ADR-0081 D17.3 (d); ADR-0072 D9 as amended by declaration, A-Q2 (a)): its inputs are plain integers the
 * Kickstart stage copies from the machine (board_cores_obs_t) and the stall record by value (am_cores_stall_t). It includes
 * aminds/am_cores.h (the stall record's and the clock hook's types) and no other machine header. tests/check_cores_board_structure.sh
 * (R0542 Part B) pins it; row (7c) of tests/check_component_observation.sh lists every read the stage makes for it.
 */
#ifndef AMINDS_HAL_RPI4_BOARD_CORES_H
#define AMINDS_HAL_RPI4_BOARD_CORES_H

#include <stdint.h>
#include "aminds/am_cores.h"

/* ADR-0080 D10.3 (ratified, restated by ADR-0081 D12 and A-Q1 (xlv)): the board's clock hook - now = CNTPCT_EL0 (54 MHz), Delta =
 * 100 ms, Delta_lock = 1 ms, in ticks. A worst replay above Delta / 100 is a defect and raises Delta (R-K-WORST-REPLAY, ADR-0081 D12). */
#define BOARD_CORES_DELTA       5400000u
#define BOARD_CORES_DELTA_LOCK  54000u
am_cores_clock_t board_cores_clock(void);

/* ADR-0081 D7.4: where the stall record was returned - the FATAL line's site= */
#define BOARD_CORES_SITE_STEP   0u   /* am_machine_step                                         */
#define BOARD_CORES_SITE_STATUS 1u   /* the drain behind the status print's colour[0] read       */
#define BOARD_CORES_SITE_SWITCH 2u   /* am_machine_cores_set_class's P -> S drain (K images)     */
/* `FATAL cores-stall wait=<name> awaited=N replayed=N pub=N bus=N paula=N pending=N elapsed=N site=<step|status|switch>`, with
 * ` lock=<0|1|2> holder=<1|2>` iff wait=lock (ADR-0080 D10.4 as annotated by ADR-0081 D7.4); every cores image */
void board_cores_fatal_line(const am_cores_stall_t *sr, unsigned site);

/* ADR-0081 D7.2, D17.3 (d): the nine machine words the stage copies (plain lvalue reads, class (I)) for the cores: block and, in K, the
 * field-end read. fqw/ww/mw and their ticks are cumulative since am_machine_cores_start; wws = wait_spun[AM_CORES_W_WRAP]. */
typedef struct board_cores_obs {
    uint64_t fqw, ww, wws, mw, fqt, wwt, mwt, pub, repl;
} board_cores_obs_t;

#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)
/* ADR-0081 D7.1-D7.2 (the guard: H, W and K print it, image C does not): the status line's last field,
 * ` cores: kind=<h|w|k> fqw=N ww=N wws=N mw=N fqt=N wwt=N mwt=N pend=N stkhw=N` - pend = pub > repl ? pub - repl : 0 (C5); stkhw = core 1's
 * stack high-water mark in bytes (ADR-0081 D2.5). No newline: the stage ends the line. */
void board_cores_status_print(const board_cores_obs_t *o);
#endif

#ifdef AM_CORES_SWITCH
/* R0542 Part B (ADR-0081 D10, D11, D12; SPEC 5.2, 6.3-6.6): THE TRIPWIRE IMAGE'S INSTRUMENT, core 0's half (core 1's is the K wrapper and
 * the PMU pair). Declared in Part A because the stage's K wiring (SPEC 5.5.2 item 5) is part of the stage wiring of commit A5.
 *   board_cores_k_class(k)          the class of the interval that begins at the read that makes watch.fields == k: "SSPSSPSSPSSPPPPP"[k %
 *                                   16] == 'P' (ADR-0079 D5.3; ADR-0081 D10.1)
 *   board_cores_k_class_fatal(k)    `FATAL cores-class refused class=<P|S> field=<k>` - a non-stall refusal of the switch, an instrument stop
 *   board_cores_k_field_end(o, k, s) the field-end read (D10.5), after on_field: PMCCNTR (isb-synchronised), CNTPCT, core 0's six events,
 *                                   the copied wait counters and pub / replayed_serial, core 1's wake counter and the ee cell; the
 *                                   differences from the previous read are the interval that ends, charged to the class that ended, and
 *                                   added to that class's window accumulators only if the interval is COUNTED (D10.6: no print inside it
 *                                   or in the 31 before it, tested here, before the decrement; the first interval is never counted). s is
 *                                   the line watch's serial: an interval's lines are its serial difference (R0536's way, ADR-0079 D5.2).
 *   board_cores_k_status(o, t)      after the status line's newline: the three [CK] lines of the window labelled t (P, S, core 1) and, at
 *                                   t = 200, the [CH] line (the pooled P histogram of the windows 185-200); it taints and resets the window
 *   board_cores_k_taint()           any other print of the loop: the interval it falls in and the 31 after are not counted (D10.6)
 * The watch serial of board_cores_k_field_end and the t of board_cores_k_status are additions to SPEC 5.5.1's signatures (R0542 Gate 3
 * part B, recorded): D10.5 counts an interval's lines as the watch's serial difference and D7.3 labels each [CK] line with its status
 * line's t; neither is a machine word (the stage's own loop locals: the watch's baseline and the label it has just printed). */
int  board_cores_k_class(uint64_t watch_fields);
void board_cores_k_class_fatal(uint64_t watch_fields);
void board_cores_k_field_end(const board_cores_obs_t *o, uint64_t watch_fields, uint64_t watch_serial);
void board_cores_k_status(const board_cores_obs_t *o, uint64_t t);
void board_cores_k_taint(void);
/* R0555 (ADR-0085 D8.1, RATIFIED 2026-11-09): drain-switch's cycles join W in the K reading - the stage brackets its call of
 * am_machine_cores_set_class with this pair (CNTPCT); the ticks accumulate into the class that ends at the field-end read that follows,
 * printed as ` sw=N/T` (calls and ticks) after ` mw=`, and the reader adds T to W */
void board_cores_k_switch_begin(int cur_p, int want_p);
#ifdef AM_CORES_K_PROBE
/* [R0558, ADR-0085 Amendment A3 (S1), RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"]: the S1 research image's additions to the K
 * reading, all under AM_CORES_K_PROBE (research; refused with the shipped options):
 *   (a) the pace-wait: the governor's throttle loop is bracketed by board_cores_k_pace_begin() / board_cores_k_pace_end(iterations); the calls, the
 *       CNTPCT ticks and the iterations since the last field-end read join the interval that read ends, printed ` pw=N/T/I` after ` sw=`;
 *   (b) ` tmaxf=F nb=N@E` after ` tmax=`: F the watch's fields-closed count (bus.fields_closed after its increment: the 1-based ordinal of the field
 *       that closed) at the read that ends the window's largest-T interval (first of a tie); N the counted intervals whose T exceeds E.
 * BCK_NB_EDGE is the ONE copy of ADR-0085 D8.3's B in the firmware: tests/check_r0558_structure.sh fails if it differs from the reader's B. */
#define BCK_NB_EDGE 96450u
void board_cores_k_pace_begin(void);
void board_cores_k_pace_end(uint32_t iterations);
#endif
void board_cores_k_switch_end(void);
/* [R0558, ADR-0085 Amendment A2 (RATIFIED 2026-11-14, "R0558: ... Q5 sì"; R0555-KSW): the bracket arms only when the call CHANGES the class -
 * cur_p the class of the interval that is ending (the machine's den_cores), want_p the class requested; both truth values. A call that changes
 * nothing (P -> P on the all-P image, S -> S) is no wait: begin arms nothing and end adds nothing to `sw`. An end that no begin armed adds
 * nothing. The time of an unbracketed call stays inside the interval's T and ticks. */
#endif

#endif /* AMINDS_HAL_RPI4_BOARD_CORES_H */
