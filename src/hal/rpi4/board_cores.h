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
/* R0542 Part B (ADR-0081 D10, SPEC 6.4; commit B2): the K image's class table, its refusal line, the field-end read, the [CK] block and
 * the taint. Declared here because the stage's K wiring (SPEC 5.5.2 item 5) is part of the stage wiring of commit A5; defined in Part B,
 * when AMINDS_CORES_K stops being refused at configure. No Part A image defines AM_CORES_SWITCH. */
int  board_cores_k_class(uint64_t watch_fields);                               /* "SSPSSPSSPSSPPPPP"[k % 16] == 'P' */
void board_cores_k_class_fatal(uint64_t watch_fields);                         /* FATAL cores-class refused class=<P|S> field=N */
void board_cores_k_field_end(const board_cores_obs_t *o, uint64_t watch_fields);
void board_cores_k_status(const board_cores_obs_t *o);
void board_cores_k_taint(void);
#endif

#endif /* AMINDS_HAL_RPI4_BOARD_CORES_H */
