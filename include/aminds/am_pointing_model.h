/*
 * am_pointing_model.h - the Virtual controller-port pointing/switch model
 * (R0471; ADR-0034 Amendment A1 revision 8 and ADR-0055 Amendment A1
 * revision 2, both ratified 2026-09-19).
 *
 * THE SIBLING OF am_kbd_model, AND FOR THE SAME REASON. ADR-0034 D2 fixes
 * the invariant "No physical input driver directly changes CIA state": the
 * driver produces ordered events only, and the model is what mutates the
 * machine. The shipped keyboard path honours that literally - no call to
 * any am_cia_* or am_chipset_* seam exists anywhere in src/hal/ - and this
 * model is what lets the mouse and the joystick honour it too, instead of
 * a driver poking the three controller-port seams directly.
 *
 * ONE MODEL OWNS BOTH PORTS AND ALL FOUR POT PINS. Not a design
 * preference: am_chipset_pot_pins writes the whole four-bit register in a
 * single store (am_chipset.c:3627-3637), so two per-port instances would
 * clobber each other on every call.
 *
 * IT HOLDS NO PHASE OF ITS OWN (A1.2(10), applying ADR-0034 D9.4's "ask
 * the owner"). Before presenting a sample it reads the live phase from its
 * owner - the low two bits of each joy_cnt, which ARE the phase
 * (am_chipset.h:2302-2309) - through am_chipset_custom_read on
 * JOY0DAT/JOY1DAT. That is why there is no reset notification, no stored
 * previous phase, and no phase walk: after any machine reset the next
 * field tick reads whatever phase it finds and steps from there. An
 * earlier revision of the amendment invented such a walk; it was withdrawn
 * when its own trigger turned out to be the wrong question.
 */
#ifndef AM_POINTING_MODEL_H
#define AM_POINTING_MODEL_H

#include <stdint.h>
#include <stdbool.h>

struct am_chipset;

/* --- The ordered events the bridge delivers -------------------------------
 *
 * The payload is ALREADY IN AMIGA COUNTS (200 per inch, node0181 and
 * node010A): the CPI conversion runs on the RP2040, where the keymap
 * already lives by ADR-0034 D5's placement precedent. The model accumulates
 * and expands; it never scales.
 */
typedef enum {
    AM_PTR_EV_DX,          /* arg: int8 two's complement, Amiga counts      */
    AM_PTR_EV_DY,          /* arg: int8 two's complement, Amiga counts      */
    AM_PTR_EV_BTN,         /* arg: bit0 left, bit1 right, bit2 middle;
                            *      1 = pressed. Bits 3-7 reserved, ignored. */
    AM_PTR_EV_SW,          /* arg: bit0 fwd, 1 back, 2 left, 3 right,
                            *      4 button1, 5 button2; 1 = closed.
                            *      Bits 6-7 reserved, ignored. R0578: built
                            *      with AM_CORES_USB_PAD2, bit 6 = player 2's
                            *      word (AM_PTR_SW_P2); bit 7 stays reserved. */
    AM_PTR_EV_DEV_STATUS   /* arg: bit0 1 = attached;
                            *      bit1 0 = pointing, 1 = switch device.
                            *      R0578: built with AM_CORES_USB_PAD2, bit 3
                            *      with bit 1 = player 2's switch
                            *      (AM_PTR_DEV_P2); with bit 1 clear bit 3 is
                            *      ignored (the pointing class).            */
} am_pointing_ev_kind_t;

#ifdef AM_CORES_USB_PAD2
/* R0578 (ADR-0034 Amendment A3.1, A3.2, A3.5, RATIFIED 2026-12-03; specs/usb_two_players.txt TP-4.1, TP-4.2, TP-5.1): the two event-arg bits (the same
 * values as the packet contract's AM_PKT_SW_P2 and AM_PKT_DEV_P2, am_packet.h, which this machine header does not include) and the owner of the first port. */
#define AM_PTR_SW_P2      0x40u    /* AM_PTR_EV_SW arg bit 6: player 2's word                    */
#define AM_PTR_DEV_P2     0x08u    /* AM_PTR_EV_DEV_STATUS arg bit 3 (with bit 1): player 2      */
#define AM_PTR_P2_NONE    0u       /* p2: the first port is the pointing device's                */
#define AM_PTR_P2_OWNED   1u       /* p2: player 2 owns the first port (presented as a joystick) */
#define AM_PTR_P2_RELEASE 2u       /* p2: the release field is owed (the all-open word, once)    */
#endif

typedef struct {
    am_pointing_ev_kind_t kind;
    uint8_t               arg;
} am_pointing_event_t;

/* --- The declared port convention -----------------------------------------
 *
 * DECLARED under the authority of the 2026-09-19 ratification, because the
 * amendment deliberately named no constant. The mouse sits on port 0 (left
 * connector J12, JOY0DAT/POT0DAT) and the joystick on port 1 (right, J11).
 *
 * THE GROUND IS A NAMING CORRESPONDENCE, NOT A SOURCED FACT, and saying so
 * is the point: node0180 calls JOY0DAT/JOY1DAT "ports 1 and 2", which makes
 * the mouse's customary "port 1" our port 0. The AHRM nowhere states which
 * port a mouse belongs in, and no ROM Kernel Reference Manual is in the
 * local corpus to settle it - a recorded, dated project condition, not an
 * omission of this release. Owner: Francesco; reversible with one word,
 * because it costs one constant and no design.
 */
#define AM_PTR_PORT  0u    /* pointing device: left,  J12, JOY0DAT */
#define AM_SW_PORT   1u    /* switch device:   right, J11, JOY1DAT */

/* --- The two caps, both derived ------------------------------------------
 *
 * node010A derives the maximum interpretable speed from the guest's own
 * reading model: "(128 Counts * 1 inch/200 Counts) / .017 sec". That .017
 * is NTSC; at this project's PAL field period (AM_KS_FIELD_US = 19967 us)
 * the same arithmetic gives 128/200/0.019967 = 32.05 in/s, i.e. 6,411
 * transitions per second per axis and EXACTLY 128 per axis per field.
 * [R0565 (ADR-0040 A1): 19967 us is the short field's; after Kickstart's
 * VPOSW write the field is 20,031.6 us and the derived speed 31.95 in/s.
 * The cap's meaning is per read, i.e. per field whatever its length, so
 * it stays 128.]
 *
 * So 128 is not a chosen buffer size: above it the guest's own 8-bit
 * counter cannot distinguish the motion between two reads, which is why
 * the same number bounds both the per-field expansion and the carry. A
 * carry deeper than one field represents motion no guest could have
 * interpreted, and an unbounded carry is windup - the defect the sixth
 * blind Gate 2 found in the firmware's residual, in its model-side form.
 * Counts beyond the carry bound are DISCARDED, not queued (R-PT1).
 */
#define AM_PTR_STEPS_PER_FIELD 128
#define AM_PTR_PEND_MAX        128

typedef struct am_pointing_model {
    struct am_chipset *chipset;      /* the binding; NULL until bound      */
    uint8_t  ptr_port;               /* AM_PTR_PORT unless rebound         */
    uint8_t  sw_port;                /* AM_SW_PORT  unless rebound         */

    int16_t  pend[2];                /* pending counts, [0] = X, [1] = Y,
                                      * clamped to +/-AM_PTR_PEND_MAX      */
    uint8_t  btn;                    /* last AM_PTR_EV_BTN arg             */
    uint8_t  sw;                     /* last AM_PTR_EV_SW  arg             */
    bool     ptr_present;            /* a pointing device is attached      */
    bool     sw_present;             /* a switch device is attached        */

    /* Counted, reportable evidence - the lesson of R0470's Gate 4, where
     * three board sittings were spent because the only counters that could
     * have answered were not on the line a Kickstart run prints. */
    uint32_t fields;                 /* presentations performed            */
    uint32_t steps;                  /* phase steps emitted                */
    uint32_t dropped;                /* counts discarded at the carry cap  */
#ifdef AM_CORES_USB_PAD2
    /* R0578 (ADR-0034 A3.5, A3.6; TP-5.1): player 2's last word (6 bits) and the owner of the first port (AM_PTR_P2_*). Zeroed by init's memset. */
    uint8_t  sw2;                    /* last player-2 AM_PTR_EV_SW arg & 0x3F */
    uint8_t  p2;                     /* AM_PTR_P2_NONE / _OWNED / _RELEASE  */
#endif
} am_pointing_model_t;

/* --- Lifecycle -------------------------------------------------------------
 *
 * init THEN bind is normative, for the keyboard's reason: init zeroes the
 * binding by design, so an init after a bind silently unbinds the model.
 */
void am_pointing_model_init(am_pointing_model_t *m);
void am_pointing_bind      (am_pointing_model_t *m, struct am_chipset *chipset,
                            uint8_t ptr_port, uint8_t sw_port);

/* --- Input (from the event boundary) --------------------------------------
 *
 * Returns false if the event was not accepted (unbound model, or an event
 * kind this model does not carry). Motion accumulates; button and switch
 * words replace.
 */
bool am_pointing_post(am_pointing_model_t *m, am_pointing_event_t ev);

/* --- Presentation ----------------------------------------------------------
 *
 * Called ONCE PER FIELD, last in the field hook. It expands pending motion
 * into phase steps, presents the switch port's absolute state, and
 * re-presents every pin of both ports whether or not anything changed -
 * four writes per field, about 200/s, against a seam that costs no bus
 * cycle and no slot (ADR-0033 D6).
 *
 * THE WHOLE CALL IS ATOMIC WITH RESPECT TO THE GUEST, which is what makes
 * the intermediate phases unobservable rather than merely unlikely to be
 * seen: the field hook runs between fields, so no guest instruction
 * interleaves with it.
 */
void am_pointing_model_field(am_pointing_model_t *m);

/* --- Read-only accessors (diagnostics, not the guest contract) ------------- */
uint32_t am_pointing_fields (const am_pointing_model_t *m);
uint32_t am_pointing_steps  (const am_pointing_model_t *m);
uint32_t am_pointing_dropped(const am_pointing_model_t *m);

/* R0521 (ADR-0069 D5): the model's state for the barrier hash - FNV-1a 64
 * continued from `h` over every member BY NAME (never the struct's bytes),
 * bools widened to uint32_t, the host pointer `chipset` excluded. The driver
 * folds the result into am_line_t's model_hash; nothing in the model calls it. */
uint64_t am_pointing_model_hash(const am_pointing_model_t *m, uint64_t h);

#endif /* AM_POINTING_MODEL_H */
