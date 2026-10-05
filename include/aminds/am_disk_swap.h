/*
 * am_disk_swap.h - R0529 (ADR-0071, ratified 2026-10-04): the countdown of a
 * disk swap that takes Amiga time.
 *
 * A common HAL unit (src/hal/am_disk_swap.c), host-compilable, with no board,
 * storage, UART, machine or am_disk_io header: <stdint.h> and <stddef.h> only.
 *
 * WHAT IT IS. The countdown and nothing else: how many field-closing
 * boundaries the driver has counted, how many have passed since a swap's eject
 * and the name of the diskette whose insert is due. It CALLS NOTHING - not the
 * machine, not am_disk_io, not the card, not the UART - so ADR-0068
 * Amendment A2.D3's rule stands untouched: the driver (main.c) is the only
 * caller of every function of the disk unit, and sequences. This unit counts;
 * the driver sequences (ADR-0071 D1, D3, D4, D11).
 *
 * THE ONE TAG. Every member of am_disk_swap_t is [driver]: written and read
 * only by the driver's boundary-time code on the bus thread, through this
 * unit's functions; no host-half function (the card's load or write, the
 * persistence) reads or writes any of them. tests/check_component_observation.sh
 * row (16) checks the tag and the set of five members.
 *
 * THE FIELD COUNT IS THE UNIT'S OWN: one boundary is one call of the driver's
 * `on_field` callback (am_disk_swap_boundary). It is never the machine's
 * timing.frame, which /KBRST rewinds (guest.c, "am_machine_reset returns
 * timing.cck and timing.frame to zero beneath this loop"), and never host
 * time (ADR-0071 D2 (a)). It is NOT an input to the persistence retry cadence,
 * which stays the machine's published frame (ADR-0068 A2.D4). A field that
 * the loop does not report, or a step that crosses two field wraps, makes the
 * interval longer than N machine fields, never shorter.
 *
 * THE FLOOR, the larger of two bounds (ADR-0071 D2 (b); register R-SW-POLL):
 *  (i)  the poll: Kickstart 1.3's idle poll of DF0, measured on the model at
 *       exactly 25 fields (R0529 Gate 0, X2), so an idle guest samples the
 *       empty drive in an interval of 26 or more (inferred: the ROM on the
 *       model is not original-hardware evidence);
 *  (ii) the transfer: DSKLEN's length field is 14 bits (AHRM node0192,
 *       Table 8-6), so the longest DMA write is 16,383 words; at the drive's
 *       word time of 112 colour clocks that is 1,834,896 colour clocks, 25.91
 *       PAL fields of 70,824, ceil = 26. The tie of this constant to the
 *       machine's own constants is main.c's _Static_assert and T-U's (this
 *       header cannot include a machine header).
 * The value used is a convention above the floor (C-SW1, Francesco's: 100
 * fields, 2.0 s).
 *
 * THE NAME POINTER points into the board's catalogue (am_disk_select_t::name),
 * filled once at boot before the run and never changed. The unit does not
 * copy it.
 *
 * ADR-0071 (R0529).
 */
#ifndef AMINDS_AM_DISK_SWAP_H
#define AMINDS_AM_DISK_SWAP_H

#include <stdint.h>
#include <stddef.h>

/* Kickstart 1.3's idle poll of DF0, measured on the model for an IDLE guest: Gate 0 X2 (R-SW-POLL) */
#define AM_DISK_SWAP_POLL_FIELDS      25u
/* the longest DMA write: ceil(16,383 words x 112 cck / 70,824 cck per PAL field) = ceil(25.91)
 * (ADR-0071 D2 (b)(ii)); tied to the machine's constants in T-U and by a _Static_assert in main.c */
#define AM_DISK_SWAP_WRITE_FIELDS     26u
/* 26: the LARGER of the two bounds of ADR-0071 D2 (b): an idle guest's poll plus one, the longest transfer */
#define AM_DISK_SWAP_FLOOR_FIELDS     (((AM_DISK_SWAP_POLL_FIELDS + 1u) > AM_DISK_SWAP_WRITE_FIELDS) ? \
                                       (AM_DISK_SWAP_POLL_FIELDS + 1u) : AM_DISK_SWAP_WRITE_FIELDS)
/* C-SW1: a convention above the floor, Francesco's (ADR-0071 D2 (c), Decisions 2): 2.0 s */
#define AM_DISK_SWAP_INTERVAL_FIELDS  100u

_Static_assert(AM_DISK_SWAP_INTERVAL_FIELDS >= AM_DISK_SWAP_FLOOR_FIELDS,
               "ADR-0071 D2: the interval is not below the floor");
_Static_assert(AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_POLL_FIELDS + 1u,
               "ADR-0071 D2 (b)(i): the floor contains one idle poll");
_Static_assert(AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_WRITE_FIELDS,
               "ADR-0071 D2 (b)(ii): the floor covers the longest DMA write");

enum { AM_DISK_SWAP_OK = 0, AM_DISK_SWAP_ERR_FLOOR = -1, AM_DISK_SWAP_ERR_BUSY = -2, AM_DISK_SWAP_ERR_ARG = -3 };
enum { AM_DISK_SWAP_IDLE = 0, AM_DISK_SWAP_WAIT = 1, AM_DISK_SWAP_DUE = 2 };

typedef struct am_disk_swap {
    uint32_t    interval;     /* [driver] N; 0 until a successful init */
    uint32_t    fields;       /* [driver] field-closing boundaries counted since init (wraps at 2^32; used for prints only) */
    uint32_t    elapsed;      /* [driver] boundaries since the eject, while pending */
    uint32_t    ejected_at;   /* [driver] `fields` at the gesture's boundary */
    const char *name;         /* [driver] the incoming diskette's catalogue name while pending, else NULL */
} am_disk_swap_t;

/* Wiring, once, before the run: zeroes the unit and sets N. An interval below the floor is refused
 * (AM_DISK_SWAP_ERR_FLOOR) and leaves the unit zeroed (interval 0); NULL: AM_DISK_SWAP_ERR_ARG. */
int         am_disk_swap_init(am_disk_swap_t *sw, uint32_t interval);
/* The unit's own N: 0 for a zeroed unit, an unwired unit or after a refused init; NULL: 0. The board prints N through it. */
uint32_t    am_disk_swap_interval(const am_disk_swap_t *sw);
/* 1 while a swap is pending (name != NULL), else 0; NULL: 0. */
int         am_disk_swap_busy(const am_disk_swap_t *sw);
/* Boundaries counted. */
uint32_t    am_disk_swap_fields(const am_disk_swap_t *sw);
/* ejected_at + interval (mod 2^32); meaningful while pending. */
uint32_t    am_disk_swap_due_field(const am_disk_swap_t *sw);
/* The pending diskette's name, NULL when not pending. */
const char *am_disk_swap_name(const am_disk_swap_t *sw);
/* Arms the countdown at the gesture's boundary, after a successful load. NULL argument: ERR_ARG; pending:
 * ERR_BUSY; an unwired unit (interval below the floor): ERR_FLOOR; each leaves the unit unchanged. */
int         am_disk_swap_begin(am_disk_swap_t *sw, const char *name);
/* ONCE PER ks_field CALL, whatever the state: counts the boundary; IDLE when not pending; WAIT while
 * elapsed < interval; DUE on the interval-th call after begin (name written to *name_out when non-NULL, the
 * unit no longer pending). NULL sw: IDLE. */
int         am_disk_swap_boundary(am_disk_swap_t *sw, const char **name_out);

#endif /* AMINDS_AM_DISK_SWAP_H */
