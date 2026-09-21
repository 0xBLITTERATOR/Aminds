/*
 * test_disk_drive.c
 *
 * Host-Side Automated Validation for R0462 - THE DRIVE AND THE MEDIUM:
 * DF0 with a diskette (ADR-0061, revision 8, RATIFIED by Francesco
 * 2026-09-16; Gate 1 specification releases/R0462_Drive_And_Medium/
 * specs/drive_and_medium.md Sec 7.1). Same tiny, dependency-free
 * [PASS]/[FAIL] style as every other suite here.
 *
 * WHAT IS UNDER TEST. Until this release the disk was a controller with
 * nothing on the other side of it: no medium, no MFM, no mechanism, and
 * four sense lines that answered with constants. Six things are new, and
 * every group below is about one of them:
 *
 *   (a) THE ENCODER     track synthesis, checked against an INDEPENDENT
 *                       generator - never against itself
 *   (b) THE MECHANISM   the motor latch, the step, the CHNG* latch, the
 *                       side, and the three reset entries field by field
 *   (c) THE INDEX       one pulse per revolution, on CIA-B's FLAG
 *   (d) THE CONTROLLER  reads and writes through R0464's boundary, and
 *                       the decoder that puts written MFM back in the ADF
 *   (e) DETERMINISM     two machines, compared as machine + medium
 *   (f) STRUCTURE       the one-way arrows, checked in the source text
 *
 * THE ORACLE FOR (a) IS NOT THIS CODEBASE, and that is the point of the
 * group: the expected MFM words come from
 * releases/R0462_Drive_And_Medium/docs/analysis/mfm_vectors.py, a Python
 * implementation written from RKRM node015B/node015C and the statements
 * of G1, G3 and G4 alone, sharing no code with src/machine/am_drive.c.
 * Its committed output is the header included below. An encoder checked
 * against itself proves nothing (ADR-0061 D7.1(a)).
 *
 * WHAT NO TEST HERE CAN DISCHARGE, stated so a green run is not read as
 * more than it is: G1, G2a, G2b, G3 and G4 are HYPOTHESES, and I-DM1 to
 * I-DM5 are INTERPRETATIONS. This suite proves the model implements them
 * exactly and reversibly; only Kickstart 1.3 reading a synthesised track
 * (Sec 7.2, outside `verify`) and hardware evidence can touch the
 * hypotheses themselves.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF IT: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000, Paula or the CIA windows, and the
 * Kickstart run stays outside `verify` because the ROM never enters the
 * tree.
 *
 * PAL IS THE PROFILE unless a case names NTSC.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_cia.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"
#include "mfm_sector_vectors.h"      /* GENERATED - see the note above */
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

static double seconds_since(clock_t started)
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
static am_disk_medium_t g_medium_b;
static am_machine_t g_machine;
static am_machine_t g_machine_b;

/* The synthetic image's content, the ONE thing this suite and the
 * independent generator share by statement rather than by code. */
static uint8_t medium_byte(unsigned cyl, unsigned side, unsigned sector, unsigned i)
{
    return (uint8_t)((cyl * 7u + side * 3u + sector * 11u + i * 5u + (i >> 3)) & 0xFFu);
}

static void seed_medium(am_disk_medium_t *medium)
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

static int compose(am_machine_t *m, const am_machine_profile_t *profile)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init_with_profile(m, profile) == AM_OK
        && am_memory_load_rom(&m->memory, k_rom_image,
                              (uint32_t)sizeof(k_rom_image)) == AM_OK
        && am_machine_reset(m) == AM_OK;
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static void wr8(am_machine_t *m, uint32_t address, uint8_t value)
{
    (void)am_memory_write8(&m->memory, address, value);
}

static void wr16(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_write16(&m->memory, address, value);
}

static uint8_t rd8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    (void)am_memory_read8(&m->memory, address, &value);
    return value;
}

/* One guest read of CIA-A PRA, reduced to PA5..PA2 - test_disk_sense.c's
 * own probe, reused so the two suites cannot disagree about the path. */
static unsigned sense(am_machine_t *m)
{
    return (unsigned)((rd8(m, CIAA_PRA) >> 2) & 0x0Fu);
}

static void prb(am_machine_t *m, uint8_t value)
{
    wr8(m, CIAB_PRB, value);
}

/*
 * DF0's power sequence, as Table 8-5 requires it: "All software that
 * selects drives must set up the motor signal before selecting any
 * drives", because the latch takes MTRXD* at SEL0*'s falling edge.
 */
static void df0_power(am_machine_t *m, uint8_t prb_on)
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
static void df0_step(am_machine_t *m, uint8_t prb_base, int inward)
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
static void seek(am_machine_t *m, unsigned cyl, unsigned side)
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
static void seed_rotation(am_machine_t *m, uint16_t word)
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

static void arm_dma(am_machine_t *m, uint32_t address, uint16_t words, int write)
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
static uint64_t run_until_dskblk(am_machine_t *m, uint64_t budget)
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

static uint32_t fnv1a_track(const am_drive_t *drive)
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

static void group_a_vectors(void)
{
    static am_machine_t *m = &g_machine;
    unsigned mismatches = 0u;
    unsigned i;

    printf("(a) track synthesis against INDEPENDENT vectors "
           "(mfm_vectors.py, RKRM node015B/015C + G1/G3/G4)\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK,
          "a diskette is inserted between reset and the first step (ADR-0059 D3)");
    seek(m, AM_VEC_CYL, AM_VEC_SIDE);
    CHECK(m->drive.cyl == AM_VEC_CYL && m->drive.side == AM_VEC_SIDE,
          "the head is on the vector's track");
    CHECK(m->drive.trk_valid == 1u && m->drive.trk_cyl == AM_VEC_CYL
              && m->drive.trk_side == AM_VEC_SIDE,
          "a word boundary synthesised it, and the buffer carries its own "
          "identity (D2.1) rather than trusting the head");

    for (i = 0u; i < AM_VEC_SECTOR_WORDS; i++) {
        if (m->drive.trk[AM_VEC_SECTOR_BASE_PAL + i] != am_vec_sector_words[i]) {
            mismatches++;
        }
    }
    CHECK(mismatches == 0u,
          "*** all 544 MFM words of cylinder 1, side 1, sector 3 equal the "
          "INDEPENDENT generator's, word for word: the $AAAA preamble, the two "
          "$4489 marks, the info longword (G4), the zero label, both checksums "
          "(G1) and 512 data bytes in odd-then-even halves (I-DM3)");
    CHECK(m->drive.trk[AM_VEC_SECTOR_BASE_PAL + 2u] == AM_DRIVE_SYNC_WORD
              && m->drive.trk[AM_VEC_SECTOR_BASE_PAL + 3u] == AM_DRIVE_SYNC_WORD,
          "the two sync words are $4489 exactly - \"MFM encoded A1 without a "
          "clock pulse\" (node015B), left illegal on purpose");
    CHECK(fnv1a_track(&m->drive) == AM_VEC_TRACK_FNV_PAL,
          "*** the WHOLE PAL track - all 6,334 words, gap included - hashes to "
          "the generator's own FNV-1a: every sector, not just the sampled one");
    CHECK(m->drive.trk[AM_DRIVE_TRACK_WORDS_PAL - 1u] == AM_VEC_PAL_WORD_LAST
              && m->drive.trk[0] == AM_VEC_PAL_WORD_FIRST
              && m->drive.trk[1] == AM_VEC_PAL_WORD_GAP1,
          "*** C-DM12: the clock bit at the TRACK WRAP follows G3 across it - "
          "the first gap word is computed against the last word of sector 10, "
          "and both match the generator");
    CHECK(m->drive.trk[AM_DRIVE_TRACK_WORDS_PAL] == 0u
              && m->drive.trk[AM_DRIVE_TRACK_WORDS_NTSC - 1u] == 0u,
          "on PAL the buffer's words 6,334 to 6,391 stay ZERO and are never "
          "delivered - the buffer is deterministic on both profiles (D2.1)");

    /* The same medium on an NTSC machine: a longer gap, a longer track. */
    CHECK(compose(&g_machine_b, &am_machine_profile_a500_ntsc),
          "an NTSC machine is composed");
    CHECK(g_machine_b.drive.trk_len == AM_DRIVE_TRACK_WORDS_NTSC,
          "*** the NTSC drive's track is 6,392 words - the profile reaches the "
          "drive at the one wiring site, through the clock the bus holds");
    CHECK(am_machine_disk_insert(&g_machine_b, &g_medium) == AM_OK,
          "the same diskette is inserted in it");
    seek(&g_machine_b, AM_VEC_CYL, AM_VEC_SIDE);
    CHECK(fnv1a_track(&g_machine_b.drive) == AM_VEC_TRACK_FNV_NTSC,
          "*** the NTSC track hashes to the generator's NTSC figure: 408 gap "
          "words instead of 350, the same eleven sectors (G2a)");
}

static void group_a_roundtrip(void)
{
    static am_machine_t *m = &g_machine;
    unsigned cyl;
    unsigned side;
    unsigned bad_tracks = 0u;
    unsigned wrong_bytes = 0u;
    uint32_t generation_before;

    printf("(a) the round trip: every one of the 1,760 sectors encoded, "
           "erased and decoded back\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "the diskette is in");
    df0_power(m, PRB_ON_SIDE0);
    generation_before = g_medium.generation;

    for (cyl = 0u; cyl < AM_DRIVE_CYLINDERS; cyl++) {
        for (side = 0u; side < 2u; side++) {
            unsigned sector;
            unsigned i;
            uint8_t base = (side != 0u) ? PRB_ON_SIDE1 : PRB_ON_SIDE0;

            prb(m, base);
            (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);   /* synthesise this track */
            if (m->drive.trk_cyl != cyl || m->drive.trk_side != side) {
                bad_tracks++;
                continue;
            }
            /* Erase what was encoded, then declare the whole track written by
             * the guest and let the decoder put it back. */
            for (sector = 0u; sector < AM_DRIVE_SECTORS; sector++) {
                memset(&g_medium.bytes[((2u * cyl + side) * AM_DRIVE_SECTORS + sector)
                                       * AM_DRIVE_SECTOR_BYTES],
                       0, AM_DRIVE_SECTOR_BYTES);
            }
            m->drive.recording = 1u;
            m->drive.wspan_first = 0u;
            m->drive.wspan_len = m->drive.trk_len;
            m->drive.wspan_last = (uint16_t)(m->drive.trk_len - 1u);
            m->drive.trk_dirty = 1u;
            (void)am_drive_flush(&m->drive);

            for (sector = 0u; sector < AM_DRIVE_SECTORS; sector++) {
                const uint8_t *got = &g_medium.bytes[((2u * cyl + side)
                                                      * AM_DRIVE_SECTORS + sector)
                                                     * AM_DRIVE_SECTOR_BYTES];
                for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
                    if (got[i] != medium_byte(cyl, side, sector, i)) {
                        wrong_bytes++;
                    }
                }
            }
            if (side == 1u && (cyl + 1u) < AM_DRIVE_CYLINDERS) {
                df0_step(m, PRB_ON_SIDE0, 1);
            }
        }
    }

    CHECK(bad_tracks == 0u,
          "all 160 tracks synthesised under their own identity");
    CHECK(wrong_bytes == 0u,
          "*** all 1,760 sectors survive encode -> erase -> decode byte for "
          "byte: 901,120 bytes through the MFM layer and back, with the "
          "cyclic scan, both G1 checksums and the G4 offsets agreeing in "
          "both directions");
    CHECK(m->drive.bad_sectors == 0u,
          "*** and C-DM8's counter is 0 - not one sector inside a written run "
          "failed its own checksums");
    CHECK(g_medium.generation == generation_before + 1760u,
          "`generation` advanced exactly once per sector whose bytes actually "
          "changed (D5.3): 1,760 erased sectors, 1,760 advances");
}

/* ------------------------------------------------------------------ */
/* (b) THE MECHANISM                                                    */
/* ------------------------------------------------------------------ */

static void group_b_mechanism(void)
{
    static am_machine_t *m = &g_machine;

    printf("(b) the mechanism: motor, step, CHNG*, side, the sense lines "
           "and the three reset entries\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");

    /* --- the power-up posture (D3.2) --- */
    CHECK(m->drive.medium == NULL && m->drive.chng == 1u && m->drive.motor == 0u
              && m->drive.cyl == 0u && m->drive.side == 0u,
          "power-up: no diskette, the change latch SET (node01AA: \"set when "
          "the drive is first powered on\"), motor off, head at cylinder 0 "
          "(C-DM6)");
    CHECK(m->drive.prev_pins == 0x8Fu,
          "*** and the pins are seeded at their RESET LEVEL ($8F, DDRB = 0 so "
          "all five read their pull-ups) - seeding zero would invent five "
          "falling edges on the first tick");
    CHECK(m->drive.trk_len == AM_DRIVE_TRACK_WORDS_PAL,
          "the PAL track length reached the drive through the wiring site");

    /* --- the sense lines with no diskette --- */
    CHECK(am_drive_sense_bits(&m->drive) == 0x28u,
          "*** an empty DF0 at cylinder 0 answers $28: CHNG* low, TK0* low, "
          "WPRO* high (I-DM2), RDY* high (motor off, C-DK2 extended)");
    CHECK(sense(m) == 0x0Fu,
          "and nothing selected, a guest read of PRA still reads 1111 - only "
          "\"a selected drive\" drives these lines (node01AA)");

    /* --- the motor latch (C-DM11) --- */
    prb(m, PRB_IDLE);            /* the latch first - see df0_power's note */
    wr8(m, CIAB_DDRB, 0xFFu);
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    prb(m, PRB_OFF_SIDE0);           /* select with MTRXD* HIGH */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 0u,
          "selecting with MTRXD* high leaves the motor off");
    prb(m, (uint8_t)(PRB_OFF_SIDE0 & 0x7Fu));   /* MTRXD* low, still selected */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 0u,
          "*** and pulling MTRXD* low while ALREADY SELECTED does nothing: the "
          "latch is clocked by SEL0*'s falling edge alone (Table 8-5, "
          "node01AA's D flip-flop)");
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    prb(m, PRB_ON_SIDE0);            /* SEL0* falls with MTRXD* low, one write */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 1u,
          "*** C-DM11: SEL0* and PB7 changing in ONE PRB write latch the motor "
          "ON - the latch takes the value AFTER the write");

    /* --- the side (node01AA) --- */
    prb(m, PRB_ON_SIDE1);
    (void)elapse(m, 4u);
    CHECK(m->drive.side == 1u, "PB2 low selects side 1 (\"low for side 1\")");
    prb(m, PRB_ON_SIDE0);
    (void)elapse(m, 4u);
    CHECK(m->drive.side == 0u, "PB2 high selects side 0");

    /* --- the step, the outward refusal and the clamp --- */
    CHECK(am_drive_sense_bits(&m->drive) == 0x28u
              && (am_drive_sense_bits(&m->drive) & AM_DRIVE_SENSE_TK0) == 0u,
          "TK0* is LOW at cylinder 0 (Table 8-5) - C-DK1 retired");
    df0_step(m, PRB_ON_SIDE0, 0);
    CHECK(m->drive.cyl == 0u,
          "*** a step OUTWARD at cylinder 0 is REFUSED, not wrapped: \"All new "
          "drives must refuse to step outward in this condition\" (Table 8-5)");
    df0_step(m, PRB_ON_SIDE0, 1);
    CHECK(m->drive.cyl == 1u, "a step inward moves to cylinder 1 (PB1 = 0)");
    CHECK((am_drive_sense_bits(&m->drive) & AM_DRIVE_SENSE_TK0) != 0u,
          "and TK0* releases off cylinder 0");
    {
        unsigned i;

        for (i = 0u; i < 100u; i++) {
            df0_step(m, PRB_ON_SIDE0, 1);
        }
        CHECK(m->drive.cyl == AM_DRIVE_CYL_MAX,
              "*** C-DM2: 100 further inward steps CLAMP at cylinder 79 - no "
              "source says what a drive does past its last cylinder, so the "
              "model states a convention instead of wrapping");
        for (i = 0u; i < 100u; i++) {
            df0_step(m, PRB_ON_SIDE0, 0);
        }
        CHECK(m->drive.cyl == 0u, "and 100 outward steps return it to 0");
    }

    /* --- C-DM13: SEL0* and PB0 falling in one write --- */
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    CHECK(m->drive.cyl == 0u, "precondition: deselected, at cylinder 0");
    prb(m, (uint8_t)(PRB_ON_SIDE0 & 0xFCu));   /* SEL0* and PB0 low, PB1 low */
    (void)elapse(m, 8u);
    CHECK(m->drive.cyl == 1u,
          "*** C-DM13: SEL0* and DSKSTEP* falling in ONE PRB write step the "
          "drive - the step is judged on the pins after the write, exactly as "
          "the motor latch is");

    /* --- the CHNG* latch, with and without a diskette (I-DM1) --- */
    CHECK(m->drive.chng == 1u,
          "*** the change latch is still SET after those steps: \"the latch "
          "will not reset if there is no diskette installed\" (node01AA)");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is inserted");
    CHECK(m->drive.chng == 1u,
          "*** and inserting one does NOT clear it: \"It remains low until a "
          "disk is inserted AND a step pulse is received\" (Table 8-5)");
    CHECK((am_drive_sense_bits(&m->drive) & AM_DRIVE_SENSE_CHNG) == 0u,
          "so CHNG* is still low on the wire");
    df0_power(m, PRB_ON_SIDE0);
    df0_step(m, PRB_ON_SIDE0, 1);
    CHECK(m->drive.chng == 0u,
          "*** a step WITH a diskette clears it, and CHNG* releases - the "
          "faithful latch ADR-0055 could only approximate with a constant");
    CHECK((am_drive_sense_bits(&m->drive) & AM_DRIVE_SENSE_CHNG) != 0u,
          "CHNG* high on the wire");
    CHECK((am_drive_sense_bits(&m->drive) & AM_DRIVE_SENSE_RDY) == 0u,
          "*** RDY* is LOW now: the motor is on and a diskette is present "
          "(node0110 pin 1), with no spin-up delay (C-DM5)");

    /* --- the swap test, at cylinder 0 and above (I-DM1) --- */
    CHECK(am_machine_disk_eject(m) == AM_OK, "the diskette is ejected");
    CHECK(m->drive.chng == 1u && m->drive.medium == NULL,
          "eject sets the change latch: \"goes low whenever a disk is removed\"");
    CHECK((am_drive_sense_bits(&m->drive) & AM_DRIVE_SENSE_RDY) != 0u,
          "and RDY* goes high again - the motor still turns, but there is "
          "nothing installed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette goes back in");
    CHECK(am_machine_disk_insert(m, &g_medium_b) == AM_ERROR_INVALID_ARGUMENT,
          "*** inserting OVER a present diskette is refused (D6): a swap is "
          "always eject -> load -> insert, so the outgoing image gets its "
          "pending track decoded first");
    CHECK(m->drive.chng == 1u, "the swap left the latch set");
    df0_step(m, PRB_ON_SIDE0, 1);
    CHECK(m->drive.chng == 0u, "a step above cylinder 0 clears it");
    /* and now at cylinder 0, where the step is REFUSED */
    {
        unsigned i;

        for (i = 0u; i < AM_DRIVE_CYLINDERS; i++) {
            df0_step(m, PRB_ON_SIDE0, 0);
        }
    }
    CHECK(m->drive.cyl == 0u, "the head is back at cylinder 0");
    CHECK(am_machine_disk_eject(m) == AM_OK
              && am_machine_disk_insert(m, &g_medium) == AM_OK
              && m->drive.chng == 1u,
          "eject and insert again: the latch is set");
    df0_step(m, PRB_ON_SIDE0, 0);
    CHECK(m->drive.cyl == 0u && m->drive.chng == 0u,
          "*** I-DM1: a step REFUSED at cylinder 0 still clears the change "
          "latch. Table 8-5 says \"a step pulse\" and defines CHNG* itself; "
          "node0110's \"the head stepped\" leans the other way. INTERPRETATION, "
          "with a hardware trigger - this assertion is what a contrary reading "
          "would flip");
}

static void group_b_resets(void)
{
    static am_machine_t *m = &g_machine;
    am_drive_t before;
    uint64_t dresb_cck;

    printf("(b) the three reset entries, field by field (D3.2)\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 5u, 1u);
    df0_step(m, PRB_ON_SIDE1, 1);        /* clears CHNG*, head now at 6 */
    (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);
    CHECK(m->drive.cyl == 6u && m->drive.side == 1u && m->drive.motor == 1u
              && m->drive.chng == 0u && m->drive.trk_valid == 1u,
          "precondition: head at cylinder 6 side 1, motor on, latch clear, a "
          "track synthesised");

    /* --- the RESET instruction (DRESB): only the motor --- */
    before = m->drive;
    dresb_cck = m->timing.cck;
    CHECK(am_drive_dresb(&m->drive, dresb_cck) == AM_OK, "DRESB");
    CHECK(m->drive.motor == 0u,
          "*** DRESB turns the MOTOR OFF: \"External disk drives should respond "
          "to DRESB- by shutting off their motor flip-flops\" (node01AA), \"All "
          "drive motors turn off after system reset\" (Table 8-5)");
    CHECK(m->drive.medium == before.medium && m->drive.chng == before.chng
              && m->drive.cyl == before.cyl && m->drive.side == before.side,
          "*** and NOTHING ELSE: the diskette, the change latch, the head and "
          "the side are KEPT - a reset ejects nothing and moves no head. This "
          "is the whole reason the drive is not chipset state (ADR-0023 D6 "
          "would have reset all four)");
    CHECK(m->drive.prev_pins == before.prev_pins
              && m->drive.word == before.word
              && m->drive.trk_valid == before.trk_valid
              && m->drive.last_write_cck == before.last_write_cck
              && m->drive.bad_sectors == before.bad_sectors
              && m->drive.trk_len == before.trk_len,
          "the pins, the word, the buffer's validity, the write stamp, the "
          "bad-sector count and the track length are kept too");
    CHECK(m->drive.next_boundary_cck == UINT64_MAX
              && m->drive.rot_hold
                     == (uint8_t)(before.next_boundary_cck - (dresb_cck + 1u)),
          "*** R0467: the PHASE IS CAPTURED BY VALUE, not merely survived. DRESB "
          "disarms the schedule (I-1: the motor is now off) and holds exactly the "
          "distance that was left to the next boundary, next_boundary_cck - "
          "(now + 1) - the arithmetic transcribed here, never read back from the "
          "model. D3.2's \"the rotation is kept\" becomes \"the phase is kept\", "
          "the same physical statement about a stopped disk, and this is the whole "
          "reason the entry had to be given the clock (A1.2 item 7)");
    CHECK(m->drive.trk_dirty == 0u && m->drive.recording == 0u
              && m->drive.wspan_len == 0u,
          "the written run is empty after the decode DRESB performs first");

    /* --- am_machine_reset: the power-up posture, diskette included --- */
    CHECK(am_machine_reset(m) == AM_OK, "am_machine_reset");
    CHECK(m->drive.medium == &g_medium,
          "*** the diskette SURVIVES a machine reset - it is physically still "
          "in the drive (D1.6)");
    CHECK(m->drive.chng == 1u && m->drive.motor == 0u && m->drive.cyl == 0u
              && m->drive.side == 0u && m->drive.prev_pins == 0x8Fu,
          "and everything else is the power-up posture: change latch set, "
          "motor off, head at cylinder 0, pins at their reset level");
    CHECK(m->drive.rot_hold == 0u && m->drive.word == 0u
              && m->drive.next_boundary_cck == UINT64_MAX
              && m->drive.trk_valid == 0u && m->drive.trk_dirty == 0u
              && m->drive.wspan_len == 0u && m->drive.recording == 0u
              && m->drive.bad_sectors == 0u,
          "the rotation is rewound - the held phase 0, the word 0 and the "
          "schedule DISARMED with the motor (I-1) - the buffer invalid, the run "
          "empty, the counter zero");
    CHECK(m->drive.last_write_cck == 0u,
          "*** the write stamp is rewound with the master clock - "
          "am_timing_reset returns machine time to the origin, so a kept stamp "
          "would lie in the future. R0467: the drive no longer HAS a "
          "colour-clock count of its own to compare against - it is not ticked "
          "once per colour clock, so such a field would be a second, wrong "
          "clock - and the \"agrees with the master clock\" property moves to "
          "where it is actually observable, the stamp a stored word leaves "
          "(group (d)'s write test)");
    CHECK(m->drive.trk_len == AM_DRIVE_TRACK_WORDS_PAL,
          "the track length is NOT reset - it is the machine's identity, not "
          "its state");

    /* --- am_machine_shutdown flushes --- */
    CHECK(am_machine_disk_eject(m) == AM_OK, "eject before the shutdown case");
    CHECK(compose(m, &am_machine_profile_a500_pal)
              && am_machine_disk_insert(m, &g_medium) == AM_OK,
          "a fresh machine with the diskette");
    seek(m, 2u, 0u);
    m->drive.trk_dirty = 1u;
    m->drive.recording = 1u;
    m->drive.wspan_first = 0u;
    m->drive.wspan_len = m->drive.trk_len;
    m->drive.wspan_last = (uint16_t)(m->drive.trk_len - 1u);
    CHECK(am_machine_shutdown(m) == AM_OK, "am_machine_shutdown");
    CHECK(m->drive.trk_dirty == 0u && m->drive.recording == 0u,
          "*** shutdown DECODES a dirty track: a machine shut down with a "
          "guest's write still in the buffer loses nothing");
}

/* ------------------------------------------------------------------ */
/* (b) R0467's OWN MECHANISM: the scheduled boundary and the two hooks   */
/* ------------------------------------------------------------------ */

/*
 * These are the verifications the NEW MECHANISM actually needs, and no
 * others (ADR-0061 A1.5; the standing rule that a test must serve a real
 * objective). Everything above and below this group is BEHAVIOUR, which
 * this release must leave untouched; this group is the only part of the
 * suite that is about HOW the drive is now entered.
 *
 * THE ORACLE RULE (A1.5): no expectation here is read back from the new
 * implementation. Every expected colour clock is transcribed arithmetic -
 * an anchor plus k x 112 - for the reason test_bitplane_dma.c:51 states:
 * "A test that took its expectation from am_chipset.c would prove
 * nothing."
 */
static void group_b_schedule(void)
{
    static am_machine_t *m = &g_machine;
    uint64_t grid_anchor;
    uint64_t stop_cck;
    uint64_t start_cck;
    uint64_t resumed;
    uint16_t word_at_stop;
    uint8_t held;
    unsigned w;

    printf("(b) R0467: the armed-iff-spinning invariant, the phase across a "
           "stop and a DRESB, and the two hook sites\n");

    seed_medium(&g_medium);

    /* --- I-1 at five moments (A1.5's first new test) --- */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    CHECK(m->drive.motor == 0u && m->drive.next_boundary_cck == UINT64_MAX,
          "*** I-1 at POWER-UP: the motor is off and the schedule is DISARMED. "
          "UINT64_MAX is the sentinel precisely because zero-initialisation "
          "cannot produce it - a zero-filled drive would otherwise arm at "
          "colour clock 0 with its motor off, silently and for ever");
    df0_power(m, PRB_ON_SIDE0);
    CHECK(m->drive.motor == 1u && m->drive.next_boundary_cck != UINT64_MAX,
          "*** I-1 after a MOTOR-ON: spinning, and armed");
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    prb(m, PRB_OFF_SIDE0);            /* SEL0* falls with MTRXD* HIGH */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 0u && m->drive.next_boundary_cck == UINT64_MAX,
          "*** I-1 after a MOTOR-OFF: stopped, and disarmed");
    CHECK(am_machine_reset(m) == AM_OK, "am_machine_reset");
    CHECK(m->drive.motor == 0u && m->drive.next_boundary_cck == UINT64_MAX,
          "*** I-1 after am_machine_reset: stopped, and disarmed - and it needs "
          "no pin event, because am_drive_reset restores the whole power-up "
          "posture in the same call that rewinds the master clock");
    df0_power(m, PRB_ON_SIDE0);
    CHECK(am_drive_dresb(&m->drive, m->timing.cck) == AM_OK, "DRESB");
    CHECK(m->drive.motor == 0u && m->drive.next_boundary_cck == UINT64_MAX,
          "*** I-1 after a DRESB: stopped, and disarmed");

    /* --- the phase across a MOTOR STOP (E2) --- */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a fresh PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    (void)elapse(m, 37u);                 /* an arbitrary offset inside a word */
    grid_anchor = m->drive.next_boundary_cck;
    prb(m, PRB_IDLE);                     /* deselect: the disk keeps turning */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 1u,
          "deselecting does NOT stop the disk - Table 8-5's \"The drive will "
          "'remember' the state of its motor when it is not selected\"");
    word_at_stop = m->drive.word;
    prb(m, PRB_OFF_SIDE0);                /* SEL0* falls, MTRXD* HIGH: motor OFF */
    stop_cck = m->timing.cck;
    held = m->drive.rot_hold;
    CHECK(m->drive.motor == 0u && m->drive.next_boundary_cck == UINT64_MAX,
          "the motor latched OFF and the schedule disarmed");
    (void)elapse(m, 4000u);               /* an arbitrary interval, stopped */
    CHECK(m->drive.word == word_at_stop,
          "*** and a STOPPED disk does not rotate: 4,000 colour clocks pass and "
          "the word does not move");
    prb(m, PRB_MOTOR);                    /* MTRXD* low, still deselected */
    (void)elapse(m, 8u);
    prb(m, PRB_ON_SIDE0);                 /* SEL0* falls, MTRXD* low: motor ON */
    start_cck = m->timing.cck;
    resumed = m->drive.next_boundary_cck;
    CHECK(resumed == start_cck + 1u + (uint64_t)held,
          "*** the restart arms at (motor-on CCK + 1 + the held phase) - the "
          "arithmetic transcribed here, never read back from the model");
    /*
     * E2, AND THIS IS THE ONE THAT MATTERS - stated against the PRE-STOP
     * GRID, which is the only anchor that is independent of the stop.
     *
     * The phase still owed at the stop must be exactly the phase the grid
     * from BEFORE the stop implies, taken modulo the word period: the
     * boundaries advance by 112 each, so the anchor captured well before
     * the stop is congruent to the schedule at the moment it was
     * disarmed, however many boundaries fell in between. Every term below
     * is non-negative, so the arithmetic cannot wrap.
     *
     * WHAT THIS DELIBERATELY DOES NOT SAY (a test-authoring bug found by
     * this suite's own first run at R0467's Gate 3, recorded rather than
     * quietly corrected): it does NOT assert that `resumed` is a multiple
     * of 112 from the pre-stop grid. That was the first form of this
     * check and it FAILED, correctly - `resumed - grid_anchor` is
     * congruent to the STOPPED DURATION, which is arbitrary. Demanding
     * zero there would have demanded that the surface keep turning while
     * the motor is off, which is the opposite of the physics this release
     * models. The grid is SUPPOSED to shift by the time spent stopped;
     * what must survive is the phase.
     */
    CHECK((uint64_t)held
              == (((grid_anchor % (uint64_t)AM_DRIVE_WORD_CCK)
                   + (uint64_t)AM_DRIVE_WORD_CCK
                   - ((stop_cck + 1u) % (uint64_t)AM_DRIVE_WORD_CCK))
                  % (uint64_t)AM_DRIVE_WORD_CCK),
          "*** E2: the phase owed at the stop is exactly the phase the grid "
          "from BEFORE the stop implies - so the disk resumes where the surface "
          "left off, which is what \"the phase is kept\" means physically");

    /* --- the phase across a DRESB (E2) - the case A1.2 item 7 exists for --- */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a fresh PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    (void)elapse(m, 53u);                 /* a different arbitrary offset */
    grid_anchor = m->drive.next_boundary_cck;
    stop_cck = m->timing.cck;
    CHECK(am_drive_dresb(&m->drive, stop_cck) == AM_OK, "DRESB stops the motor");
    held = m->drive.rot_hold;
    CHECK(held == (uint8_t)(grid_anchor - (stop_cck + 1u)),
          "*** DRESB captured the phase BY VALUE: exactly the distance that was "
          "left to the next boundary");
    (void)elapse(m, 3000u);
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    prb(m, PRB_MOTOR);
    (void)elapse(m, 8u);
    prb(m, PRB_ON_SIDE0);
    start_cck = m->timing.cck;
    resumed = m->drive.next_boundary_cck;
    CHECK(resumed == start_cck + 1u + (uint64_t)held,
          "*** and the grid resumes IN PHASE across a DRESB too - the phase "
          "captured by DRESB above is exactly the phase the restart arms with. "
          "This is the case that decided am_drive_dresb's signature: zeroing "
          "the phase instead would shift the word grid by up to 111 colour "
          "clocks on exactly the RESET-then-restart path Kickstart takes");

    /* --- P2: a DDRB write ALONE is in the event set --- */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a fresh PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    wr8(m, CIAB_DDRB, 0x00u);             /* every port B line an INPUT */
    prb(m, PRB_ON_SIDE0);                 /* the LATCH says selected, motor on */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 0u && m->drive.prev_pins == 0x8Fu,
          "with DDRB = 0 the latch drives nothing: all five pins still read "
          "their pull-ups, so nothing has happened yet");
    wr8(m, CIAB_DDRB, 0xFFu);             /* THE DDRB WRITE ALONE drives them */
    (void)elapse(m, 8u);
    CHECK(m->drive.motor == 1u && (m->drive.prev_pins & AM_DRIVE_PIN_SEL0) == 0u,
          "*** P2: a DDRB WRITE ALONE, with PRB untouched, moved SEL0* low and "
          "the motor latched on its falling edge. This is the path ADR-0055 E1 "
          "objected was missing from the event set - it is in it, and this test "
          "is what says so");

    /* --- SITE B BITES: a RESET instruction with DF0 selected --- */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a fresh PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    for (w = 0u; w < AM_VEC_SECTOR_WORDS; w++) {
        (void)am_memory_storage_write16(&m->memory, READ_BUFFER + (uint32_t)w * 2u,
                                        am_vec_sector_words[w]);
    }
    arm_dma(m, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(m, 100u);
    (void)elapse(m, 20u * AM_DRIVE_WORD_CCK);
    CHECK(m->drive.recording == 1u && (m->drive.prev_pins & AM_DRIVE_PIN_SEL0) == 0u,
          "a written run is open, with DF0 SELECTED");
    /*
     * Execute a real RESET instruction, which is the only way to reach
     * am_machine.c's RESET clause and therefore hook site B. The overlay
     * is lifted the way Kickstart lifts it (DDRA := $03, PRA bit 0 := 0,
     * ADR-0022 D6) so that $000100 reads chip RAM rather than the ROM.
     */
    wr8(m, CIAA_DDRA, 0x03u);
    wr8(m, CIAA_PRA, 0x00u);
    (void)am_memory_storage_write16(&m->memory, 0x00000100u, 0x4E70u);  /* RESET */
    m->cpu.pc = 0x00000100u;
    CHECK(am_machine_step(m) == AM_OK, "the guest executes RESET");
    CHECK(m->drive.prev_pins == 0x8Fu,
          "*** SITE B BITES, and this is the assertion that fails without it: "
          "the CIA reset moved all five pins to their pull-ups WITH NO PRB OR "
          "DDRB WRITE (node0153), and the drive saw it AT THE INSTRUCTION. With "
          "only the memory-side hook, `prev_pins` would still say \"selected\" "
          "until the guest's next PRB write, and D5.2's run end on SEL0* rising "
          "would fire LATE - the exact defect this release was opened to avoid");
    CHECK(m->drive.recording == 0u && m->drive.trk_dirty == 0u,
          "and the run ended and decoded at the instruction");
    CHECK(m->drive.motor == 0u && m->drive.next_boundary_cck == UINT64_MAX,
          "with I-1 still holding across the RESET clause: motor off, disarmed");

    /* --- the bench posture: a bus with NO drive --- */
    {
        static am_timing_t bench_clk;
        static am_chipset_t bench_chip;
        static am_bus_t bench;

        CHECK(am_timing_init(&bench_clk, AM_TIMING_STANDARD_PAL) == AM_OK
                  && am_chipset_init(&bench_chip) == AM_OK
                  && am_bus_init(&bench, &bench_clk, &bench_chip) == AM_OK,
              "a bus composed WITHOUT a machine, so it has no drive");
        CHECK(bench.drive == NULL && am_bus_drive_pins_event(&bench) == AM_OK,
              "*** the bench posture: raising the pin event on a bus with no "
              "drive returns AM_OK and changes nothing. It is deliberately not "
              "an error - every suite that predates R0462 writes CIA-B PRB "
              "through such a bus, and eighteen of them would otherwise change "
              "behaviour for a release that has nothing to do with them");
        CHECK(am_bus_drive_pins_event(NULL) == AM_OK,
              "and a NULL bus answers the same way");
        CHECK(am_drive_next_boundary_cck(NULL) == UINT64_MAX,
              "*** and a NULL drive's scheduled clock is UINT64_MAX, so the "
              "bus's hot compare can never match a real colour clock - which is "
              "why enter_one_cck needs no NULL test of its own");
    }
}

/* ------------------------------------------------------------------ */
/* (c) THE INDEX                                                        */
/* ------------------------------------------------------------------ */

static unsigned take_flag(am_machine_t *m)
{
    uint8_t value = 0u;

    if ((m->chipset.cia_b.icr_data & AM_CIA_ICR_FLAG) == 0u) {
        return 0u;
    }
    (void)am_cia_read(&m->chipset.cia_b, AM_CIA_REG_ICR, &value);
    return 1u;
}

static void group_c_index(void)
{
    static am_machine_t *m = &g_machine;
    unsigned indices = 0u;
    uint64_t first = 0u;
    uint64_t second = 0u;
    uint64_t seed_cck = 0u;
    uint64_t flag_cck = 0u;
    uint64_t i;
    uint64_t budget;
    clock_t started;

    printf("(c) the index: one pulse per revolution on CIA-B's FLAG, and "
           "only from a selected, spinning, loaded drive (I-DM4)\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 0u, 0u);
    seed_rotation(m, (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 2u));
    (void)take_flag(m);

    started = clock();
    budget = (uint64_t)AM_DRIVE_TRACK_WORDS_PAL * AM_DRIVE_WORD_CCK
             + 4u * AM_DRIVE_WORD_CCK;
    for (i = 0u; i < budget; i++) {
        (void)elapse(m, 1u);
        if (take_flag(m)) {
            indices++;
            if (indices == 1u) {
                first = m->timing.cck;      /* R0467: the master clock, the */
            } else if (indices == 2u) {     /* drive has none of its own    */
                second = m->timing.cck;
            }
        }
    }
    CHECK(indices == 2u,
          "*** exactly TWO index pulses over one revolution plus a margin, "
          "seeded two words before the wrap");
    CHECK(second - first == (uint64_t)AM_DRIVE_TRACK_WORDS_PAL * AM_DRIVE_WORD_CCK,
          "*** and they are exactly 6,334 x 112 = 709,408 colour clocks apart: "
          "one revolution of the PAL track (G2a with G2b's 300 RPM)");
    printf("       [time] one PAL revolution of index counting: %.2f s\n",
           seconds_since(started));

    /* NTSC: the same rule on a longer track. */
    CHECK(compose(&g_machine_b, &am_machine_profile_a500_ntsc)
              && am_machine_disk_insert(&g_machine_b, &g_medium) == AM_OK,
          "an NTSC machine with the same diskette");
    seek(&g_machine_b, 0u, 0u);
    seed_rotation(&g_machine_b, (uint16_t)(AM_DRIVE_TRACK_WORDS_NTSC - 2u));
    seed_cck = g_machine_b.timing.cck;
    (void)take_flag(&g_machine_b);
    indices = 0u;
    for (i = 0u; i < 4u * AM_DRIVE_WORD_CCK; i++) {
        (void)elapse(&g_machine_b, 1u);
        if (take_flag(&g_machine_b)) {
            indices++;
            first = g_machine_b.drive.word;
            flag_cck = g_machine_b.timing.cck;
        }
    }
    CHECK(indices == 1u && first == 1u,
          "*** NTSC: the pulse falls at WORD 0, the start of the gap (D2.5), "
          "after 6,392 words rather than 6,334 - and an observer reading `word` "
          "RIGHT AFTER the index now sees 1, not 0. R0467 sharpened `word` to "
          "\"the word the next boundary delivers\", so it advances at the "
          "boundary itself rather than 111 colour clocks later. The word "
          "DELIVERED at the index is still word 0; only the instant at which a "
          "white-box observer between two boundaries sees the change moves");
    CHECK(indices == 1u
              && ((flag_cck - seed_cck - 1u) % (uint64_t)AM_DRIVE_WORD_CCK) == 0u,
          "*** and the pulse falls exactly on the 112-CCK grid measured from the "
          "seed - transcribed arithmetic (anchor + k x 112), not a figure read "
          "back from the model. THIS is the assertion that survives a change of "
          "mechanism, which is why both it and the `word` reading above are "
          "required rather than either alone");

    /* I-DM4's three negatives, each seeded one word before the wrap. */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a fresh PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 0u, 0u);
    seed_rotation(m, (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 1u));
    prb(m, PRB_IDLE);                       /* deselect, motor keeps turning */
    (void)take_flag(m);                     /* clear anything the seek left */
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(take_flag(m) == 0u,
          "*** a DESELECTED drive pulses no index: \"A selected drive pulses "
          "this signal low once for each revolution\" (node01AA)");
    CHECK(m->drive.word != (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 1u),
          "though the disk KEEPS TURNING while deselected - the motor latch "
          "\"remembers\" its state (Table 8-5), so only the pulse is gated");

    seek(m, 0u, 0u);
    seed_rotation(m, (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 1u));
    prb(m, PRB_IDLE);
    (void)elapse(m, 8u);
    prb(m, PRB_OFF_SIDE0);                  /* re-select with the motor OFF */
    (void)take_flag(m);
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(take_flag(m) == 0u && m->drive.motor == 0u,
          "*** a STOPPED drive pulses no index, and its rotation stops with it");

    seek(m, 0u, 0u);
    seed_rotation(m, (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 1u));
    CHECK(am_machine_disk_eject(m) == AM_OK, "the diskette is ejected");
    (void)take_flag(m);
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(take_flag(m) == 0u,
          "*** an EMPTY drive pulses no index - INTERPRETATION I-DM4: node01AA "
          "reads \"once for each revolution of its motor\", which would pulse "
          "with no disk; the index needs the disk. Hardware trigger");

    /* FLAG -> EXTER, one colour clock later (D4.5, disclosed). */
    CHECK(compose(m, &am_machine_profile_a500_pal)
              && am_machine_disk_insert(m, &g_medium) == AM_OK,
          "a fresh machine with a diskette");
    seek(m, 0u, 0u);
    /*
     * THE PENDING FLAG IS TAKEN FIRST, and this ordering is the test's
     * whole validity: the seek spins the disk for hundreds of colour clocks
     * and may itself cross word 0. A FLAG bit still set when the mask is
     * written asserts /IRQ at the write, the edge block latches EXTER one
     * clock later, and the INDEX under test then produces NO NEW EDGE -
     * INTREQ is a latch and a line that never released cannot rise again
     * (the model's own F-II1). The first run of this suite measured exactly
     * that and reported it as a missing EXTER; the model was right.
     */
    (void)take_flag(m);
    wr8(m, CIAB_ICR, (uint8_t)(0x80u | AM_CIA_ICR_FLAG));   /* SETCLR + FLAG */
    (void)elapse(m, 4u);                 /* the edge block sees /IRQ released */
    wr16(m, INTREQ, INT_EXTER);
    seed_rotation(m, (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 1u));
    {
        int flag_set = 0;
        int irq_set = 0;
        int exter_now = 1;
        unsigned k;

        /* ONE COLOUR CLOCK AT A TIME, because the claim under test is about
         * a single colour clock: a bulk elapse would run the CIA-B edge
         * block again inside the same call and see EXTER already set. */
        for (k = 0u; k < 2u * AM_DRIVE_WORD_CCK; k++) {
            (void)elapse(m, 1u);
            if ((m->chipset.cia_b.icr_data & AM_CIA_ICR_FLAG) != 0u) {
                flag_set = 1;
                irq_set = m->chipset.cia_b.irq_line != 0u;
                exter_now = (m->chipset.intreq & INT_EXTER) != 0u;
                break;
            }
        }
        CHECK(flag_set && irq_set,
              "the index raised CIA-B's FLAG bit and, with the mask set, /IRQ");
        CHECK(!exter_now,
              "*** EXTER is NOT set in the same colour clock: am_chipset_tick's "
              "CIA-B edge block had already run when the drive ticked");
        (void)elapse(m, 1u);
        CHECK((m->chipset.intreq & INT_EXTER) != 0u,
              "*** and it IS set one colour clock later - the disclosed "
              "one-CCK latency, stated rather than hidden (D4.5)");
    }
}

/* ------------------------------------------------------------------ */
/* (d) THROUGH THE CONTROLLER                                           */
/* ------------------------------------------------------------------ */

static void group_d_read(void)
{
    static am_machine_t *m = &g_machine;
    unsigned wrong = 0u;
    uint16_t i;
    uint64_t spent;
    clock_t started;

    printf("(d) a whole track read through R0464's controller, word for word\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    wr16(m, ADKCON, ADK_WORDSYNC);          /* WORDSYNC OFF: every word lands */
    arm_dma(m, READ_BUFFER, AM_DRIVE_TRACK_WORDS_PAL, 0);
    seed_rotation(m, 0u);

    started = clock();
    spent = run_until_dskblk(m, (uint64_t)AM_DRIVE_TRACK_WORDS_PAL
                                * AM_DRIVE_WORD_CCK + 100000u);
    CHECK(spent != 0u, "*** DSKBLK fires: a 6,334-word read completes");
    for (i = 0u; i < AM_DRIVE_TRACK_WORDS_PAL; i++) {
        uint16_t got = 0u;

        (void)am_memory_storage_read16(&m->memory,
                                       READ_BUFFER + (uint32_t)i * 2u, &got);
        if (got != m->drive.trk[i]) {
            wrong++;
        }
    }
    CHECK(wrong == 0u,
          "*** every one of the 6,334 words reached chip RAM, in order and "
          "with none lost or duplicated - the drive's 112-CCK word period and "
          "the controller's serializer period are the same figure, and the "
          "three DMA slots per line carry it through the FIFO");
    printf("       [time] the full-track read: %.2f s\n", seconds_since(started));
    CHECK(m->chipset.dsk_overflows == 0u && m->chipset.dsk_underruns == 0u,
          "and C-F1/C-F2 stayed at zero over the whole revolution");
}

/*
 * R0476 (ADR-0031 Amendment A2) - A WHOLE-TRACK READ WITH WORDSYNC **ON**,
 * THROUGH THE DRIVE, WHICH NOTHING EXERCISED BEFORE.
 *
 * Its absence was the real gap behind R-DEMO1, and it was found at R0476's
 * Gate 2 review rather than by me: group_d_read above writes
 * `wr16(m, ADKCON, ADK_WORDSYNC)` with bit 15 CLEAR, which is a CLEAR, so
 * every drive-level read in this file ran with the gate wide open and the
 * amended branch was never entered here at all.
 *
 * WHAT IT PROVES is exactly the shape RKM Devices Appendix C describes for
 * the Amiga's own trackdisk - "The Amiga does a full track read ... The data
 * buffer is examined ... It can then search past the gap for the next sync
 * byte" - and that Capricorn One executes: a buffer a loader can SEARCH.
 * The first transferred word is itself a $4489, being the SECOND of the
 * pair node015B of the RKM Devices manual puts at words 2-3 of every
 * sector; under the rule R0476 repealed it, and every later mark, would
 * have been withheld and the buffer would have been unsearchable.
 */
#define R0476_WORDS 1200u

static void group_d_read_wordsync(void)
{
    static am_machine_t *m = &g_machine;
    unsigned wrong = 0u;
    unsigned marks_ram = 0u;
    unsigned marks_trk = 0u;
    uint16_t first = 0u;
    uint16_t i;
    uint64_t spent;
    int found = 0;

    printf("(d) R0476: a whole-track read with WORDSYNC ON - the searchable "
           "buffer\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    wr16(m, DSKSYNC, AM_DRIVE_SYNC_WORD);
    wr16(m, ADKCON, (uint16_t)(ADK_SET | ADK_WORDSYNC));
    CHECK((m->chipset.adkcon & ADK_WORDSYNC) != 0u,
          "*** WORDSYNC is actually SET this time - bit 15 makes it a SET, and "
          "every other drive-level read in this file clears it instead");

    arm_dma(m, READ_BUFFER, (uint16_t)R0476_WORDS, 0);
    seed_rotation(m, 0u);
    spent = run_until_dskblk(m, ((uint64_t)AM_DRIVE_TRACK_WORDS_PAL
                                 + (uint64_t)R0476_WORDS)
                                * AM_DRIVE_WORD_CCK + 200000u);
    CHECK(spent != 0u,
          "*** DSKBLK fires: the read completes even though the gate had to "
          "open first, and the words before the first match never counted "
          "against LENGTH");

    for (i = 0u; i < AM_DRIVE_TRACK_WORDS_PAL; i++) {
        if (m->drive.trk[i] == AM_DRIVE_SYNC_WORD) {
            first = i;
            found = 1;
            break;
        }
    }
    CHECK(found, "the synthesised track has a sync mark to open the gate with");

    for (i = 0u; i < (uint16_t)R0476_WORDS; i++) {
        uint16_t got = 0u;
        uint16_t want = m->drive.trk[(uint16_t)((first + 1u + i)
                                                % AM_DRIVE_TRACK_WORDS_PAL)];

        (void)am_memory_storage_read16(&m->memory,
                                       READ_BUFFER + (uint32_t)i * 2u, &got);
        if (got != want) {
            wrong++;
        }
        if (got == AM_DRIVE_SYNC_WORD) {
            marks_ram++;
        }
        if (want == AM_DRIVE_SYNC_WORD) {
            marks_trk++;
        }
    }
    CHECK(wrong == 0u,
          "*** the buffer is the track from the word AFTER the first match, "
          "unbroken - \"DMA will start with the following word from the disk\" "
          "(node0195), and nothing after it is filtered");

    {
        uint16_t head = 0u;

        (void)am_memory_storage_read16(&m->memory, READ_BUFFER, &head);
        CHECK(head == AM_DRIVE_SYNC_WORD,
              "*** THE VERY FIRST TRANSFERRED WORD IS ITSELF A $4489 - the "
              "SECOND of the sector's pair. Under the rule R0476 repealed it "
              "was withheld, and this single assertion would have failed");
    }
    CHECK(marks_ram == marks_trk && marks_ram >= 2u,
          "*** and every sync mark the track carries in that span reached RAM, "
          "none filtered - which is what makes the buffer SEARCHABLE, the "
          "method RKM Devices Appendix C describes for trackdisk itself and "
          "the one Capricorn One uses");
    CHECK(m->chipset.dsk_overflows == 0u && m->chipset.dsk_underruns == 0u,
          "and C-F1/C-F2 stayed at zero with the gate in play");
}

static void group_d_write(void)
{
    static am_machine_t *m = &g_machine;
    unsigned wrong = 0u;
    unsigned i;
    uint32_t generation_before;
    uint64_t spent;
    int quiet = 0;
    uint64_t last_write = 0u;
    uint32_t generation = 0u;

    printf("(d) a write: the INDEPENDENT vector's 544 words, decoded into "
           "the image at the end of the run\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, AM_VEC_CYL, AM_VEC_SIDE);

    /* The guest's buffer IS the generator's sector - so what reaches the
     * image is what an independent implementation says those words mean. */
    for (i = 0u; i < AM_VEC_SECTOR_WORDS; i++) {
        (void)am_memory_storage_write16(&m->memory,
                                        READ_BUFFER + (uint32_t)i * 2u,
                                        am_vec_sector_words[i]);
    }
    memset(&g_medium.bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS
                            + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES],
           0, AM_DRIVE_SECTOR_BYTES);
    generation_before = g_medium.generation;

    arm_dma(m, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(m, 100u);

    /*
     * R0467 (specification Sec 9.3 item 6) - THE CLOCK PROPERTY'S NEW
     * CARRIER. The drive used to keep a colour-clock count of its own,
     * and group (b) asserted that it equalled the master clock after a
     * reset. That field is gone: the drive is no longer ticked once per
     * colour clock, so such a count would be a second, wrong clock.
     *
     * THE PROPERTY IS KEPT AND ITS CARRIER CHANGES. What `last_write_cck`
     * has to mean, for R0463's write-back to read it correctly, is "the
     * master clock at which the last word was stored" - and that is now
     * observable directly: every store happens inside a word boundary,
     * and the boundary is called with the master clock itself. So at each
     * boundary that extends the run, the stamp must EQUAL timing.cck.
     */
    {
        uint16_t seen = m->drive.wspan_len;
        unsigned stamps = 0u;
        int stamped_ok = 1;
        unsigned k;

        for (k = 0u; k < 8u * AM_DRIVE_WORD_CCK; k++) {
            (void)elapse(m, 1u);
            if (m->drive.wspan_len != seen) {
                seen = m->drive.wspan_len;
                stamps++;
                if (m->drive.last_write_cck != m->timing.cck) {
                    stamped_ok = 0;
                }
            }
        }
        CHECK(stamps > 0u && stamped_ok,
              "*** every stored word stamps `last_write_cck` with the MASTER "
              "CLOCK of the boundary that stored it - the property group (b) "
              "used to assert against the drive's own removed colour-clock "
              "count, now asserted where it is actually observable and where "
              "ADR-0059 D10's write-back reads it");
    }

    /* A 544-word write takes 544 serializer periods - 60,928 colour clocks -
     * plus the fetches that start it. (The first run of this suite budgeted
     * 200 periods for a 544-word transfer and reported a failure that was
     * entirely the harness's; recorded in the release document.) */
    spent = run_until_dskblk(m, (uint64_t)(AM_VEC_SECTOR_WORDS + 16u)
                                * AM_DRIVE_WORD_CCK);
    CHECK(spent != 0u, "*** DSKBLK fires at the end of the write transfer");
    CHECK(m->drive.wspan_len == AM_VEC_SECTOR_WORDS,
          "*** the drive recorded a CONTIGUOUS run of exactly 544 positions - "
          "one word stored per serializer period, at consecutive positions "
          "(D4.2's equal-period invariant)");
    CHECK(m->drive.trk_dirty == 1u,
          "the buffer is dirty, and the run is still open at DSKBLK: the "
          "controller's completion is one period AFTER the last take");
    CHECK(am_machine_disk_writes_quiet(m, &quiet, &last_write, &generation) == AM_OK
              && quiet == 0,
          "and writes-quiet says NO while the track is dirty");

    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);   /* a boundary with nothing armed */
    CHECK(m->drive.trk_dirty == 0u && m->drive.recording == 0u,
          "*** the next boundary finds \"not writing\" and ENDS THE RUN, which "
          "decodes it (D5.2) - a write does not wait for another transfer to "
          "reach the image");
    for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
        uint8_t got = g_medium.bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE)
                                      * AM_DRIVE_SECTORS + AM_VEC_SECTOR)
                                     * AM_DRIVE_SECTOR_BYTES + i];
        if (got != medium_byte(AM_VEC_CYL, AM_VEC_SIDE, AM_VEC_SECTOR, i)) {
            wrong++;
        }
    }
    CHECK(wrong == 0u,
          "*** all 512 bytes the INDEPENDENT generator encoded are back in the "
          "ADF at the G4 offset: the guest wrote MFM words this codebase never "
          "produced, and the decoder read them");
    CHECK(g_medium.generation == generation_before + 1u,
          "`generation` advanced exactly once - one sector's bytes changed");
    CHECK(m->drive.bad_sectors == 0u, "C-DM8's counter is 0");
    CHECK(am_machine_disk_writes_quiet(m, &quiet, &last_write, &generation) == AM_OK
              && quiet == 1 && generation == g_medium.generation
              && last_write != 0u,
          "*** writes-quiet now says YES, and reports the medium's generation "
          "and the colour clock of the last stored word - the three things "
          "ADR-0059 D10 asks this release for");

    /* generation does NOT move when the same content is written again. */
    generation_before = g_medium.generation;
    arm_dma(m, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(m, 100u);
    (void)run_until_dskblk(m, (uint64_t)(AM_VEC_SECTOR_WORDS + 16u)
                              * AM_DRIVE_WORD_CCK);
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(g_medium.generation == generation_before,
          "*** rewriting IDENTICAL content leaves `generation` alone (D5.3), "
          "so R0463's mark does not move and no write-back is provoked");
}

static void group_d_completion(void)
{
    static am_machine_t *m = &g_machine;
    unsigned i;
    uint64_t spent;

    printf("(d) a write completes whatever the drive does (D4.2), and a read "
           "armed on a silent drive waits (I-DM5)\n");

    seed_medium(&g_medium);
    for (i = 0u; i < 4u; i++) {
        const char *what[4] = {
            "*** DESELECTED mid-write: DSKBLK still fires",
            "*** MOTOR OFF mid-write: DSKBLK still fires",
            "*** NO DISKETTE at all: DSKBLK still fires",
            "*** EJECTED mid-write: DSKBLK still fires"
        };
        uint16_t stored_before;

        CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine");
        if (i != 2u) {
            CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
            seek(m, 0u, 0u);
        } else {
            df0_power(m, PRB_ON_SIDE0);
        }
        for (stored_before = 0u; stored_before < 64u; stored_before++) {
            (void)am_memory_storage_write16(&m->memory,
                                            READ_BUFFER + (uint32_t)stored_before * 2u,
                                            (uint16_t)(0x1000u + stored_before));
        }
        arm_dma(m, READ_BUFFER, 64u, 1);
        if (i == 0u) {
            prb(m, PRB_IDLE);
        } else if (i == 1u) {
            prb(m, PRB_IDLE);
            (void)elapse(m, 8u);
            prb(m, PRB_OFF_SIDE0);
        } else if (i == 3u) {
            (void)elapse(m, 8u * AM_DRIVE_WORD_CCK);   /* let some words land */
            CHECK(am_machine_disk_eject(m) == AM_OK, "ejected mid-write");
        }
        spent = run_until_dskblk(m, 200u * AM_DRIVE_WORD_CCK);
        CHECK(spent != 0u, what[i]);
        if (i == 0u || i == 1u) {
            CHECK(m->drive.trk_dirty == 0u && m->drive.recording == 0u,
                  "and the drive stored nothing: a run cannot be open where "
                  "D4.1 never records");
        }
    }

    /* I-DM5's three cases on the read side. */
    for (i = 0u; i < 3u; i++) {
        const char *what[3] = {
            "*** a read armed on a DESELECTED drive receives no word and waits",
            "*** a read armed on a STOPPED drive receives no word and waits",
            "*** a read armed on an EMPTY drive receives no word and waits"
        };

        CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine");
        if (i != 2u) {
            CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
        }
        seek(m, 0u, 0u);
        if (i == 0u) {
            prb(m, PRB_IDLE);
        } else if (i == 1u) {
            prb(m, PRB_IDLE);
            (void)elapse(m, 8u);
            prb(m, PRB_OFF_SIDE0);
        }
        wr16(m, ADKCON, ADK_WORDSYNC);
        arm_dma(m, READ_BUFFER, 4u, 0);
        spent = run_until_dskblk(m, 40u * AM_DRIVE_WORD_CCK);
        CHECK(spent == 0u && m->chipset.dsk_active != 0u, what[i]);
    }
    CHECK(1,
          "    (both emulators DISSENT: each delivers some word and completes a "
          "non-sync read, and they disagree with each other on the content in "
          "two of the three cases. I-DM5 keeps the model silent because no "
          "source says what Paula assembles from an undriven line)");
}

static void group_d_runs(void)
{
    static am_machine_t *m = &g_machine;
    unsigned i;
    uint64_t spent;

    printf("(d) what ends a written run, and what the decoder does with it "
           "(D5.1-D5.3)\n");

    seed_medium(&g_medium);

    /* A run crossing word 0, and a run longer than one revolution. */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    for (i = 0u; i < AM_VEC_SECTOR_WORDS; i++) {
        (void)am_memory_storage_write16(&m->memory,
                                        READ_BUFFER + (uint32_t)i * 2u,
                                        am_vec_sector_words[i]);
    }
    arm_dma(m, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(m, (uint16_t)(AM_DRIVE_TRACK_WORDS_PAL - 200u));
    (void)run_until_dskblk(m, (uint64_t)(AM_VEC_SECTOR_WORDS + 16u)
                              * AM_DRIVE_WORD_CCK);
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    CHECK(m->drive.wspan_first > m->drive.wspan_last,
          "*** a run that CROSSES WORD 0: positions are taken modulo the track "
          "length, so its first position is above its last (D5.1)");
    CHECK(m->drive.trk_dirty == 0u,
          "and it decoded normally - the cyclic inside-test found the sector "
          "that spans the wrap");

    /* A write longer than one revolution: the seam. */
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    {
        uint32_t words = AM_DRIVE_TRACK_WORDS_PAL + 600u;
        uint32_t w;

        for (w = 0u; w < words; w++) {
            (void)am_memory_storage_write16(&m->memory, READ_BUFFER + w * 2u,
                                            (uint16_t)(0xAAAAu));
        }
        arm_dma(m, READ_BUFFER, (uint16_t)words, 1);
        seed_rotation(m, 0u);
        spent = run_until_dskblk(m, (uint64_t)words * AM_DRIVE_WORD_CCK + 100000u);
        CHECK(spent != 0u, "a write of one revolution plus 600 words completes");
        CHECK(m->drive.wspan_len == AM_DRIVE_TRACK_WORDS_PAL,
              "*** `wspan_len` SATURATES at one track: a longer write covers "
              "the whole track and the later words overwrite the earlier ones "
              "(D5.1)");
        CHECK((uint32_t)(m->drive.wspan_first + words - 1u)
                  % AM_DRIVE_TRACK_WORDS_PAL == (uint32_t)m->drive.wspan_last,
              "and the seam sits exactly where the last of the 6,934 stored "
              "words landed, counted from the run's own first position - which "
              "is NOT word 0, because the serializer starts at a DMA fetch and "
              "the drive's rotation has its own phase");
        (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
        CHECK(m->drive.trk_dirty == 0u,
              "the run decoded; every sector it overwrote with $AAAA is gone "
              "from the buffer, so nothing decodable remained inside it");
    }

    /* Each of the remaining run-enders, one machine each. */
    for (i = 0u; i < 5u; i++) {
        const char *what[5] = {
            "*** SEL0* going high ends the run and decodes it",
            "*** the motor going off ends the run and decodes it",
            "*** a DISARM (DSKLEN bit 15 clear) ends the run at the next boundary",
            "*** am_machine_reset mid-write ends the run and decodes it",
            "*** the RESET instruction mid-write ends the run and decodes it"
        };
        uint32_t w;

        CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine");
        CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
        seek(m, 1u, 1u);
        for (w = 0u; w < AM_VEC_SECTOR_WORDS; w++) {
            (void)am_memory_storage_write16(&m->memory, READ_BUFFER + w * 2u,
                                            am_vec_sector_words[w]);
        }
        arm_dma(m, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
        seed_rotation(m, 100u);
        (void)elapse(m, 20u * AM_DRIVE_WORD_CCK);   /* some words are stored */
        CHECK(m->drive.recording == 1u, "a run is open");

        if (i == 0u) {
            prb(m, PRB_IDLE);
            (void)elapse(m, 8u);
        } else if (i == 1u) {
            prb(m, PRB_IDLE);
            (void)elapse(m, 8u);
            prb(m, PRB_OFF_SIDE0);
            (void)elapse(m, 8u);
        } else if (i == 2u) {
            wr16(m, DSKLEN, 0x4000u);
            (void)elapse(m, 2u * AM_DRIVE_WORD_CCK);
        } else if (i == 3u) {
            (void)am_machine_reset(m);
        } else {
            (void)am_drive_dresb(&m->drive, m->timing.cck);
        }
        CHECK(m->drive.recording == 0u && m->drive.trk_dirty == 0u, what[i]);
    }
}

/* ------------------------------------------------------------------ */
/* (e) DETERMINISM                                                      */
/* ------------------------------------------------------------------ */

static int drive_state_equal(const am_drive_t *a, const am_drive_t *b)
{
    /* The medium POINTER is excluded and compared as presence, because two
     * machines necessarily hold different addresses (ADR-0015 D8's rule for
     * wiring, applied to the one pointer in this struct). Everything after
     * it is plain state and is compared byte for byte. */
    const char *pa = (const char *)a + offsetof(am_drive_t, cyl);
    const char *pb = (const char *)b + offsetof(am_drive_t, cyl);
    size_t n = sizeof(am_drive_t) - offsetof(am_drive_t, cyl);

    if ((a->medium != NULL) != (b->medium != NULL)) {
        return 0;
    }
    return memcmp(pa, pb, n) == 0;
}

static void group_e_determinism(void)
{
    static am_machine_t *a = &g_machine;
    static am_machine_t *b = &g_machine_b;
    unsigned i;
    int diverged = 0;

    printf("(e) determinism: two machines, compared as MACHINE + MEDIUM\n");

    seed_medium(&g_medium);
    seed_medium(&g_medium_b);
    CHECK(compose(a, &am_machine_profile_a500_pal)
              && compose(b, &am_machine_profile_a500_pal),
          "two PAL machines are composed");
    CHECK(am_machine_disk_insert(a, &g_medium) == AM_OK
              && am_machine_disk_insert(b, &g_medium_b) == AM_OK,
          "each gets its own copy of the same image");
    CHECK(drive_state_equal(&a->drive, &b->drive),
          "and the two drives start equal");

    /* The vector's own track: its info longword names track 2*1+1, and the
     * decoder checks that against the BUFFER'S identity - so writing it
     * anywhere else is correctly rejected, which is what the first run of
     * this suite actually observed (recorded in the release document). */
    seek(a, AM_VEC_CYL, AM_VEC_SIDE);
    seek(b, AM_VEC_CYL, AM_VEC_SIDE);
    for (i = 0u; i < AM_VEC_SECTOR_WORDS; i++) {
        (void)am_memory_storage_write16(&a->memory, READ_BUFFER + i * 2u,
                                        am_vec_sector_words[i]);
        (void)am_memory_storage_write16(&b->memory, READ_BUFFER + i * 2u,
                                        am_vec_sector_words[i]);
    }
    /* Erase the sector the vector encodes in BOTH images, so the decode has
     * something to change: rewriting identical content correctly leaves
     * `generation` alone (D5.3), which the first run of this suite observed
     * and mis-read as the transfer having done nothing. */
    memset(&g_medium.bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS
                            + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES],
           0, AM_DRIVE_SECTOR_BYTES);
    memset(&g_medium_b.bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS
                              + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES],
           0, AM_DRIVE_SECTOR_BYTES);
    arm_dma(a, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    arm_dma(b, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(a, 100u);
    seed_rotation(b, 100u);
    for (i = 0u; i < 700u; i++) {
        (void)elapse(a, AM_DRIVE_WORD_CCK);
        (void)elapse(b, AM_DRIVE_WORD_CCK);
        if (!drive_state_equal(&a->drive, &b->drive)) {
            diverged = 1;
            break;
        }
    }
    CHECK(!diverged,
          "*** the two drives stay byte-identical through a whole write "
          "transfer and its decode - 78,400 colour clocks compared every word "
          "period, with no host time and no randomness anywhere in the path");
    CHECK(memcmp(&a->chipset, &b->chipset, sizeof(a->chipset)) == 0,
          "and so do the two chipsets");
    CHECK(memcmp(g_medium.bytes, g_medium_b.bytes, sizeof(g_medium.bytes)) == 0
              && g_medium.generation == g_medium_b.generation,
          "*** and the two MEDIA agree byte for byte, generation included - "
          "the snapshot this release makes machine + medium (D1.4)");
    CHECK(g_medium.generation != 0u,
          "(the comparison is not vacuous: the transfer really did change the "
          "images)");
}

/* ------------------------------------------------------------------ */
/* (f) STRUCTURE                                                        */
/* ------------------------------------------------------------------ */

static int file_contains(const char *relative, const char *needle, int *out_ok)
{
    /* Sized well above the largest file scanned (am_chipset.c, ~500 KB at
     * R0462) with room to grow: a truncated read FAILS the check rather
     * than passing on a partial file (R0387's rule). */
    static char buffer[2000000];
    char path[512];
    FILE *f;
    size_t n;

    *out_ok = 0;
    snprintf(path, sizeof(path), "%s/%s", AM_SRC_DIR, relative);
    f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    n = fread(buffer, 1u, sizeof(buffer) - 1u, f);
    (void)fclose(f);
    if (n == 0u || n >= sizeof(buffer) - 1u) {
        return 0;            /* unread or truncated: the caller fails loudly */
    }
    buffer[n] = '\0';
    *out_ok = 1;
    return strstr(buffer, needle) != NULL;
}

static void group_f_structure(void)
{
    int ok_a = 0;
    int ok_b = 0;
    int ok_c = 0;
    int ok_d = 0;
    int hit;

    printf("(f) structure: the sizes, and the one-way arrows read in the "
           "source text\n");

    CHECK(sizeof(am_machine_t) == 1333048u,
          "*** sizeof(am_machine_t) is 1,333,048 - the compiler's figure, "
          "measured at Gate 3 and asserted, never predicted: 1,320,200 before "
          "R0462 plus the 12,840-byte am_drive_t (D1.5's own argument for "
          "keeping the 880 KiB medium OUTSIDE the struct). The Pi 4 image's "
          "own assertions in src/hal/rpi4/main.c and mmu.h are owed to the "
          "integration step");
    CHECK(sizeof(am_drive_t) == 12840u && sizeof(am_disk_medium_t) == 901124u,
          "am_drive_t is 12,840 bytes (the NTSC track buffer is 12,784 of "
          "them) and am_disk_medium_t is 901,124");
    CHECK(sizeof(am_drive_t) == 12840u && sizeof(am_machine_t) == 1333048u,
          "*** R0467 RE-MEASURED BOTH AT ITS OWN GATE 3 (ADR-0054 D5: the "
          "compiler's figure, never predicted) and they did NOT move - which is "
          "a result, not an omission. The release changes three am_drive_t "
          "fields and all three are size-neutral BY CONSTRUCTION: rot_cck -> "
          "rot_hold is uint8_t for uint8_t in the same position, and "
          "next_boundary_cck replaces the removed cck, uint64_t for uint64_t in "
          "the same position. A figure that had moved would have meant the "
          "layout changed where the specification said it would not");

    hit = file_contains("src/machine/am_drive.c", "chipset->", &ok_a);
    CHECK(ok_a && !hit,
          "*** src/machine/am_drive.c dereferences NO am_chipset_t field: it "
          "reaches the chip side through five named entries and nothing else "
          "(D4.4)");
    hit = file_contains("src/machine/am_drive.c", "am_cia_p", &ok_a);
    CHECK(ok_a && !hit, "and it calls no am_cia_* function");
    hit = file_contains("src/machine/am_chipset.c", "drive->", &ok_b);
    CHECK(ok_b && !hit,
          "*** src/machine/am_chipset.c reads NO am_drive_t field - the sense "
          "lines cross as a VALUE, which is what keeps the coupling one-way "
          "(D3.6)");
    hit = file_contains("src/machine/am_memory.c", "drive->", &ok_c);
    CHECK(ok_c && !hit,
          "*** and neither does src/machine/am_memory.c: it asks the bus for "
          "the sense value and gains no dereference of the bus's drive wire");
    hit = file_contains("src/machine/am_memory.c", ".bytes", &ok_c);
    CHECK(ok_c && !hit, "nor does it touch a medium's bytes");
    hit = file_contains("src/machine/am_chipset.c", "am_disk_medium", &ok_b);
    CHECK(ok_b && !hit,
          "*** am_disk_medium_t is not even NAMED in the chipset: inside "
          "src/machine/ the diskette is reachable only through "
          "am_drive_t.medium (D7.1(f))");
    hit = file_contains("src/machine/am_machine.c", "->bytes", &ok_d);
    CHECK(ok_d && !hit,
          "and am_machine.c passes the medium's pointer through without ever "
          "reading its bytes");
}

/* ------------------------------------------------------------------ */

int main(void)
{
    clock_t started = clock();

    printf("=== Aminds R0462 - the drive and the medium: DF0 with a diskette "
           "(ADR-0061) ===\n\n");

    group_a_vectors();
    group_a_roundtrip();
    group_b_mechanism();
    group_b_resets();
    group_b_schedule();
    group_c_index();
    group_d_read();
    group_d_read_wordsync();
    group_d_write();
    group_d_completion();
    group_d_runs();
    group_e_determinism();
    group_f_structure();

    printf("\n%d checks in 6 groups (a-f), %.2f s\n", g_checks,
           seconds_since(started));
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
