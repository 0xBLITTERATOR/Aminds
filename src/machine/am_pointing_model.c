/*
 * am_pointing_model.c - the Virtual controller-port pointing/switch model.
 *
 * R0471 of the Platform Input milestone, against ADR-0034 Amendment A1
 * revision 8 and ADR-0055 Amendment A1 revision 2, both RATIFIED
 * 2026-09-19, and against ADR-0033's ratified port model underneath them.
 *
 * WHAT IS NOT HERE, and why: the CPI conversion (it runs on the RP2040,
 * where the keymap already lives by ADR-0034 D5's placement precedent, so
 * every count arriving here is already an Amiga count); any stored phase
 * (A1.2(10) - the owner is asked, see read_phase below); and any
 * notification of a machine reset (there is nothing to notify, which is
 * the point of asking the owner).
 */
#include "aminds/am_pointing_model.h"
#include "aminds/am_chipset.h"
#include <string.h>

/* --- Asking the owner (A1.2(10), applying ADR-0034 D9.4) ------------------
 *
 * The live phase is the low two bits of joy_cnt, which ARE the pin phase
 * and not a cached copy of it (am_chipset.h:2302-2309, node0038: "Bits 1
 * and 0 of each counter may be read to determine the state of these two
 * clock pins"). They are reached through the ordinary guest register read:
 * it is const, it is CLASS_READ with no side effect, and the phase is
 * already where it needs to be. No new chipset surface is added.
 *
 * JOY0DAT/JOY1DAT carry Y in the high byte and X in the low
 * (am_chipset.c:1184-1195), so axis 0 reads bits 1:0 and axis 1 bits 9:8.
 *
 * THE SELECT IS A TERNARY, NEVER JOY0DAT + port. The two enumerators are
 * adjacent today (124 and 125), so the arithmetic would work and would be
 * magic under Sec 7.2 - a correctness silently dependent on an enum's
 * ordering. am_chipset.c:1191 picks its port with a ternary for the same
 * reason.
 */
static uint8_t read_phase(const am_pointing_model_t *m, uint8_t port, uint8_t axis)
{
    uint16_t word = 0u;
    uint8_t  reg  = (uint8_t)((port == 0u) ? AM_CHIPSET_CUSTOM_JOY0DAT
                                           : AM_CHIPSET_CUSTOM_JOY1DAT);

    if (am_chipset_custom_read(m->chipset, reg, &word) != AM_OK) {
        return 0u;
    }
    return (uint8_t)((axis == 0u) ? (word & 0x03u) : ((word >> 8) & 0x03u));
}

/*
 * The inverse of the model's own forward decode, DERIVED FROM IT rather
 * than restated from the manual. joy_phase (am_chipset.c:1061-1068)
 * computes D1 = NOT quad and D0 = direct XOR quad; inverting:
 *
 *      quad   = !(p >> 1)
 *      direct = (p & 1) ^ quad
 *
 * which is exactly the inverse of decode_expected in test_ports.c:430-433.
 */
static void pins_for_phase(uint8_t p, uint8_t *direct, uint8_t *quad)
{
    *quad   = (uint8_t)((((p >> 1) & 1u) != 0u) ? 0u : 1u);
    *direct = (uint8_t)((p & 1u) ^ *quad);
}

/* --- Motion expansion ----------------------------------------------------- */

static int step_dir(int16_t pending)
{
    if (pending > 0) {
        return 1;
    }
    if (pending < 0) {
        return -1;
    }
    return 0;
}

/*
 * One call advances BOTH axes of one port, because am_chipset_joy_pins
 * takes a port and steps both (am_chipset.c:3639-3700). An axis with no
 * pending motion is re-presented at the phase it already holds, so its
 * decoded delta is 0 and no count is injected - the property B7 measures.
 *
 * Note the argument order: (chipset, port, x, xq, y, yq), yq LAST. An
 * earlier revision of the amendment mis-spelled it, and it is the argument
 * the LEFT direction rests on.
 */
static void expand_motion(am_pointing_model_t *m)
{
    int      budget = AM_PTR_STEPS_PER_FIELD;
    uint8_t  port   = m->ptr_port;
    bool     any    = false;

    while (budget > 0 && (m->pend[0] != 0 || m->pend[1] != 0)) {
        uint8_t target[2];
        uint8_t direct[2];
        uint8_t quad[2];
        uint8_t axis;

        for (axis = 0u; axis < 2u; axis++) {
            uint8_t cur = read_phase(m, port, axis);
            int     d   = step_dir(m->pend[axis]);

            target[axis] = (uint8_t)((cur + (uint8_t)((d < 0) ? 3 : d)) & 0x03u);
            m->pend[axis] = (int16_t)(m->pend[axis] - d);
            pins_for_phase(target[axis], &direct[axis], &quad[axis]);
        }

        (void)am_chipset_joy_pins(m->chipset, port,
                                  direct[0], quad[0], direct[1], quad[1]);
        m->steps++;
        budget--;
        any = true;
    }

    /*
     * THE IDLE RE-PRESENTATION, and it is not optional. A1.2(9) requires
     * the full pin state of BOTH ports on every field tick, "whether or not
     * a packet arrived and whether or not anything changed" - and a still
     * pointing device takes no steps at all, so without this the pointing
     * port would simply not be presented on a quiet field.
     *
     * Re-presenting the phase just read is harmless by construction: the
     * decoded delta is 0, so no count is injected. That is exactly the
     * property A1.3's acceptance item 8 measures for a still mouse, and it
     * is why re-assertion is safe here while it is NOT free for a held
     * switch direction after a reset (one count, at p = 3, bounded, once,
     * and invisible to Table 8-3 - registered rather than engineered away).
     */
    if (!any) {
        uint8_t direct[2];
        uint8_t quad[2];
        uint8_t axis;

        for (axis = 0u; axis < 2u; axis++) {
            pins_for_phase(read_phase(m, port, axis), &direct[axis], &quad[axis]);
        }
        (void)am_chipset_joy_pins(m->chipset, port,
                                  direct[0], quad[0], direct[1], quad[1]);
    }
}

/*
 * The switch port's state is ABSOLUTE, not incremental: the four direction
 * pins are whatever the device last reported. CC-35 governs a diagonal -
 * a press that changes both pins of a pair decomposes into two single-pin
 * steps of net +/-2, never 0, and the low two bits follow the pins always.
 */
#ifdef AM_CORES_USB_PAD2
/* R0578 (TP-5.9): the body is present_switch_on(m, port, word), so that player 2's word is presented on the first port by the SAME inversion; the
 * inversion stays here, once. present_switch(m) is present_switch_on(m, m->sw_port, m->sw). */
static void present_switch_on(am_pointing_model_t *m, uint8_t port, uint8_t word)
{
    uint8_t fwd   = (uint8_t)((word >> 0) & 1u);
    uint8_t back  = (uint8_t)((word >> 1) & 1u);
    uint8_t left  = (uint8_t)((word >> 2) & 1u);
    uint8_t right = (uint8_t)((word >> 3) & 1u);

    /* the wire bit -> pin routing and inversion of present_switch below (A1.2(5); node0183), with the port and the word as arguments */
    (void)am_chipset_joy_pins(m->chipset, port,
                              (uint8_t)(back  ? 0u : 1u),   /* x  = H  */
                              (uint8_t)(right ? 0u : 1u),   /* xq = HQ */
                              (uint8_t)(fwd   ? 0u : 1u),   /* y  = V  */
                              (uint8_t)(left  ? 0u : 1u));  /* yq = VQ */
}

static void present_switch(am_pointing_model_t *m)
{
    present_switch_on(m, m->sw_port, m->sw);
}
#else
static void present_switch(am_pointing_model_t *m)
{
    uint8_t fwd   = (uint8_t)((m->sw >> 0) & 1u);
    uint8_t back  = (uint8_t)((m->sw >> 1) & 1u);
    uint8_t left  = (uint8_t)((m->sw >> 2) & 1u);
    uint8_t right = (uint8_t)((m->sw >> 3) & 1u);

    /*
     * Wire bit -> pin, from A1.2(5)'s routing table: forward is V (the y
     * argument), back is H (x), left is VQ (yq), right is HQ (xq). The
     * wire says 1 = closed; the pin says 0 = closed (node0183, "An open
     * switch reads as '1', a closed switch as '0'"), so each level is the
     * complement of its wire bit. That inversion is here, once, and
     * nowhere else.
     */
    (void)am_chipset_joy_pins(m->chipset, m->sw_port,
                              (uint8_t)(back  ? 0u : 1u),   /* x  = H  */
                              (uint8_t)(right ? 0u : 1u),   /* xq = HQ */
                              (uint8_t)(fwd   ? 0u : 1u),   /* y  = V  */
                              (uint8_t)(left  ? 0u : 1u));  /* yq = VQ */
}
#endif

/*
 * The pot pins, all four in one store, and the D9 coherence the
 * ratification ENFORCED.
 *
 * pot_pin's documented sense is already "0 = pulling low / pressed"
 * (am_chipset.h:2300), so a pressed button is a cleared bit and there is
 * no inversion anywhere. Index convention: i = port*2 + axis, axis 1 = Y
 * (ADR-0033 D1). Pin 9 (POT Y) carries the right mouse button and the
 * joystick's second button; pin 5 (POT X) the middle mouse button.
 *
 * COHERENCE IS PRESENTED UNCONDITIONALLY, ONCE PER FIELD, not only on a
 * change. The amendment states the obligation as "on each pot-pin change"
 * and bounds it at <= 4 calls per field; presenting all four every field
 * costs exactly that bound and buys two things a change-triggered version
 * cannot: it is self-healing after a machine reset (which restores
 * pot_open to 0x0F while a cached "still pressed" would drift - the very
 * failure D9.4 was written for), and it needs no mirror of chipset state
 * inside this model, which is the discipline the whole model is built on.
 */
static void present_pots(am_pointing_model_t *m)
{
    uint8_t levels = 0x0Fu;          /* all four idle-high; CC-32 */
    uint8_t ptr_x  = (uint8_t)(m->ptr_port * 2u + 0u);
    uint8_t ptr_y  = (uint8_t)(m->ptr_port * 2u + 1u);
    uint8_t sw_y   = (uint8_t)(m->sw_port  * 2u + 1u);
    uint8_t i;

    if ((m->btn & 0x02u) != 0u) {                 /* right  -> pin 9 */
        levels = (uint8_t)(levels & ~(uint8_t)(1u << ptr_y));
    }
    if ((m->btn & 0x04u) != 0u) {                 /* middle -> pin 5 */
        levels = (uint8_t)(levels & ~(uint8_t)(1u << ptr_x));
    }
    if ((m->sw & 0x20u) != 0u) {                  /* button 2 -> pin 9 */
        levels = (uint8_t)(levels & ~(uint8_t)(1u << sw_y));
    }
#ifdef AM_CORES_USB_PAD2
    if (m->p2 == AM_PTR_P2_OWNED && (m->sw2 & 0x20u) != 0u) {   /* R0578 (TP-5.6): player 2's button 2 -> the first port's pin 9 (OR-ed with the right button) */
        levels = (uint8_t)(levels & ~(uint8_t)(1u << ptr_y));
    }
#endif

    (void)am_chipset_pot_pins(m->chipset, levels);

    for (i = 0u; i < 4u; i++) {
        if (((levels >> i) & 1u) != 0u) {
            (void)am_chipset_pot_target(m->chipset, i, AM_CHIPSET_POT_OPEN);
        } else {
            /*
             * Crossing count 0 - the convention the ratification adopted
             * (C-PT1). What count a closed switch presents is stated
             * nowhere in the corpus; 0 is coherent with the rest of the
             * model, since pot_open clear plus target 0 reads as "crosses
             * immediately", which is what a pin held low by a switch does.
             */
            (void)am_chipset_pot_target(m->chipset, i, 0u);
        }
    }
}

/*
 * The fire buttons, through the seam ADR-0055 D5 anticipated by name.
 * Active low (node0183, "A 0 here indicates the switch is closed"); PA6 is
 * port 0 and PA7 is port 1 - settled at Gate 0 against five witnesses,
 * after node010C's prose was found to contradict its own Figure E-1.
 */
static void present_fire(am_pointing_model_t *m)
{
    uint8_t value = 0xC0u;           /* both released */

    if ((m->btn & 0x01u) != 0u) {                 /* left mouse button  */
        value = (uint8_t)(value & ~(uint8_t)(1u << (6u + m->ptr_port)));
    }
    if ((m->sw & 0x10u) != 0u) {                  /* joystick button 1  */
        value = (uint8_t)(value & ~(uint8_t)(1u << (6u + m->sw_port)));
    }
#ifdef AM_CORES_USB_PAD2
    if (m->p2 == AM_PTR_P2_OWNED && (m->sw2 & 0x10u) != 0u) {   /* R0578 (TP-5.6): player 2's button 1 -> PA6 + ptr_port (OR-ed with the left button) */
        value = (uint8_t)(value & ~(uint8_t)(1u << (6u + m->ptr_port)));
    }
#endif

    (void)am_chipset_fire_pins(m->chipset, value);
}

/* --- Lifecycle ------------------------------------------------------------ */

void am_pointing_model_init(am_pointing_model_t *m)
{
    if (m == NULL) {
        return;
    }
    memset(m, 0, sizeof(*m));
    m->ptr_port = AM_PTR_PORT;
    m->sw_port  = AM_SW_PORT;
}

void am_pointing_bind(am_pointing_model_t *m, struct am_chipset *chipset,
                      uint8_t ptr_port, uint8_t sw_port)
{
    if (m == NULL || ptr_port > 1u || sw_port > 1u) {
        return;
    }
    m->chipset  = chipset;
    m->ptr_port = ptr_port;
    m->sw_port  = sw_port;
}

/* --- Input ---------------------------------------------------------------- */

static void accumulate(am_pointing_model_t *m, uint8_t axis, int8_t delta)
{
    int32_t next = (int32_t)m->pend[axis] + (int32_t)delta;

    if (next > AM_PTR_PEND_MAX) {
        m->dropped += (uint32_t)(next - AM_PTR_PEND_MAX);
        next = AM_PTR_PEND_MAX;
    } else if (next < -AM_PTR_PEND_MAX) {
        m->dropped += (uint32_t)(-AM_PTR_PEND_MAX - next);
        next = -AM_PTR_PEND_MAX;
    }
    m->pend[axis] = (int16_t)next;
}

bool am_pointing_post(am_pointing_model_t *m, am_pointing_event_t ev)
{
    if (m == NULL || m->chipset == NULL) {
        return false;
    }

    switch (ev.kind) {
    case AM_PTR_EV_DX:
        accumulate(m, 0u, (int8_t)ev.arg);
        return true;
    case AM_PTR_EV_DY:
        accumulate(m, 1u, (int8_t)ev.arg);
        return true;
    case AM_PTR_EV_BTN:
        m->btn = (uint8_t)(ev.arg & 0x07u);       /* bits 3-7 reserved */
        return true;
    case AM_PTR_EV_SW:
#ifdef AM_CORES_USB_PAD2
        if ((ev.arg & AM_PTR_SW_P2) != 0u) {       /* R0578 (TP-5.2): player 2's word; player 1's untouched */
            m->sw2 = (uint8_t)(ev.arg & 0x3Fu);
            return true;
        }
#endif
        m->sw = (uint8_t)(ev.arg & 0x3Fu);        /* bits 6-7 reserved */
        return true;
    case AM_PTR_EV_DEV_STATUS:
#ifdef AM_CORES_USB_PAD2
        /*
         * R0578 (ADR-0034 A3.5, A3.6; TP-5.3, TP-5.4, TP-5.11). THE CLASS is bit 1 then bit 3: pointing (bit 1 clear, bit 3 ignored), player 1's switch
         * (bit 1 set, bit 3 clear: R0471's branch below, unchanged), player 2's switch (bits 1 and 3 set). Player 2's attach makes it the OWNER of the
         * first port, idempotently (an attach while owned clears nothing); its detach owes the release field. `p2` is the one state that gates (A3.6):
         * a port has one presenter. THE MOUSE WINS, KEYED ON ITS ATTACH EDGE: a pointing attach arriving while ptr_present is 0 releases an owned port;
         * a repeat (ptr_present already 1, the 1 Hz floor) changes nothing about p2.
         */
        if ((ev.arg & 0x02u) != 0u && (ev.arg & AM_PTR_DEV_P2) != 0u) {
            if ((ev.arg & 0x01u) != 0u) {
                if (m->p2 != AM_PTR_P2_OWNED) {
                    m->p2  = AM_PTR_P2_OWNED;
                    m->sw2 = 0u;
                }
            } else {
                if (m->p2 == AM_PTR_P2_OWNED) {
                    m->p2 = AM_PTR_P2_RELEASE;
                }
                m->sw2 = 0u;
            }
            return true;
        }
        if ((ev.arg & 0x02u) == 0u && (ev.arg & 0x01u) != 0u && !m->ptr_present && m->p2 == AM_PTR_P2_OWNED) {
            m->p2  = AM_PTR_P2_RELEASE;            /* the mouse's attach EDGE: the first port returns to it after one release field */
            m->sw2 = 0u;
        }
#endif
        /*
         * The attached flag GATES NOTHING (A1.2(13)): the model presents
         * whatever the device reports, exactly as the keyboard bridge's
         * `present` gates nothing. A lost attach therefore costs no input,
         * only the record - which the firmware's once-per-second repeat
         * restores within a second.
         *
         * A DETACH is different and does act: it clears that device's
         * state, so an unplugged mouse cannot strand a held button.
         */
        if ((ev.arg & 0x02u) == 0u) {
            m->ptr_present = ((ev.arg & 0x01u) != 0u);
            if (!m->ptr_present) {
                m->btn     = 0u;
                m->pend[0] = 0;
                m->pend[1] = 0;
            }
        } else {
            m->sw_present = ((ev.arg & 0x01u) != 0u);
            if (!m->sw_present) {
                m->sw = 0u;
            }
        }
        return true;
    default:
        return false;
    }
}

/* --- Presentation --------------------------------------------------------- */

void am_pointing_model_field(am_pointing_model_t *m)
{
    if (m == NULL || m->chipset == NULL) {
        return;
    }

#ifdef AM_CORES_USB_PAD2
    /*
     * R0578 (TP-5.5, TP-5.7): the first port by its owner. OWNED: player 2's word is its only presentation this field; the pointing device's pend is
     * HELD, not stepped. RELEASE: the all-open word ONCE, FIRST, then the pointing device's motion steps from that neutral phase (no jump between the
     * mouse's last phase and the neutral word is ever counted), then the port is the pointing device's again. NONE: R0471's presentation.
     */
    if (m->p2 == AM_PTR_P2_OWNED) {
        present_switch_on(m, m->ptr_port, m->sw2);
    } else {
        if (m->p2 == AM_PTR_P2_RELEASE) {
            present_switch_on(m, m->ptr_port, 0u);
        }
        expand_motion(m);
        m->p2 = AM_PTR_P2_NONE;
    }
#else
    expand_motion(m);
#endif
    present_switch(m);
    present_pots(m);
    present_fire(m);
    m->fields++;
}

/* --- Accessors ------------------------------------------------------------ */

uint32_t am_pointing_fields(const am_pointing_model_t *m)
{
    return (m != NULL) ? m->fields : 0u;
}

uint32_t am_pointing_steps(const am_pointing_model_t *m)
{
    return (m != NULL) ? m->steps : 0u;
}

uint32_t am_pointing_dropped(const am_pointing_model_t *m)
{
    return (m != NULL) ? m->dropped : 0u;
}

/* --- R0521 (ADR-0069 D5): the model's state for the barrier hash ---------- */
static uint64_t ptr_fnv1a64(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    size_t i;
    for (i = 0u; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;   /* the barrier's FNV-1a 64 (am_line_fnv1a64) */
    }
    return h;
}

uint64_t am_pointing_model_hash(const am_pointing_model_t *p, uint64_t h)
{
#define LH(x)  h = ptr_fnv1a64(h, &(x), sizeof (x))
#define LHW(x) do { uint32_t w_ = (uint32_t)(x); h = ptr_fnv1a64(h, &w_, sizeof w_); } while (0)
    if (p == NULL) {
        return h;
    }
    LH(p->ptr_port); LH(p->sw_port); LH(p->pend); LH(p->btn); LH(p->sw);
    LHW(p->ptr_present); LHW(p->sw_present);
    LH(p->fields); LH(p->steps); LH(p->dropped);
#ifdef AM_CORES_USB_PAD2
    if (p->sw2 != 0u || p->p2 != 0u) {            /* R0578 (ADR-0069 A2.1; TP-5.10): folded only off their initial value, so a run with no player 2 hashes as R0577's */
        LH(p->sw2); LH(p->p2);
    }
#endif
#undef LH
#undef LHW
    return h;
}
