/*
 * drive_host_harness.h - R0462's host harness for the drive and the medium,
 * shared by the releases that test them AFTER R0462.
 *
 * Everything here was the top of tests/machine/test_disk_drive.c: the CHECK
 * tally, the register and CIA address maps, the seeded medium, a composed PAL
 * machine, and the drive's gestures - power, select, step, seek, seed the
 * rotation, arm the DMA, run to DSKBLK. It is a header of `static inline`
 * functions and file-scope fixtures so each including test gets its own
 * private copy, exactly as when it was one file - and so a later release can
 * keep ITS cases in ITS OWN directory (Francesco, 2026-09-22).
 *
 * It depends on mfm_sector_vectors.h, the GENERATED vectors of R0462's Gate 3;
 * an including target must have tests/machine on its include path.
 */
#ifndef R0462_DRIVE_HOST_HARNESS_H
#define R0462_DRIVE_HOST_HARNESS_H

#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_cia.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"
#include "mfm_sector_vectors.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, message) \
    do { \
        g_checks++; \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

static inline double seconds_since(clock_t started)
{
    return (double)(clock() - started) / (double)CLOCKS_PER_SEC;
}

/* ------------------------------------------------------------------ *
 * THE CONSTANTS, transcribed rather than imported where they are the
 * thing under test: node0192's Table 8-6 (DSKLEN), F-AG5's Table 7-6
 * (DMACON), F-DK6's interrupt bits, R0414's disk anchors, and
 * test_machine_cia.c's own CIA window decode (ADR-0022 D3).
 * ------------------------------------------------------------------ */
#define CUSTOM(reg)  (0x00DFF000u + (uint32_t)(reg))
#define DSKPTH   CUSTOM(0x020u)
#define DSKPTL   CUSTOM(0x022u)
#define DSKLEN   CUSTOM(0x024u)
#define DSKSYNC  CUSTOM(0x07Eu)
#define ADKCON   CUSTOM(0x09Eu)
#define DMACON   CUSTOM(0x096u)
#define INTREQ   CUSTOM(0x09Cu)

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_DSKEN  0x0010u
#define DSKLEN_DMAEN  0x8000u
#define DSKLEN_WRITE  0x4000u
#define INT_DSKBLK    0x0002u
#define INT_EXTER     0x2000u
#define ADK_SET       0x8000u
#define ADK_WORDSYNC  0x0400u

#define CIAB_REG(r)  (0x00BFD000u + ((uint32_t)(r) << 8))
#define CIAB_PRB     CIAB_REG(AM_CIA_REG_PRB)
#define CIAB_DDRB    CIAB_REG(AM_CIA_REG_DDRB)
#define CIAB_ICR     CIAB_REG(AM_CIA_REG_ICR)
#define CIAA_PRA     (0x00BFE001u + ((uint32_t)AM_CIA_REG_PRA << 8))
#define CIAA_DDRA    (0x00BFE001u + ((uint32_t)AM_CIA_REG_DDRA << 8))

/* The guest-side DMA buffer every transfer in this suite uses. R0467
 * hoisted it here from just above group (d): group (b)'s new schedule
 * tests arm a write too, and they sit earlier in the file. */
#define READ_BUFFER 0x00020000u

/*
 * PRB TEMPLATES, in Table 8-5's own bit assignment: PB7 DSKMOTOR*, PB3
 * DSKSEL0*, PB2 DSKSIDE, PB1 DSKDIREC, PB0 DSKSTEP*, all active low
 * except DSKSIDE ("Zero indicates the upper head") and DSKDIREC ("Zero
 * implies seek towards the center spindle").
 */
#define PRB_IDLE        0xFFu   /* deselected, motor off, no step        */
#define PRB_MOTOR       0x7Fu   /* deselected, MTRXD* low (motor data)   */
#define PRB_ON_SIDE0    0x77u   /* selected, motor on, side 0            */
#define PRB_ON_SIDE1    0x73u   /* selected, motor on, side 1            */
#define PRB_OFF_SIDE0   0xF7u   /* selected, motor off, side 0           */

/* Where the medium lives: CALLER-OWNED STATIC STORAGE (D1.2). Two of
 * them, because group (e) compares two machines as machine + medium. */
static am_disk_medium_t g_medium;
static am_machine_t g_machine;

/* The synthetic image's content, the ONE thing this suite and the
 * independent generator share by statement rather than by code. */
static inline uint8_t medium_byte(unsigned cyl, unsigned side, unsigned sector, unsigned i)
{
    return (uint8_t)((cyl * 7u + side * 3u + sector * 11u + i * 5u + (i >> 3)) & 0xFFu);
}

static inline void seed_medium(am_disk_medium_t *medium)
{
    unsigned cyl;
    unsigned side;
    unsigned sector;
    unsigned i;

    memset(medium, 0, sizeof(*medium));
    for (cyl = 0u; cyl < AM_DRIVE_CYLINDERS; cyl++) {
        for (side = 0u; side < 2u; side++) {
            for (sector = 0u; sector < AM_DRIVE_SECTORS; sector++) {
                uint8_t *dst = &medium->bytes[((2u * cyl + side) * AM_DRIVE_SECTORS
                                               + sector) * AM_DRIVE_SECTOR_BYTES];
                for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
                    dst[i] = medium_byte(cyl, side, sector, i);
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ *
 * THE HARNESS
 * ------------------------------------------------------------------ */

static const unsigned char k_rom_image[8] = {
    0x00u, 0x00u, 0x03u, 0x00u,   /* SSP */
    0x00u, 0x00u, 0x01u, 0x00u    /* PC  */
};

static inline int compose(am_machine_t *m, const am_machine_profile_t *profile)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init_with_profile(m, profile) == AM_OK
        && am_memory_load_rom(&m->memory, k_rom_image,
                              (uint32_t)sizeof(k_rom_image)) == AM_OK
        && am_machine_reset(m) == AM_OK;
}

static inline int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static inline void wr8(am_machine_t *m, uint32_t address, uint8_t value)
{
    (void)am_memory_write8(&m->memory, address, value);
}

static inline void wr16(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_write16(&m->memory, address, value);
}

static inline uint8_t rd8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    (void)am_memory_read8(&m->memory, address, &value);
    return value;
}

/* One guest read of CIA-A PRA, reduced to PA5..PA2 - test_disk_sense.c's
 * own probe, reused so the two suites cannot disagree about the path. */
static inline unsigned sense(am_machine_t *m)
{
    return (unsigned)((rd8(m, CIAA_PRA) >> 2) & 0x0Fu);
}

static inline void prb(am_machine_t *m, uint8_t value)
{
    wr8(m, CIAB_PRB, value);
}

/*
 * DF0's power sequence, as Table 8-5 requires it: "All software that
 * selects drives must set up the motor signal before selecting any
 * drives", because the latch takes MTRXD* at SEL0*'s falling edge.
 */
static inline void df0_power(am_machine_t *m, uint8_t prb_on)
{
    /*
     * THE LATCH FIRST, THEN THE DIRECTION, and here that ordering is
     * load-bearing rather than tidy (test_disk_sense.c's case 2 states the
     * same rule): a reset CIA-B's PRB latch is $00, so making the port an
     * output FIRST drives SEL0*, DSKSTEP* and MTRXD* all low in a single
     * write - which is a select, a step AND a motor-on at once.
     *
     * FOUND BY THIS SUITE'S OWN FIRST RUN at Gate 3, where the head sat at
     * cylinder 1 in every group that powered the drive without seeking
     * first. The model was right and the harness was wrong; the bug is
     * recorded in the release document rather than quietly corrected.
     */
    prb(m, PRB_IDLE);
    wr8(m, CIAB_DDRB, 0xFFu);
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    prb(m, PRB_MOTOR);          /* MTRXD* low while still deselected */
    (void)elapse(m, 8u);
    prb(m, prb_on);             /* the falling edge of SEL0* latches it */
    (void)elapse(m, 8u);
}

/* One step pulse: "a quick pulse (high, momentarily low, then high)"
 * (Table 8-5), with DSKDIREC set up first "with a separate write". */
static inline void df0_step(am_machine_t *m, uint8_t prb_base, int inward)
{
    uint8_t high = (uint8_t)((prb_base | 0x03u) & (inward ? 0xFDu : 0xFFu));

    prb(m, high);
    (void)elapse(m, 6u);
    prb(m, (uint8_t)(high & 0xFEu));
    (void)elapse(m, 6u);
    prb(m, high);
    (void)elapse(m, 6u);
}

/* Put the head on a track, from wherever it is, and spin it. */
static inline void seek(am_machine_t *m, unsigned cyl, unsigned side)
{
    uint8_t base = (side != 0u) ? PRB_ON_SIDE1 : PRB_ON_SIDE0;
    unsigned i;

    df0_power(m, base);
    for (i = 0u; i < AM_DRIVE_CYLINDERS; i++) {
        df0_step(m, base, 0);      /* outward until TK0* - refused at 0 */
    }
    for (i = 0u; i < cyl; i++) {
        df0_step(m, base, 1);
    }
    prb(m, base);
    (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);   /* a boundary synthesises */
}

/* The rotational position, seeded so that a transfer's words land at
 * known track positions. WHITE BOX, and deliberately: the phase between
 * the controller's serializer and the drive's rotation has no
 * guest-visible control, and a test that could not fix it could only
 * assert "somewhere on the track". */
static inline void seed_rotation(am_machine_t *m, uint16_t word)
{
    /*
     * R0467: `rot_cck = 0` became `next_boundary_cck = timing.cck + 1`,
     * which is the SAME seeded state said in the new mechanism's terms -
     * under the per-CCK model a phase of 0 meant "the next tick entered
     * is a boundary", and the next tick entered is master clock + 1.
     *
     * IT ASSERTS THE MOTOR IS ON, because arming the schedule on a
     * stopped drive would seed exactly the state I-1 forbids (armed with
     * the motor off) and every caller reaches here through seek() or
     * df0_power(), which spin it.
     */
    CHECK(m->drive.motor != 0u,
          "seed_rotation: the motor is on, so seeding the schedule cannot "
          "create the armed-with-the-motor-off state I-1 forbids");
    m->drive.word = word;
    m->drive.next_boundary_cck = m->timing.cck + 1u;
}

static inline void arm_dma(am_machine_t *m, uint32_t address, uint16_t words, int write)
{
    uint16_t len = (uint16_t)(DSKLEN_DMAEN | (write ? DSKLEN_WRITE : 0u) | words);

    wr16(m, DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_DSKEN));
    wr16(m, DSKPTH, (uint16_t)(address >> 16));
    wr16(m, DSKPTL, (uint16_t)(address & 0xFFFFu));
    wr16(m, INTREQ, INT_DSKBLK);                 /* clear any stale DSKBLK */
    wr16(m, DSKLEN, len);                        /* node0192's double write */
    wr16(m, DSKLEN, len);
}

/* Runs until DSKBLK or the budget runs out; returns the colour clocks
 * spent, or 0 if DSKBLK never fired. */
static inline uint64_t run_until_dskblk(am_machine_t *m, uint64_t budget)
{
    uint64_t spent = 0u;

    while (spent < budget) {
        if (!elapse(m, 1u)) {
            return 0u;
        }
        spent++;
        if ((m->chipset.intreq & INT_DSKBLK) != 0u) {
            return spent;
        }
    }
    return 0u;
}

static inline uint32_t fnv1a_track(const am_drive_t *drive)
{
    uint32_t h = 2166136261u;
    uint16_t i;

    for (i = 0u; i < drive->trk_len; i++) {
        h = (uint32_t)((h ^ (uint32_t)drive->trk[i]) * 16777619u);
    }
    return h;
}

/* ------------------------------------------------------------------ */
/* (a) THE ENCODER, against the independent generator                   */
/* ------------------------------------------------------------------ */

#endif /* R0462_DRIVE_HOST_HARNESS_H */
