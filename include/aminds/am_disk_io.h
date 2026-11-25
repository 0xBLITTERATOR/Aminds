/*
 * am_disk_io.h - R0525 (ADR-0068 Amendment A2, ratified 2026-10-04): disk-image
 * I/O's two halves and their hand-off, as one HAL unit.
 *
 * A common HAL unit (src/hal/am_disk_io.c), host-compilable, with no board,
 * storage or UART header: the card side is INJECTED (am_disk_io_card_t), so a
 * host test supplies a fake device and the board supplies two adapters over
 * the storage unit.
 *
 * THE TWO HALVES (Manifest v2.1 Sec 17.3). The MACHINE half runs at the
 * barrier, in the bus process's context, between the machine's steps: the
 * machine-facing disk change (am_machine_disk_insert / _eject) and the
 * PUBLICATION - a copy of the medium made at the field boundary. The HOST half
 * persists and loads: it writes the card from the published copy and loads an
 * image into the buffer the machine half lent it. Every member of am_disk_io_t
 * has exactly ONE owner, written as a tag - [host], [machine] or [published]
 * (written only by the machine half, read by the host half) - on its
 * declaration line; tests/check_component_observation.sh row (10) checks the
 * tags and rows (11)-(13) check who touches what.
 *
 * THE HOST HALF NEVER NAMES THE MEDIUM. am_disk_io_persist writes the card
 * from `mirror`, never from the live bytes: at each field boundary the machine
 * half compares the live medium with the mirror when `generation` moved (ADR-
 * 0059 A2.3 (3): comparison, not notification), copies each changed sector
 * into it and bumps that sector's pub_gen; the host half finds the candidates
 * (pub_gen != card_gen) and writes those whose bytes differ from the card's
 * image (card_img - the card's content as last written or loaded, which is
 * today's shadow under its true name: ADR-0059 A2.3 (3), (5)).
 *
 * THE LEND (A2.D1; invariants I1-I3, I6). The inserted medium belongs to the
 * bus process. The medium's BUFFER is lent to the host half at an eject (the
 * drive holds no pointer to it) and returned at the insert: `lent` is NULL
 * exactly while a diskette is in. A driver may write a medium buffer only
 * while no drive holds a pointer to it - ADR-0061 D6's exclusive-writer rule
 * with its host exception in writing. `insert` is for a freshly loaded image
 * (it seeds the mirror and zeroes pub_gen); `reinsert` is for the diskette
 * just ejected, bytes untouched (a refused swap: nothing is re-seeded, its
 * pending sectors stay pending).
 *
 * THE BOUNDARY ORDER (A2.D4) is the driver's, and it is today's: after the
 * port boundary and the swap, last in ks_field, `am_disk_io_publish` (machine
 * half) and then the host half's persist. The driver sequences; NEITHER HALF
 * CALLS THE OTHER. The retry cadence's input is the machine's own
 * timing.frame, PUBLISHED by the machine half into pub_frame at every publish
 * step (before any early return), so the host half never reads the machine and
 * the cadence is today's exactly, /KBRST's rewind included.
 *
 * THE PERSISTENCE GUARANTEE, G1-G8, is stated once in ADR-0068 Amendment
 * A2.D6, indexing ADR-0059 A2.3 and A3.2; it is required of any later change
 * to this path. The unit prints nothing, calls no governor, names no storage
 * function and keeps no clock of its own.
 */
#ifndef AMINDS_AM_DISK_IO_H
#define AMINDS_AM_DISK_IO_H

#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_machine.h"

#define AM_DISK_IO_SECTOR_BYTES  AM_DISK_MEDIUM_SECTOR_BYTES                       /* 512 */
#define AM_DISK_IO_SECTORS       (AM_DISK_MEDIUM_BYTES / AM_DISK_IO_SECTOR_BYTES)  /* 1,760 */
/* ADR-0059 A3.2 (5): "once a second" - 50 fields of 19,967 us */
#define AM_DISK_IO_RETRY_FIELDS  50u

enum { AM_DISK_IO_OK = 0, AM_DISK_IO_ERR_NOT_LENT = -1 };

/* The card side, injected at wiring. */
typedef struct am_disk_io_card {
    /* 0 = sectors [first_sector, first_sector + count) of `bytes` written */
    int      (*write)(void *ctx, const uint8_t *bytes, uint32_t first_sector, uint32_t count);
    /* 0 = AM_DISK_MEDIUM_BYTES bytes of the named image are in `dst` */
    int      (*load)(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us);
    uint64_t (*now_us)(void *ctx);
    void      *ctx;
} am_disk_io_card_t;

/* The host half's counters, by value. */
typedef struct am_disk_io_stats {
    uint32_t commits, sectors, failures, long_stops;
    uint64_t max_stop_us, first_stop_us, last_stop_us;
} am_disk_io_stats_t;

typedef struct am_disk_io {
    am_disk_medium_t *medium;                 /* [machine] the board's one medium (set at wiring) */
    uint8_t           armed;                  /* [machine] a diskette has been inserted and the mirror matches it */
    uint32_t          pub_mark;               /* [machine] the generation the mirror matches */
    uint8_t           mirror[AM_DISK_MEDIUM_BYTES];      /* [published] the medium as of the last publication */
    uint32_t          pub_gen[AM_DISK_IO_SECTORS];       /* [published] per sector: bumped when its mirror changed */
    uint32_t          pub_seq;                /* [published] bumped on ANY move of the medium's generation */
    uint32_t          pub_frame;              /* [published] the machine's timing.frame at the last publish step */
    uint8_t          *lent;                   /* [published] the medium's buffer while no diskette is in, else NULL */
    am_disk_io_card_t card;                   /* [host] the card side (set at wiring) */
    uint64_t          long_stop_us;           /* [host] a stop at or over this is "long" (set at wiring) */
    uint32_t          card_gen[AM_DISK_IO_SECTORS];      /* [host] per sector: the pub_gen the card has been given */
    uint8_t           card_img[AM_DISK_MEDIUM_BYTES];    /* [host] the card's content as last written or loaded */
    uint32_t          card_seq;               /* [host] the pub_seq the last scan covered */
    uint8_t           retry;                  /* [host] a run failed: scan again on the cadence */
    uint32_t          commits, sectors, failures, long_stops;   /* [host] */
    uint64_t          max_stop_us, first_stop_us, last_stop_us; /* [host] */
#ifdef AM_EXT_DRIVES
    uint8_t           unit;                   /* [machine] the drive, set at wiring (R0571, ADR-0092 D5.1): 0 = DF0, 1-3 = DF1-DF3 */
#endif
} am_disk_io_t;

/* Wiring: once, before the run, with no diskette in the drive. The buffer
 * starts lent (nothing is inserted yet). */
void am_disk_io_init(am_disk_io_t *io, am_disk_medium_t *medium,
                     const am_disk_io_card_t *card, uint64_t long_stop_us);
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D5.1, RATIFIED 2026-11-24; spec 5.1): the wiring of drive `unit` (0..3); the machine half then calls
 * am_machine_disk_insert_unit / _eject_unit for a unit of 1-3 and today's unit-less entries for 0. am_disk_io_init is unit 0. */
void am_disk_io_init_unit(am_disk_io_t *io, uint8_t unit, am_disk_medium_t *medium,
                          const am_disk_io_card_t *card, uint64_t long_stop_us);
#endif

/* ---- machine half: at the barrier, between steps ---------------------- */

/* A freshly loaded image. Precondition (the unit's contract): the buffer is
 * lent and a load has returned 0 since the last eject or the boot. On the
 * machine's refusal nothing else changes. */
am_status_t am_disk_io_insert(am_disk_io_t *io, am_machine_t *m);
/* The diskette just ejected, bytes untouched (a refused swap). */
am_status_t am_disk_io_reinsert(am_disk_io_t *io, am_machine_t *m);
/* The machine's eject (it decodes a pending track), then a publication, then
 * the lend. Idempotent on an empty drive. */
am_status_t am_disk_io_eject(am_disk_io_t *io, am_machine_t *m);
/* Once per field boundary, after the port boundary and the swap. */
void        am_disk_io_publish(am_disk_io_t *io, am_machine_t *m);
/* The generation the mirror matches (the boot's `sd: inserted` line). */
uint32_t    am_disk_io_published_generation(const am_disk_io_t *io);

/* ---- host half: never names the medium -------------------------------- */

/* The write-through: the card, from the mirror. Returns the stop in
 * microseconds when a device write was attempted, else 0. */
uint64_t    am_disk_io_persist(am_disk_io_t *io);
/* The named image into the lent buffer; on success the card's baseline. */
int         am_disk_io_load(am_disk_io_t *io, const char *name, uint64_t stop_start_us);
/* 1 while a run is pending after a failure (the swap's refusal test). */
int         am_disk_io_retry_pending(const am_disk_io_t *io);
void        am_disk_io_stats(const am_disk_io_t *io, am_disk_io_stats_t *out);

/*
 * HISTORY - moved here, verbatim, from src/hal/rpi4/main.c (R0525, ADR-0068
 * Amendment A2: the code these comments describe is this unit now; "the
 * shadow" below is `card_img` on the host half's side and `mirror` on the
 * machine half's, A2.D2).
 *
 * R0480 - WRITE-THROUGH: THE CARD IS WRITTEN WHEN THE GUEST WRITES.
 *
 * Francesco's requirement, in his words: it must be "come una vera Amiga".
 * On an A500 the head commits a track to the diskette within a rotation and
 * nobody presses anything; the medium IS the persistent thing. Here the medium
 * is RAM and the card is the only persistence, so until this release we had a
 * write cache with no flush: nothing reached the card before t = 65 s AT ALL,
 * and after it only at the second consecutive quiet 5-second status.
 *
 * THE SHADOW, and why it is a shadow rather than a notification from the
 * model. The first sketch added a commit record to am_drive_t; that is a §6.3
 * surface change to the machine model for something the HAL can find out by
 * itself. This copy costs 880 KB of .bss - the image is 3.3 MB on a board with
 * at least 1 GB - and it CANNOT DRIFT if the model's commit points ever change,
 * because it compares bytes instead of trusting a signal.
 *
 * WHEN IT RUNS. Only when `generation` has moved, which `decode_sector`
 * advances only when a byte REALLY changes (ADR-0061 D1.1/D5.3) - so a guest
 * rewriting identical content costs nothing. A track run ends at most once per
 * disk revolution, about 200 ms, against a field of 20 ms.
 *
 * WHAT IT COSTS. About 1 ms of memcmp over 880 KB, plus the card write of the
 * changed sectors. AND THAT WRITE IS ONLY AFFORDABLE BECAUSE OF R0466: it took
 * the board's per-sector write cost from 3,285 us to about 300 us by
 * coalescing runs below FatFs. One track is 11 contiguous sectors - 36 ms
 * before that release, a few ms after - against an audio queue of 2,304 pairs,
 * about 41 ms. Proposed a week earlier this would have emptied the queue on
 * every track and pinned the resample step at its -2 % clamp.
 *
 * SEEDING THE SHADOW IS NOT OPTIONAL. Without it the first comparison would
 * find all 1,760 sectors different from a zeroed shadow and write the whole
 * image back - an 0.53 s stop for a diskette nobody has touched. It is called
 * after every successful insert, the boot load's and R0479's swap alike.
 */

#endif /* AMINDS_AM_DISK_IO_H */
