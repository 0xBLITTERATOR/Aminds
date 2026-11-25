/*
 * am_disk_io.c - R0525 (ADR-0068 Amendment A2): disk-image I/O's two halves.
 * The contract, the owner tags, the lend protocol and the boundary order are
 * in include/aminds/am_disk_io.h; the persistence guarantee G1-G8 is
 * ADR-0068 A2.D6.
 *
 * The functions of this unit are in three groups, and
 * tests/check_component_observation.sh rows (11) and (12) read the split:
 *
 *   machine  am_disk_io_insert, _reinsert, _eject, _publish,
 *            _published_generation, io_publish_step (the one step publish and
 *            eject share): they name no host-owned member and call no host
 *            function; they touch the machine only through the two
 *            machine-facing calls (am_machine_disk_insert, _eject) and by
 *            reading the medium and the machine's timing.frame to publish them
 *   host     am_disk_io_persist, _load, _retry_pending, _stats: they never
 *            name the medium, write no member they do not own, take no
 *            non-const alias of a published member, call no function of the
 *            machine group, and reach the card only through the injected
 *            callbacks
 *   wiring   am_disk_io_init: single-threaded set-up before the run
 *
 * The whole unit names no storage, UART or board identifier: the card side is
 * injected. Host-compilable; no board header. `memcmp` is not declared in the
 * freestanding board image, so the sector comparisons are byte loops (the
 * board's own ks_sector_differs was one); memset and memcpy are supplied.
 */
#include <stddef.h>
#include <string.h>
#include "aminds/am_disk_io.h"

#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D5.1; ADR-0068 A2 annotated; spec 5.1): the wiring names the drive; am_disk_io_init is unit 0 (DF0) */
void am_disk_io_init(am_disk_io_t *io, am_disk_medium_t *medium,
                     const am_disk_io_card_t *card, uint64_t long_stop_us)
{
    am_disk_io_init_unit(io, 0u, medium, card, long_stop_us);
}

void am_disk_io_init_unit(am_disk_io_t *io, uint8_t unit, am_disk_medium_t *medium,
                          const am_disk_io_card_t *card, uint64_t long_stop_us)
#else
void am_disk_io_init(am_disk_io_t *io, am_disk_medium_t *medium,
                     const am_disk_io_card_t *card, uint64_t long_stop_us)
#endif
{
    if (io == NULL) {
        return;
    }
    memset(io, 0, sizeof *io);
#ifdef AM_EXT_DRIVES
    io->unit = unit;
#endif
    io->medium = medium;
    io->card = *card;
    io->long_stop_us = long_stop_us;
    io->lent = (medium != NULL) ? medium->bytes : NULL;    /* nothing is inserted yet */
}

/* ------------------------------------------------------------------ */
/* The machine half                                                    */
/* ------------------------------------------------------------------ */

/* The publication, once per field boundary and at an eject. THE FRAME FIRST,
 * AT EVERY CALL, before any early return: today's retry test reads the
 * machine's frame whatever the drive holds (A2.D4), so the published copy of
 * it must exist in every state - nothing held, the buffer lent, a diskette in.
 * While lent nothing else is published (I2): the buffer may be being loaded.
 * Then, only when the generation moved: today's predicate - the live sector
 * against the mirror's - and a copy and a pub_gen bump for each sector that
 * differs; and pub_seq moves on ANY move of the generation, whether or not a
 * sector changed, because today's scan runs whenever it moves (C2). */
static void io_publish_step(am_disk_io_t *io, am_machine_t *m)
{
    uint32_t gen;
    uint32_t s;
    uint32_t k;

    io->pub_frame = m->timing.frame;
    if (!io->armed || io->lent != NULL) {
        return;
    }
    gen = io->medium->generation;
    if (gen == io->pub_mark) {
        return;
    }
    for (s = 0u; s < AM_DISK_IO_SECTORS; s++) {
        uint32_t off = s * AM_DISK_IO_SECTOR_BYTES;
        int differs = 0;

        for (k = 0u; k < AM_DISK_IO_SECTOR_BYTES; k++) {
            if (io->mirror[off + k] != io->medium->bytes[off + k]) {
                differs = 1;
                break;
            }
        }
        if (differs) {
            for (k = 0u; k < AM_DISK_IO_SECTOR_BYTES; k++) {
                io->mirror[off + k] = io->medium->bytes[off + k];
            }
            io->pub_gen[s]++;
        }
    }
    io->pub_seq++;
    io->pub_mark = gen;
}

am_status_t am_disk_io_insert(am_disk_io_t *io, am_machine_t *m)
{
#ifdef AM_EXT_DRIVES
    am_status_t st = (io->unit >= 1u) ? am_machine_disk_insert_unit(m, io->unit, io->medium)   /* R0571 (spec 5.1): DF1-DF3 */
                                      : am_machine_disk_insert(m, io->medium);
#else
    am_status_t st = am_machine_disk_insert(m, io->medium);
#endif
    uint32_t i;

    if (st != AM_OK) {
        return st;                       /* nothing else changed */
    }
    io->lent = NULL;
    /*
     * SEEDING THE SHADOW IS NOT OPTIONAL. Without it the first comparison would
     * find all 1,760 sectors different from a zeroed shadow and write the whole
     * image back - an 0.53 s stop for a diskette nobody has touched. It is called
     * after every successful insert, the boot load's and R0479's swap alike.
     * (R0525: the shadow is the mirror, seeded here, and card_img, seeded by the
     * load.)
     */
    for (i = 0u; i < AM_DISK_MEDIUM_BYTES; i++) {
        io->mirror[i] = io->medium->bytes[i];
    }
    for (i = 0u; i < AM_DISK_IO_SECTORS; i++) {
        io->pub_gen[i] = 0u;
    }
    io->pub_mark = io->medium->generation;
    io->armed = 1u;
    return AM_OK;
}

am_status_t am_disk_io_reinsert(am_disk_io_t *io, am_machine_t *m)
{
#ifdef AM_EXT_DRIVES
    am_status_t st = (io->unit >= 1u) ? am_machine_disk_insert_unit(m, io->unit, io->medium)   /* R0571 (spec 5.1) */
                                      : am_machine_disk_insert(m, io->medium);
#else
    am_status_t st = am_machine_disk_insert(m, io->medium);
#endif

    if (st == AM_OK) {
        io->lent = NULL;                 /* the same diskette: nothing re-seeded (I6) */
    }
    return st;
}

am_status_t am_disk_io_eject(am_disk_io_t *io, am_machine_t *m)
{
#ifdef AM_EXT_DRIVES
    am_status_t st = (io->unit >= 1u) ? am_machine_disk_eject_unit(m, io->unit)   /* R0571 (spec 5.1); decodes the pending track */
                                      : am_machine_disk_eject(m);
#else
    am_status_t st = am_machine_disk_eject(m);    /* decodes the pending track */
#endif

    if (st != AM_OK) {
        return st;                       /* nothing else changed */
    }
    io_publish_step(io, m);              /* what the eject decoded, BEFORE the lend */
    if (io->medium != NULL) {
        io->lent = io->medium->bytes;
    }
    return AM_OK;
}

void am_disk_io_publish(am_disk_io_t *io, am_machine_t *m)
{
    io_publish_step(io, m);
}

uint32_t am_disk_io_published_generation(const am_disk_io_t *io)
{
    return io->pub_mark;
}

/* ------------------------------------------------------------------ */
/* The host half                                                       */
/* ------------------------------------------------------------------ */

/*
 * R0480: one write-through stop. Compares the shadow (`card_img`) against the
 * medium (the published `mirror`) a sector at a time and writes each
 * CONTIGUOUS RUN of changed sectors, so a track's eleven sectors go to the
 * card as one span and R0466's coalescing merges them below FatFs.
 *
 * THE SHADOW IS UPDATED ONLY FOR SECTORS THAT REACHED THE CARD. A failed span
 * leaves its shadow stale, so the NEXT commit retries it instead of believing
 * a write that never happened - which is the difference between a disclosed
 * failure and silent data loss.
 */
/* A sector comparison of our own: `memcmp` is not declared in this
 * freestanding image, and a 512-byte loop the compiler can vectorise is
 * cheaper to reason about than adding a libc dependency for one call. */
uint64_t am_disk_io_persist(am_disk_io_t *io)
{
    uint32_t seq;
    uint32_t i;
    uint32_t k;
    uint32_t run_first = 0u;
    uint32_t run_len = 0u;
    uint64_t t_start = 0u;
    int wrote = 0;
    int failed = 0;

    /*
     * R0482: A FAILED SPAN IS RETRIED WITHOUT WAITING FOR THE GUEST. R0480
     * retried only when the generation moved again, so a write that failed
     * after the guest's LAST write would never have reached the card - the
     * periodic backstop was the only thing covering that, and it is retired
     * here. The retry runs once a second, not every field: a card that is
     * failing should not also cost a comparison fifty times a second.
     * (R0525: the field count is the machine's own, published, A2.D4.)
     */
    if (io->card_seq == io->pub_seq
            && !(io->retry && (io->pub_frame % AM_DISK_IO_RETRY_FIELDS) == 0u)) {
        return 0u;
    }
    seq = io->pub_seq;

    /* The sentinel iteration (i == AM_DISK_IO_SECTORS) closes a run. A
     * candidate (pub_gen != card_gen) is TO BE WRITTEN only if its published
     * bytes differ from the card's image - today's predicate (live against
     * the shadow); one that is equal is settled without a write. */
    for (i = 0u; i <= AM_DISK_IO_SECTORS; i++) {
        int to_write = 0;

        if (i < AM_DISK_IO_SECTORS && io->pub_gen[i] != io->card_gen[i]) {
            uint32_t off = i * AM_DISK_IO_SECTOR_BYTES;

            for (k = 0u; k < AM_DISK_IO_SECTOR_BYTES; k++) {
                if (io->mirror[off + k] != io->card_img[off + k]) {
                    to_write = 1;
                    break;
                }
            }
            if (!to_write) {
                io->card_gen[i] = io->pub_gen[i];     /* the guest restored what the card holds */
            }
        }
        if (to_write) {
            if (run_len == 0u) {
                run_first = i;
            }
            run_len++;
            continue;
        }
        if (run_len == 0u) {
            continue;
        }
        if (!wrote && !failed) {
            t_start = io->card.now_us(io->card.ctx);
        }
        /*
         * R0482 - BY LBA, THROUGH THE SECTOR MAP THE LOAD RECORDED. R0480
         * went through FatFs and the board measured 35 ms for 512 bytes: 25
         * block reads and 2 writes per commit, a ~15 ms UART line printed
         * with the machine stopped, and a SHA-256 over the whole 880 KB
         * image. This is one device write per LBA-contiguous run and nothing
         * else - no line is printed here AT ALL, because the 5-second status
         * carries the counters and a line per commit was itself a third of
         * the cost it reported.
         */
        if (io->card.write(io->card.ctx, io->mirror, run_first, run_len) == 0) {
            uint32_t off = run_first * AM_DISK_IO_SECTOR_BYTES;
            uint32_t len = run_len * AM_DISK_IO_SECTOR_BYTES;

            for (k = 0u; k < len; k++) {
                io->card_img[off + k] = io->mirror[off + k];
            }
            for (k = 0u; k < run_len; k++) {
                io->card_gen[run_first + k] = io->pub_gen[run_first + k];
            }
            io->sectors += run_len;
            wrote = 1;
        } else {
            /* the shadow (card_img) is NOT advanced: the retry above finds it again */
            io->failures++;
            failed = 1;
        }
        run_len = 0u;
    }

    io->retry = (uint8_t)(failed != 0);
    io->card_seq = seq;
    if (wrote || failed) {
        uint64_t stop_us = io->card.now_us(io->card.ctx) - t_start;

        io->commits++;
        if (io->commits == 1u) {
            io->first_stop_us = stop_us;
        }
        io->last_stop_us = stop_us;
        if (stop_us > io->max_stop_us) {
            io->max_stop_us = stop_us;
        }
        if (stop_us >= io->long_stop_us) {
            io->long_stops++;
        }
        return stop_us;
    }
    return 0u;
}

int am_disk_io_load(am_disk_io_t *io, const char *name, uint64_t stop_start_us)
{
    int rc;
    uint32_t i;

    if (io->lent == NULL) {
        return AM_DISK_IO_ERR_NOT_LENT;  /* a diskette is in: the buffer is the machine's */
    }
    rc = io->card.load(io->card.ctx, name, io->lent, stop_start_us);
    if (rc != 0) {
        return rc;                       /* the storage unit zeroed the buffer (I-SD11); card_img keeps the outgoing content */
    }
    /* The loaded bytes are the card's content: the baseline the next scans
     * compare against (I3). */
    for (i = 0u; i < AM_DISK_MEDIUM_BYTES; i++) {
        io->card_img[i] = io->lent[i];
    }
    for (i = 0u; i < AM_DISK_IO_SECTORS; i++) {
        io->card_gen[i] = 0u;
    }
    io->card_seq = io->pub_seq;
    io->retry = 0u;
    return 0;
}

int am_disk_io_retry_pending(const am_disk_io_t *io)
{
    return io->retry;
}

void am_disk_io_stats(const am_disk_io_t *io, am_disk_io_stats_t *out)
{
    out->commits = io->commits;
    out->sectors = io->sectors;
    out->failures = io->failures;
    out->long_stops = io->long_stops;
    out->max_stop_us = io->max_stop_us;
    out->first_stop_us = io->first_stop_us;
    out->last_stop_us = io->last_stop_us;
}
