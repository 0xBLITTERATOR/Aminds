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
 * WHAT IT IS, in one sentence: a SCHEDULED participant that samples five
 * CIA-B pins at each discrete event that can move them, turns the
 * medium's bytes into the word under the head every 112 colour clocks,
 * hands that word to the controller, stores the words the controller
 * presents, and decodes them back into the medium when the write ends.
 *
 * R0467 (ADR-0061 Amendment A1, RATIFIED 2026-09-17) CHANGED WHEN IT IS
 * ASKED, AND NOTHING ELSE. It used to be ticked on every colour clock,
 * which cost about 165 executed instructions 3.5 million times a second
 * even with the motor off, and failed D4.6's own pre-declared criterion
 * (RTF-3 read 104 against >= 115). Now it is entered at two kinds of
 * moment it can name in advance: a WORD BOUNDARY it schedules itself
 * (am_drive_word_boundary) and each EVENT that can move a pin
 * (am_drive_pins_event). Every boundary falls at the same colour clock
 * and delivers the same word as before; the mechanism rules, the
 * boundary's work, the sense lines and the 112-CCK period are untouched.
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
#include <stddef.h>   /* R0467: NULL, for the inline scheduled-clock accessor */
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

    /*
     * THE HELD PHASE (R0467, A1.2 item 2), 0..111, read ONLY while the
     * motor is off: the colour clocks from the tick at which the motor
     * next turns on to that tick's first word boundary. 0 means the first
     * boundary falls on the motor-on tick itself.
     *
     * ARMING LEAVES IT UNCHANGED rather than zeroing it (I-3), and it is
     * re-derived at every disarm. That is a DETERMINISM statement, not a
     * tidiness one: two machines driven identically must stay
     * byte-identical (D7.1(e)), so the field's value while armed must be
     * defined, and "unchanged" is what defines it.
     */
    uint8_t  rot_hold;
    /*
     * THE WORD THE NEXT BOUNDARY DELIVERS (R0467) - sharpened from "the
     * word position under the head", neither renamed nor retyped. THE
     * VALUE DELIVERED AT EVERY BOUNDARY IS IDENTICAL to the per-CCK
     * model's; only the instant at which a white-box observer BETWEEN two
     * boundaries sees it change moves, and it moves 111 colour clocks
     * earlier. Disclosed and bounded in A1.5.
     */
    uint16_t word;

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
     * THE COLOUR CLOCK OF THE NEXT WORD BOUNDARY, or UINT64_MAX while the
     * motor is off (R0467, A1.2 item 2).
     *
     * THE DRIVE HAS NO CLOCK OF ITS OWN any more. It is no longer ticked
     * once per colour clock, so a field counting those ticks would be a
     * second, wrong clock; every entry that needs the time is handed it.
     *
     * I-1, ARMED IF AND ONLY IF SPINNING: at every entry and exit of
     * every drive entry, this is UINT64_MAX exactly when `motor` is 0.
     * IT IS ENFORCED, NOT MERELY STATED (Gate 2, condition C3).
     * UINT64_MAX is a sentinel zero-initialisation does not produce, so a
     * drive zero-filled and attached WITHOUT am_drive_init would hold 0
     * here with its motor off, am_bus_drive_attach would then give it a
     * valid `trk_len` so the NOT_INITIALIZED guard stops firing, and the
     * bus's compare would match at master clock 0 - arming a stopped
     * drive silently and for ever, where the per-CCK model failed loudly
     * on every tick. am_drive_word_boundary therefore REFUSES when
     * `motor` is 0, and the bus does not discard that status.
     */
    uint64_t next_boundary_cck;
    /*
     * R0521 (ADR-0069 D4, ratified 2026-10-03; ADR-0061 D3.1/D3.2/D6 as
     * amended) - THE INSERTED MEDIUM'S IDENTITY: a 64-bit FNV-1a over its
     * 901,120 bytes, computed by am_drive_insert; zeroed by am_drive_eject;
     * 0 at am_drive_init; KEPT by am_drive_reset (am_machine_reset) and
     * am_drive_dresb (the RESET instruction) - a reset ejects nothing.
     * Appended at the struct's end, inside the cyl-to-end range the drive
     * comparisons compare (ADR-0061 D7.1(e)). The barrier hashes it with the
     * presence bit (medium != NULL), so no value is reserved as a marker; the
     * medium's later changes reach the hash through the decoded-write stream.
     * A driver reads it through am_machine_medium_id (am_machine.h).
     */
    uint64_t medium_id;
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D4.2, D6.3; RATIFIED by Francesco 2026-11-24, "a: sì,
     * ratifico (Recommended)"; spec 4.1) - THE UNIT'S IDENTITY, not state, like
     * trk_len: which CIA-B select line is this drive's (PB3 SEL0* $08 for DF0,
     * PB4-PB6 SEL1*-SEL3* $10/$20/$40 for DF1-DF3), whether it is an external
     * drive (it answers the Amiga-standard identification, D4.3), and its unit
     * number 0..3 (what it passes to the unit taps). Set by am_drive_init /
     * am_drive_init_unit; kept by am_drive_reset and am_drive_dresb. Appended
     * at the struct's end, inside the cyl-to-end range the drive comparisons
     * compare (ADR-0061 D7.1(e)) [DECIDE-G3 4.1: the position]. Hashed for
     * an attached external unit (ADR-0091 D7.2).
     */
    uint8_t  sel_pin;
    uint8_t  external;
    uint8_t  unit;
#endif
} am_drive_t;

/* R0517 (ADR-0063 D2 (e)): the medium's write tap - called once per sector the
 * drive writes back into the medium, with the medium offset and the 512 bytes
 * as written. Process-wide, like am_memory's. NULL removes it. */
void am_drive_set_write_tap(void (*tap)(void *ctx, uint32_t medium_offset, const uint8_t *bytes, uint32_t len), void *ctx);
/* R0521 (ADR-0069 D3): the TRACK-WRITE tap - called at the guest's write site
 * into trk[] only (one call per stored word: its index and value), never by
 * the synthesis, the memset or the clock fixup, which are functions of hashed
 * state. Process-wide, like the medium write tap; NULL removes it. */
void am_drive_set_track_tap(void (*tap)(void *ctx, uint16_t word, uint16_t value), void *ctx);
#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0091 D6.3; spec 9.2): the two taps with the drive's unit. When a
 * unit tap is set it receives EVERY drive's events, with the drive's `unit`;
 * the unit-less taps above keep receiving DF0's events only (bench users).
 * Process-wide, like the taps above; NULL removes it. */
void am_drive_set_write_tap_unit(void (*tap)(void *ctx, unsigned unit, uint32_t medium_offset, const uint8_t *bytes, uint32_t len), void *ctx);
void am_drive_set_track_tap_unit(void (*tap)(void *ctx, unsigned unit, uint16_t word, uint16_t value), void *ctx);
#endif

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
 *                   word, the PHASE and the stamp are KEPT: a reset does
 *                   not move a head or eject a diskette. A dirty track is
 *                   decoded first. IT TAKES THE COLOUR CLOCK (R0467):
 *                   D3.2's "the rotation is kept" is "the phase is kept"
 *                   under the scheduled boundary, and capturing the phase
 *                   means evaluating next_boundary_cck - (now + 1), which
 *                   needs `now`. The entry has no other way to get it -
 *                   the drive no longer has a clock, and this entry is
 *                   handed neither the chipset nor the bus (A1.2 item 7).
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
#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D4.2; spec 3.2, 4.1): am_drive_init, then the unit's
 * identity: unit 0 is DF0 (sel_pin $08, external 0, exactly am_drive_init);
 * unit u = 1..3 is DF(u), sel_pin = $08 << u ($10/$20/$40), external 1, and
 * its stored pins at their reset level, $87 | sel_pin. AM_ERROR_INVALID_ARGUMENT
 * for a NULL drive or a unit above 3.
 */
am_status_t am_drive_init_unit(am_drive_t *drive, unsigned unit);
#endif
am_status_t am_drive_reset(am_drive_t *drive);
am_status_t am_drive_dresb(am_drive_t *drive, uint64_t now);
am_status_t am_drive_flush(am_drive_t *drive);

/*
 * THE SCHEDULED WORD BOUNDARY (D4.1 as A1.2 item 5 replaces it). Called
 * from enter_one_cck at exactly the point the per-CCK tick was called -
 * immediately after am_chipset_tick, only on a successful tick - and
 * ONLY when the master clock equals am_drive_next_boundary_cck below.
 *
 * WHAT HAPPENS, IN ORDER:
 *   1. the guards. A NULL drive or chipset, a never-initialized
 *      `trk_len`, a motor that is OFF (I-1, condition C3) and a `now`
 *      that is not the scheduled clock are each refused rather than
 *      assumed: the contract is checkable, so it is checked (§7.2);
 *   2. WITH DF0 SELECTED AND A DISKETTE PRESENT (I-DM5 gates the WORK
 *      and nothing else), the boundary's own work, UNCHANGED in every
 *      respect: synthesise the track if its identity differs (D2.2), ask
 *      the controller whether it is writing, then either STORE the
 *      presented word or DELIVER the word under the head - never both,
 *      because a writing head reads nothing - and pulse the INDEX at
 *      word 0 (I-DM4). CIA-B's PORTS/EXTER block has already run this
 *      colour clock, so EXTER is seen ONE CCK LATER - disclosed;
 *   3. `word` advances, AFTER the work: the store, the read and the
 *      index all refer to the word THIS boundary delivers;
 *   4. the schedule advances by AM_DRIVE_WORD_CCK.
 *
 * STEPS 3 AND 4 HAPPEN WHENEVER THE MOTOR IS ON - selected or not,
 * loaded or not. The disk keeps turning while the drive is deselected:
 * Table 8-5's "The drive will 'remember' the state of its motor when it
 * is not selected".
 *
 * WHERE SEL0* COMES FROM, AND WHY IT IS NOT RE-READ (CONV-DT1). The
 * boundary takes SEL0* from `prev_pins`, not from a fresh
 * am_chipset_disk_drive_pins call. That is EXACT, not a shortcut: by the
 * closure argument, no path can move PB0-PB3 without raising an event,
 * so between two events `prev_pins` IS the live level of those four
 * pins. THE LICENCE IS PB0-PB3 ONLY - PB7 can move with no event through
 * the PBON paths, so PB7 is never taken from `prev_pins`. This entry
 * reads no PB7 at all.
 *
 * A DESELECTED, STOPPED OR EMPTY DRIVE DELIVERS NOTHING (I-DM5), so a
 * read armed on one waits. Both emulators dissent - they deliver words
 * and complete a non-sync read - and they dissent DIFFERENTLY from each
 * other in two of the three cases, which is exactly why neither was
 * imported. The interpretation carries a hardware trigger.
 *
 * Params: drive, chipset - both MANDATORY; now - the master clock, which
 *         must equal the scheduled boundary.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (either NULL, or `now` not
 *          the scheduled clock), AM_ERROR_NOT_INITIALIZED (never
 *          initialized, or the motor is off), or whatever a chipset
 *          boundary entry reported.
 */
am_status_t am_drive_word_boundary(am_drive_t *drive, struct am_chipset *chipset,
                                   uint64_t now);
#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D4.6, D5.2; spec 4.4) - THE BOUNDARY WITH THE BUS'S TWO
 * DECISIONS. `deliver` 0: the boundary does everything but its two
 * deliveries, the read word (am_chipset_disk_input) and the index
 * (am_chipset_disk_index) - the two-selected convention, decided in the bus
 * (D5). `live_sel` -1: the work gate takes the drive's own select from
 * `prev_pins` (CONV-DT1, as amended: PB0-PB5); 0 or 1: the bus read the
 * select LIVE (DF3's SEL3*, which timer A can move with no event: D4.6) and
 * passes 1 for selected, 0 for deselected - and with 0 the drive ends its
 * written run FIRST, so a deselect inside a write never leaves a gap inside
 * one run. The guards and the schedule are am_drive_word_boundary's.
 * am_drive_word_boundary(d, c, now) is exactly this with deliver 1 and
 * live_sel -1. The drive calls no am_bus_* function.
 */
am_status_t am_drive_word_boundary_ex(am_drive_t *drive, struct am_chipset *chipset,
                                      uint64_t now, int deliver, int live_sel);
#endif

/*
 * THE PINS EVENT (D3.3 as A1.2 item 4 replaces it). Called at each
 * discrete event that can move CIA-B's port B, with `now` the colour
 * clock the event lands on - a CIA-B PRB write and a CIA-B DDRB write
 * (hook site A, in am_memory.c's timed_byte_write, after a SUCCESSFUL
 * write), and the CIA reset at the RESET instruction (hook site B, in
 * am_machine.c's RESET clause, after am_drive_dresb).
 *
 * SITE B IS NOT OPTIONAL: the CIA reset moves all five pins to their
 * pull-ups with NO PRB or DDRB write (node0153, "The port pins are set
 * as inputs and port registers to zero (although a read of the ports
 * will return all highs because of passive pull-ups)"), so a memory-side
 * hook alone would miss it, and a RESET taken while DF0 is selected
 * would leave `prev_pins` saying "selected" until the guest's next PRB
 * write - making D5.2's run end on SEL0* rising fire late.
 *
 * It applies D3.4's rules in the same order as the per-CCK tick did, on
 * the levels RESULTING FROM the event, so C-DM11 and C-DM13 come out
 * unchanged: SEL0* and PB7 (or PB0) moving in one write latch the motor
 * (or step) on the value AFTER the write. PB7 is read LIVE here, at the
 * SEL0*-falling latch and nowhere else.
 *
 * It calls no fallible chipset entry, so it can return only AM_OK,
 * AM_ERROR_INVALID_ARGUMENT or AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_drive_pins_event(am_drive_t *drive, struct am_chipset *chipset,
                                uint64_t now);

/*
 * THE SCHEDULED CLOCK, for the bus's hot compare (A1.2 item 6).
 *
 * It is `static inline` DELIBERATELY: enter_one_cck runs this on every
 * colour clock, so the compare must cost one load and one compare and no
 * call - which is the whole saving this release exists for - while
 * am_bus.c still reads the drive through a NAMED ENTRY rather than
 * reaching into am_drive_t for a field.
 *
 * A NULL DRIVE ANSWERS UINT64_MAX, so it can never match a real colour
 * clock and the bench posture needs no second test.
 */
static inline uint64_t am_drive_next_boundary_cck(const am_drive_t *drive)
{
    return (drive == NULL) ? UINT64_MAX : drive->next_boundary_cck;
}
#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D4.4, D5.2; spec 7.1, [DECIDE-G3]: the accessors, static
 * inline, so am_bus.c reads no new drive field directly). The drive's own
 * select bit in CIA-B PRB's positions ($08..$40), and whether the drive is
 * SERVING - selected, motor latch on, a diskette in: the state in which it
 * delivers words. `live_sel` is the boundary's: -1 takes the select from
 * `prev_pins`, 0/1 is the bus's live read (DF3). A NULL drive is neither.
 */
static inline uint8_t am_drive_select_bit(const am_drive_t *drive)
{
    return (drive == NULL) ? (uint8_t)0u : drive->sel_pin;
}
static inline int am_drive_serving(const am_drive_t *drive, int live_sel)
{
    int sel;

    if (drive == NULL) {
        return 0;
    }
    sel = (live_sel < 0) ? ((drive->prev_pins & drive->sel_pin) == 0u) : (live_sel != 0);
    return sel && drive->motor != 0u && drive->medium != NULL;
}
#endif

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
 *
 * R0570 (ADR-0091 D4.3; spec 4.3), AM_EXT_DRIVES: an EXTERNAL drive pulls
 * RDY* LOW while its motor latch is OFF - the Amiga-standard identification,
 * $FFFF FFFF after node0111's inversion, constant over node01AB's 32
 * iterations, so no shift register is needed for it [INF] - and with the
 * motor on answers as DF0 (low iff a diskette is in). DF0 keeps C-DK2.
 */
uint8_t am_drive_sense_bits(const am_drive_t *drive);

/*
 * THE PROFILE'S TRACK LENGTH, set once at the wiring site (Gate 3's
 * amendment to specification §1.3, which records why the ratified entry
 * list could not carry it: the drive's boundary entry is handed the
 * chipset, and the chipset stores no video standard).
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
 * R0521 (ADR-0069 D4): INSERT computes `medium_id` (FNV-1a 64 over the
 * medium's bytes) when it accepts the medium, and leaves it alone when it
 * refuses; EJECT of a present medium zeroes it.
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
#ifdef AM_EXT_DRIVES
/*
 * R0572 (ADR-0091 Amendment A1.1, RATIFIED by Francesco 2026-11-25; spec 6.2) - THE LIGHT'S READ: the motor latch and the kept write stamp, as
 * am_drive_writes_quiet reads them (one accessor, so a driver never reads the struct). Writes nothing; NULL arguments are INVALID_ARGUMENT.
 */
am_status_t am_drive_light(const am_drive_t *drive, uint8_t *out_motor, uint64_t *out_last_write_cck);
#endif

#endif /* AMINDS_AM_DRIVE_H */
