/*
 * am_disk_outcome.h - R0564 (ADR-0086 D7.2, D7.6; spec 4.3, 4.5): the drive
 * word's values and the outcomes of a swap request.
 *
 * Header-only, <stdint.h> only. It is a separate header, not part of the
 * menu unit's, because what it names is UNCONDITIONAL (ADR-0086 D8.2): the
 * drive word g_df0_drive and ks_disk_swap's outcome exist in every image, the
 * OFF image and the hash image included, and R0529's harnesses that compile
 * the extracted ks_disk_swap text name them without the menu unit.
 */
#ifndef AMINDS_AM_DISK_OUTCOME_H
#define AMINDS_AM_DISK_OUTCOME_H

#include <stdint.h>

/* The drive word (ADR-0086 D7.6): what DF0 holds, as the driver knows it.
 * EMPTY is 0, so wiring leaves it EMPTY. */
typedef enum {
    AM_DM_DRIVE_EMPTY      = 0,   /* no diskette and no insert pending */
    AM_DM_DRIVE_CATALOGUED = 1,   /* the diskette `current` names, or the incoming one during ADR-0071's interval */
    AM_DM_DRIVE_FOREIGN    = 2    /* a power-on diskette with no catalogue entry */
} am_dm_drive_t;

/* The outcome of one request (ADR-0086 D7.2's table, in its order). SAME and
 * REFUSED_HASH are ks_field's own (D7.1) and never returned by ks_disk_swap;
 * NONE is returned by no function (it is "no outcome yet" in the hand-off). */
typedef enum {
    AM_DM_OUT_NONE = 0,
    AM_DM_OUT_ARMED,            /* the eject, the load and the countdown armed: the insert is pending */
    AM_DM_OUT_SAME,             /* the diskette asked for is already in the drive: nothing done */
    AM_DM_OUT_REFUSED_PENDING,  /* ADR-0071 D6: refused while the interval runs */
    AM_DM_OUT_REFUSED_EJECT,    /* ADR-0071 D5 row 1: the eject refused, the outgoing stays in */
    AM_DM_OUT_REFUSED_KEPT,     /* ADR-0071 D3 (4), D5 row 2: sectors outstanding, re-inserted */
    AM_DM_OUT_EMPTY_LOAD,       /* ADR-0071 D5 row 3: the load failed, DF0 empty */
    AM_DM_OUT_EMPTY_ARM,        /* ADR-0071 D5 row 4: am_disk_swap_begin refused, DF0 empty */
    AM_DM_OUT_REFUSED_HASH      /* ADR-0070 D1: the hash image keeps its diskette */
#ifdef AM_EXT_DRIVES
    ,
    /* R0572 (ADR-0086 Amendment A3.7, RATIFIED by Francesco 2026-11-25; spec 5.3): appended after REFUSED_HASH, the existing values do not move */
    AM_DM_OUT_REFUSED_INDRIVE,  /* 9: the diskette asked for is in another drive (aux = that drive) */
    AM_DM_OUT_REFUSED_IDENT     /* 10: the wanted diskette's identity could not be read from the card */
#endif
} am_dm_outcome_t;

#endif /* AMINDS_AM_DISK_OUTCOME_H */
