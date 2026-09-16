/*
 * am_drive.h - DF0, THE INTERNAL FLOPPY DRIVE (R0462, ADR-0061,
 * RATIFIED revision 8; Gate 1 specification
 * releases/R0462_Drive_And_Medium/specs/drive_and_medium.md).
 *
 * The mechanism, the MFM encoder and the cyclic decoder. R0416 built
 * the Paula-side controller and R0464 gave it a FIFO and its own write
 * serializer clock; this is the other side of that boundary - the thing
 * that actually has a motor, a head, a change latch and a diskette.
 *
 * WHAT IT IS, in one sentence: a per-colour-clock participant that
 * samples five CIA-B pins, turns the medium's bytes into the word under
 * the head every 112 colour clocks, hands that word to the controller,
 * stores the words the controller presents, and decodes them back into
 * the medium when the write ends.
 *
 * FIVE THINGS IT DELIBERATELY IS NOT.
 *
 *   1. IT IS NOT A CLOCK FOR THE CONTROLLER (D4.2). A write completes
 *      with DF0 deselected, stopped, empty or ejected mid-write, because
 *      flow control is Paula's and the drive interface has no handshake
 *      line (node0110, node01AA). The drive only STORES.
 *   2. IT IS NOT CHIPSET STATE (D3.1). `am_chipset_reset` resets every
 *      chipset field and runs on the RESET instruction (ADR-0023 D6),
 *      and a drive's change latch and head do NOT reset on DRESB.
 *   3. IT DOES NOT REACH A CIA (D4.4). Pins come through
 *      `am_chipset_disk_drive_pins` and the index through
 *      `am_chipset_disk_index`; src/machine/am_drive.c calls no
 *      am_cia_* function and reads no am_chipset_t field, and
 *      tests/machine/test_disk_drive.c checks both directions.
 *   4. IT DOES NOT OWN THE DISKETTE (D1). `medium` is a pointer to
 *      caller storage, and it is STATE rather than wiring: insert and
 *      eject are guest-observable input events, and the diskette stays
 *      in the drive across both kinds of reset.
 *   5. IT IS NOT A FORMAT LAYER. It knows one format - the
 *      Commodore-Amiga one of RKRM Appendix C, under hypotheses G1-G4 -
 *      and nothing about copy protection, raw flux or IPF.
 *
 * WHAT IS HYPOTHESIS HERE, named once so no reader has to guess (the
 * full statements are ADR-0061's table and docs/research_gate0.md):
 * G1 the two checksums, G2a the gap and track length, G2b 300 RPM and
 * 7 colour clocks per cell, G3 the clock bit, G4 the ADF order and the
 * header fields; I-DM1 a refused step still clears CHNG*, I-DM2 the
 * reset write-protect flip-flops are not WPRO*, I-DM3 node015C's shift
 * wording, I-DM4 no index without a diskette, I-DM5 a deselected,
 * stopped or empty drive delivers no words at all.
 */
#ifndef AMINDS_AM_DRIVE_H
#define AMINDS_AM_DRIVE_H

#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_timing.h"
#include "aminds/am_disk_medium.h"

struct am_chipset;

/* ------------------------------------------------------------------ *
 * THE GEOMETRY AND THE RATES
 * ------------------------------------------------------------------ */

/*
 * THE TRACK (G2a, WinUAE's FLOPPY_WRITE_LEN/FLOPPY_GAP_LEN at the
 * project's pin; evidence docs/sources/emulator_disk_format_g1_g2a_g3_g4
 * .txt:152-163). A track is a GAP of $AAAA words followed by eleven
 * 544-word sectors with no gaps between them - RKRM node015B's own
 * "Nulls written as a gap, then 11 or 22 sectors of data. No gaps
 * written between sectors.", whose LENGTH the primary sources never
 * state.
 *
 *   PAL   350 + 11*544 = 6,334 words
 *   NTSC  408 + 11*544 = 6,392 words
 *
 * vAmiga DISSENTS on the gap's existence (it writes none). node015B
 * decides existence and is why the gap is here; the length is G2a's.
 */
#define AM_DRIVE_SECTORS            11u
#define AM_DRIVE_SECTOR_BYTES      512u
#define AM_DRIVE_SECTOR_WORDS      544u   /* 1,088 MFM bytes */
#define AM_DRIVE_TRACK_WORDS_PAL  6334u
#define AM_DRIVE_TRACK_WORDS_NTSC 6392u
#define AM_DRIVE_GAP_WORDS_PAL     350u
#define AM_DRIVE_GAP_WORDS_NTSC    408u
#define AM_DRIVE_CYLINDERS          80u
#define AM_DRIVE_CYL_MAX            79u

/*
 * ONE WORD EVERY 112 COLOUR CLOCKS, and this figure MUST EQUAL the
 * controller's serializer period (AM_CHIPSET_DSK_WSER_PERIOD, a
 * Register invariant): ADKCON FAST's "two microseconds per bit cell"
 * (node0194) quantised at 7 colour clocks per cell (G2b). A drive
 * sampling faster than the controller presents duplicates words; one
 * sampling slower drops them.
 */
#define AM_DRIVE_WORD_CCK          112u

/* node015B: "two bytes of 00 data (MFM = $AAAA each)" and "two bytes of
 * A1* ... (MFM = $4489 each)"; AHRM node0195 calls $4489 "the magic MFM
 * sync mark value". */
#define AM_DRIVE_GAP_WORD       0xAAAAu
#define AM_DRIVE_SYNC_WORD      0x4489u

/*
 * THE FOUR SENSE LINES, in ADR-0055 D2's own bit positions (CIA-A
 * PA2-PA5, node0117). ALL FOUR ARE ACTIVE LOW: a set bit means the line
 * is NOT asserted.
 */
#define AM_DRIVE_SENSE_CHNG     0x04u   /* PA2 DSKCHANGE* */
#define AM_DRIVE_SENSE_WPRO     0x08u   /* PA3 DSKPROT*   */
#define AM_DRIVE_SENSE_TK0      0x10u   /* PA4 DSKTRACK0* */
#define AM_DRIVE_SENSE_RDY      0x20u   /* PA5 DSKRDY*    */
#define AM_DRIVE_SENSE_MASK     0x3Cu

/*
 * THE FIVE PINS THE DRIVE READS, in CIA-B PRB's own bit positions
 * (Table 8-5). `am_chipset_disk_drive_pins` returns exactly these five
 * and zeroes the other three - PB4-PB6 are SEL1*-SEL3*, which are no
 * business of DF0's (ADR-0055 D1: no external drives).
 */
#define AM_DRIVE_PIN_STEP       0x01u   /* PB0 DSKSTEP*, active low     */
#define AM_DRIVE_PIN_DIREC      0x02u   /* PB1 DSKDIREC, 0 = inward     */
#define AM_DRIVE_PIN_SIDE       0x04u   /* PB2 DSKSIDE, 0 = upper head  */
#define AM_DRIVE_PIN_SEL0       0x08u   /* PB3 DSKSEL0*, active low     */
#define AM_DRIVE_PIN_MOTOR      0x80u   /* PB7 DSKMOTOR*, active low    */
#define AM_DRIVE_PIN_MASK       0x8Fu

/*
 * THE RESET PIN LEVEL (D3.2). A reset CIA-B has DDRB = 0 (node0153), so
 * every one of the five reads its passive pull-up: nothing selected,
 * motor off, no step edge pending.
 */
#define AM_DRIVE_PINS_AT_RESET  AM_DRIVE_PIN_MASK

/* ------------------------------------------------------------------ *
 * THE STATE
 * ------------------------------------------------------------------ */

typedef struct am_drive {
    /*
     * THE DISKETTE, or NULL (D1.3, D1.6). STATE, NOT WIRING: it is not
     * one of ADR-0015 D8's pointers "set once at init and never change",
     * because insert and eject are input events the guest can observe.
     * It SURVIVES am_machine_reset and the RESET instruction, for the
     * physical reason that a reset does not eject a diskette.
     *
     * It is the ONE pointer in this struct, which is what lets a
     * cross-instance comparison cover every other field with a plain
     * memcmp and compare this one as "present or not" (D7.1(e)).
     */
    am_disk_medium_t *medium;

    uint8_t  cyl;        /* head cylinder, 0..79 (C-DM2 clamps, C-DM6) */
    uint8_t  side;       /* 1 - PB2's pin (node01AA: SIDEB* low = side 1) */
    uint8_t  motor;      /* the motor latch, taken at SEL0*'s falling edge */
    /*
     * THE CHANGE LATCH, and it is a LATCH rather than a level - which is
     * the whole of what ADR-0055's constant could not be. Table 8-5:
     * "The signal goes low whenever a disk is removed. It remains low
     * until a disk is inserted AND a step pulse is received." Set means
     * CHNG* is asserted (PA2 low).
     */
    uint8_t  chng;
    uint8_t  prev_pins;  /* the five pins at the last sample */

    uint8_t  rot_cck;    /* 0..111, the phase inside the current word  */
    uint16_t word;       /* the word position under the head           */

    /*
     * THE TRACK BUFFER, sized for NTSC's 6,392 words (12,784 bytes) and
     * used to `trk_len` words. On PAL the words above 6,333 stay zero
     * and are never delivered, so the buffer is deterministic either way
     * (D2.1).
     *
     * ITS IDENTITY IS trk_cyl/trk_side, NEVER THE HEAD'S POSITION, and
     * that separation is load-bearing: the decoder runs on the identity,
     * so a guest that writes a track and then steps away still has its
     * words decoded against the track they were written to.
     */
    uint16_t trk[AM_DRIVE_TRACK_WORDS_NTSC];
    uint8_t  trk_cyl;
    uint8_t  trk_side;
    uint8_t  trk_valid;
    uint8_t  trk_dirty;  /* the guest has written into trk[] */

    /*
     * THE WRITTEN RUN (D5.1): the contiguous sequence of word boundaries
     * at which a presented word was stored, taken MODULO the track
     * length, so a run may cross word 0. `wspan_len` saturates at one
     * track - a write longer than a revolution covers the whole track
     * and the later words overwrite the earlier ones - and the SEAM of a
     * saturated run is the edge after `wspan_last`.
     */
    uint16_t wspan_first;
    uint16_t wspan_len;
    uint16_t wspan_last;
    uint8_t  recording;

    /*
     * The colour clock at which the last word was stored, for R0463's
     * write-back (ADR-0059 D10). EJECT KEEPS IT, deliberately: a caller
     * writing back an ejected image still wants to know when the guest
     * last wrote.
     */
    uint64_t last_write_cck;
    /* C-DM8: invalid sectors found wholly inside a closed run. */
    uint32_t bad_sectors;

    /*
     * THE PROFILE'S TRACK LENGTH - IDENTITY, NOT STATE (Gate 3's
     * amendment to specification §1.3). Written once by
     * am_bus_drive_attach through am_drive_set_video_standard and never
     * again; a reset that rewrote it would turn a reset NTSC machine
     * into a PAL one. am_drive_init leaves the PAL figure, the reference
     * machine's, so a drive ticked on the bench without an attach is
     * still deterministic.
     */
    uint16_t trk_len;
    /*
     * THE DRIVE'S OWN COUNT OF COLOUR CLOCKS, and it EQUALS the master
     * clock: the drive is ticked exactly once per colour clock from
     * enter_one_cck, both start at 0, and am_machine_reset rewinds both.
     * It exists because am_drive_tick is handed the chipset and not the
     * clock, and `last_write_cck` has to be in colour clocks.
     */
    uint64_t cck;
} am_drive_t;

/* ------------------------------------------------------------------ *
 * THE ENTRIES
 * ------------------------------------------------------------------ */

/*
 * THE FOUR LIFECYCLE ENTRIES, and they are FOUR rather than one because
 * the AHRM gives three different answers (D3.2). The whole mapping,
 * field by field, is the specification's table; the summary is:
 *
 *   am_drive_init   POWER-UP. No diskette, change latch SET
 *                   ("set when the drive is first powered on",
 *                   node01AA), motor off, head at cylinder 0 (C-DM6).
 *   am_drive_reset  am_machine_reset, the POWER-UP POSTURE - except
 *                   that the DISKETTE STAYS IN THE DRIVE. A dirty track
 *                   is decoded first, so a reset loses no guest write.
 *   am_drive_dresb  THE RESET INSTRUCTION. "External disk drives should
 *                   respond to DRESB- by shutting off their motor
 *                   flip-flops" (node01AA) and "All drive motors turn
 *                   off after system reset" (Table 8-5) - SO ONLY THE
 *                   MOTOR GOES OFF. The change latch, the head, the
 *                   rotation and the stamp are KEPT: a reset does not
 *                   move a head or eject a diskette. A dirty track is
 *                   decoded first.
 *   am_drive_flush  am_machine_shutdown: decode a dirty track, so a
 *                   machine shut down mid-write loses nothing.
 *
 * C-DM14, DISCLOSED: node0110 and node01AA say drives also "set their
 * write-protect flip-flops" at reset. THE MODEL HAS NO SUCH INTERNAL
 * INHIBIT - a write the guest arms after RESET is stored - and both
 * sources describe EXTERNAL drives, which is what makes it a convention
 * for DF0 rather than a contradiction.
 *
 * All four return AM_ERROR_INVALID_ARGUMENT for a NULL drive and AM_OK
 * otherwise; none can fail for any other reason (nothing they call is
 * fallible).
 */
am_status_t am_drive_init(am_drive_t *drive);
am_status_t am_drive_reset(am_drive_t *drive);
am_status_t am_drive_dresb(am_drive_t *drive);
am_status_t am_drive_flush(am_drive_t *drive);

/*
 * ONE COLOUR CLOCK (D4.1). Called from enter_one_cck immediately after
 * am_chipset_tick, and only when a drive is attached and that tick
 * returned AM_OK.
 *
 * WHAT HAPPENS, IN ORDER:
 *   1. sample the five pins ONCE (D3.3) and act on their edges: the
 *      motor latch at SEL0*'s falling edge (C-DM11), a step at PB0's
 *      falling edge while SEL0* is low (C-DM3, C-DM13), the side from
 *      PB2. No pulse can be missed: a CIA write is an ESYNC cycle of at
 *      least 5 CCK (ADR-0024 D2), so two edges cannot fall inside one
 *      colour clock;
 *   2. SEL0* going high or the motor going off ENDS a written run,
 *      which decodes it (D5.2);
 *   3. with the motor on, advance the rotation; every 112 CCK a WORD
 *      BOUNDARY falls, and with DF0 selected, the motor on and a
 *      diskette present the boundary synthesises the track if its
 *      identity differs, asks the controller whether it is writing, and
 *      then either STORES the presented word or DELIVERS the word under
 *      the head - never both, because a writing head reads nothing;
 *   4. at word 0 the INDEX pulses (I-DM4: only selected, spinning and
 *      loaded). CIA-B's FLAG edge block has already run this colour
 *      clock, so EXTER is seen ONE CCK LATER - disclosed, not hidden.
 *
 * A DESELECTED, STOPPED OR EMPTY DRIVE DELIVERS NOTHING (I-DM5), so a
 * read armed on one waits. Both emulators dissent - they deliver words
 * and complete a non-sync read - and they dissent DIFFERENTLY from each
 * other in two of the three cases, which is exactly why neither was
 * imported. The interpretation carries a hardware trigger.
 *
 * Params: drive, chipset - both MANDATORY.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (either NULL), or whatever
 *          a chipset boundary entry reported (a NULL or uninitialized
 *          chipset).
 */
am_status_t am_drive_tick(am_drive_t *drive, struct am_chipset *chipset);

/*
 * THE FOUR SENSE LINES AS A VALUE (D3.6), for a SELECTED DF0 - applying
 * SEL0* is the chipset's, not the drive's.
 *
 *   CHNG* low while the change latch is set (Table 8-5);
 *   TK0*  low exactly at cylinder 0 (Table 8-5). C-DK1 RETIRED;
 *   RDY*  low with the motor on AND a diskette present (node0110 pin 1;
 *         spin-up is instant, C-DM5). With the motor OFF the line is
 *         the identification channel the model does not have - C-DK2,
 *         now EXTENDED to cover the with-diskette case too;
 *   WPRO* always high (I-DM2, ADR-0059 D5: the medium is writable).
 *
 * Total: a NULL drive reads $3C, every line undriven.
 */
uint8_t am_drive_sense_bits(const am_drive_t *drive);

/*
 * THE PROFILE'S TRACK LENGTH, set once at the wiring site (Gate 3's
 * amendment to specification §1.3, which records why the ratified entry
 * list could not carry it: am_drive_tick is handed the chipset, and the
 * chipset stores no video standard).
 *
 * Its ONE caller is am_bus_drive_attach, with the clock the bus is
 * already wired to. The two figures live in am_drive.c and nowhere
 * else, which is why this takes a STANDARD and not a word count.
 *
 * Returns AM_ERROR_INVALID_ARGUMENT for a NULL drive or a standard
 * outside the enumeration - never defaulted or clamped, the house rule
 * for an enum argument (ADR-0016 D3/C7).
 */
am_status_t am_drive_set_video_standard(am_drive_t *drive,
                                        am_timing_standard_t standard);

/*
 * THE DRIVE'S HALF OF THE MACHINE'S THREE DISK ENTRIES (D6, D5.4).
 * am_machine_disk_insert / _eject / _writes_quiet forward to these,
 * exactly as am_machine_attach_display_sink forwards to
 * am_bus_display_attach: the machine layer is where a platform reaches
 * the drive, and the drive's fields stay the drive's (Manifest
 * Sec 15.6). They are Gate 3's mechanism for D6's calls, recorded in the
 * specification's Sec 1.3 amendment.
 *
 * INSERT is REFUSED over a present medium (AM_ERROR_INVALID_ARGUMENT):
 * a swap is always eject -> load -> insert, so the outgoing diskette's
 * pending track is decoded before it leaves. It invalidates the track
 * and leaves the change latch SET until a step.
 *
 * EJECT decodes a dirty track into the diskette being removed, sets the
 * change latch and invalidates the track; with no medium it is a no-op
 * returning AM_OK. A write in progress continues in the controller and
 * completes - its words are simply not stored (D4.2).
 *
 * WRITES-QUIET takes the controller's own `pending` (from
 * am_chipset_disk_write_state) rather than reaching for it, so that
 * neither side reads the other's state. quiet = 1 means every decodable
 * guest write is in the medium's bytes. With NO MEDIUM quiet is 1,
 * `*out_generation` is 0 - it carries no meaning of its own there,
 * because the caller owns the ejected medium and reads its counter
 * directly - and `*out_last_write_cck` is the drive's kept stamp.
 *
 * Insert and eject are legal only BETWEEN MACHINE STEPS, including
 * before the first one (ADR-0059 D3). Nothing enforces that: it is a
 * caller contract, like every other input event's.
 */
am_status_t am_drive_insert(am_drive_t *drive, am_disk_medium_t *medium);
am_status_t am_drive_eject(am_drive_t *drive);
am_status_t am_drive_writes_quiet(const am_drive_t *drive, int controller_pending,
                                  int *out_quiet, uint64_t *out_last_write_cck,
                                  uint32_t *out_generation);

#endif /* AMINDS_AM_DRIVE_H */
