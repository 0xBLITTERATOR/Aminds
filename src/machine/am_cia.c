/*
 * am_cia.c - the 8520 CIA model (ADR-0022, R0406).
 *
 * Every behavioural rule below carries its source: an AHRM Appendix F
 * node (R0404's record plus the five leaves fetched at R0405's Gate 2,
 * nodes 014F-0153), or a numbered convention from ADR-0022 rev 2.
 * Where Appendix F says nothing, the behaviour is modelled as ABSENT
 * under the stated partiality rule CC-5 - Manifest Sec 6.4 - and each
 * such absence is stated where a reader would look for it.
 */
#include "aminds/am_cia.h"
#include <stddef.h>
#include <string.h>

am_status_t am_cia_init(am_cia_t *cia)
{
    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(cia, 0, sizeof(*cia));
    /*
     * Reset state is node0153, TRANSCRIBED (rev 1's convention CC-4
     * claimed this was undocumented and was wrong - Gate 2 finding
     * F-1): "A low on the RES pin resets all internal registers. The
     * port pins are set as inputs and port registers to zero (although
     * a read of the ports will return all highs because of passive
     * pull-ups). The timer control registers are set to zero and the
     * timer latches to all ones. All other registers are reset to
     * zero." Plus node0136: the toggle output is "set low by RES"
     * (pb_toggle = 0 via the memset). TOD running at reset is an
     * INFERENCE from node013C (stopping is a consequence of a time
     * write; none has occurred), not a convention.
     * DDRA=0 has the one load-bearing consequence ADR-0022 D6 designs
     * for: port A bit 0 (OVL on CIA-A) reads 1, overlay asserted.
     */
    cia->ta.latch = 0xFFFFu;
    cia->tb.latch = 0xFFFFu;
    cia->tod_running = 1u;
    cia->port_a_input = 0xFFu;
    cia->port_b_input = 0xFFu;
    /*
     * R0419: SP and CNT are open drain (node0141), so an undriven line
     * sits high. Nothing in node0153's reset list contradicts this -
     * it resets REGISTERS, and these two fields are pin levels, the
     * same category as port_a_input above. sdr_shift/sdr_bits are
     * zeroed by the memset: node0153's "All other registers are reset
     * to zero" covers the shift register.
     */
    cia->sp_ext = 1u;
    cia->cnt_ext = 1u;
    cia->initialized = 1;
    return AM_OK;
}

am_status_t am_cia_reset(am_cia_t *cia)
{
    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    cia->initialized = 0;
    return am_cia_init(cia);
}

/* ------------------------------------------------------------------ */
/* ICR plumbing                                                        */
/* ------------------------------------------------------------------ */

/*
 * node0142: "Any interrupt will set the corresponding bit in the DATA
 * register. Any interrupt that is enabled by a 1-bit in that position
 * in the MASK will set the IR bit (MSB) of the DATA register and
 * bring the IRQ pin low."
 */
static void icr_raise(am_cia_t *cia, uint8_t source_bit)
{
    cia->icr_data = (uint8_t)(cia->icr_data | (source_bit & AM_CIA_ICR_SOURCE_MASK));
    if ((cia->icr_data & cia->icr_mask & AM_CIA_ICR_SOURCE_MASK) != 0u) {
        cia->irq_line = 1u;
    }
}

/* ------------------------------------------------------------------ */
/* Timers                                                              */
/* ------------------------------------------------------------------ */

/*
 * One decrement step for one timer. `is_b` selects the control
 * register and the ICR bit. Underflow (node0133/0139): sets the ICR
 * bit, reloads counter := latch ("The timer latch is loaded into the
 * timer on any timer underflow"), stops the timer in one-shot mode
 * (RUNMODE=1), and drives the PB output modes (node0147: OUTMODE
 * 0=pulse, 1=toggle). Returns 1 on underflow so Timer B's
 * TA-underflow input mode (node0139: "Timer B can count ... timer A
 * underflow pulses") can chain.
 */
static int timer_step(am_cia_t *cia, am_cia_timer_t *t, int is_b)
{
    uint8_t cr = is_b ? cia->crb : cia->cra;

    if (t->counter != 0u) {
        t->counter--;
        return 0;
    }
    /* counter at zero: this step is the underflow */
    icr_raise(cia, is_b ? AM_CIA_ICR_TB : AM_CIA_ICR_TA);
    t->counter = t->latch;
    t->pb_toggle = (uint8_t)(t->pb_toggle ^ 1u);
    t->pb_pulse = 1u;   /* high for the one E period after underflow */
    if ((cr & AM_CIA_CR_RUNMODE) != 0u) {
        /* one-shot: START "is automatically reset (= 0) when underflow
         * occurs during one-shot mode" (node0146/0148) - a
         * register-visible observable, not just an internal stop */
        if (is_b) {
            cia->crb = (uint8_t)(cia->crb & ~AM_CIA_CR_START);
        } else {
            cia->cra = (uint8_t)(cia->cra & ~AM_CIA_CR_START);
        }
    }
    return 1;
}

am_status_t am_cia_e_tick(am_cia_t *cia)
{
    int ta_underflowed = 0;

    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* Pulse outputs last exactly one E period (node0147's "pulse"):
     * clear them at the start of the next period. */
    cia->ta.pb_pulse = 0u;
    cia->tb.pb_pulse = 0u;

    /*
     * Timer A counts E when START set and INMODE=0 (node0146: "0 =
     * Timer A counts 02 pulses"). INMODE=1 counts CNT edges.
     *
     * R0419 CHANGED WHAT THIS PARAGRAPH MEANS, and says so rather
     * than leaving the old wording to rot. Before R0419 this read
     * "no CNT driver exists this milestone ... no edge ever arrives,
     * the timer holds" - true by ABSENCE. R0419 adds a CNT driver
     * (am_cia_serial_input, the keyboard's shift clock), so edges DO
     * now arrive, and Timer A still holds: the model deliberately
     * does NOT route them into the timer. That is a documented
     * divergence (ADR-0034's accuracy classification: a CIA timer
     * programmed to count keyboard CNT edges is a known unmodelled
     * corner), not an absence, and it is rowed in the state file with
     * an owner and a trigger. A guest that sets INMODE=1 on CIA-A
     * while the keyboard clocks will observe a timer that should
     * count and does not.
     *
     * CNT idles high - and this is now TRANSCRIBED, not inferred.
     * The previous wording said "no node states a CNT pull-up
     * directly"; node0172 does, for these exact lines: "Both signals
     * are open-collector; there are pullup resistors in both the
     * keyboard (inside the keyboard microprocessor) and the
     * computer." (R0419 Gate 2, F-1.)
     * The intra-chip SDR-output->CNT loop (node0140) is
     * documented-but-deferred (ADR-0022 D5's list).
     * [R0565 (ADR-0022 Amendment A2): output-mode SHIFTING is now
     * modelled, just below - 16 Timer A underflows to SP. CNT as an
     * OUTPUT is not, and stays on the deferral list.]
     */
    if ((cia->cra & AM_CIA_CR_START) != 0u
            && (cia->cra & AM_CIA_CRA_INMODE) == 0u) {
        ta_underflowed = timer_step(cia, &cia->ta, 0);
    }

    /*
     * R0565 (ADR-0022 Amendment A2, RATIFIED 2026-11-22) - THE OUTPUT
     * MODE'S COUNT. Each Timer A underflow of a running transmission
     * counts one; at the 16th SP is raised through icr_raise (so DATA,
     * IR and /IRQ follow the mask as for every source, node0142), and a
     * pending byte starts the next 16 (node0140: "If the serial data
     * register was reloaded with new information prior to this
     * interrupt, the new data will automatically be loaded into the
     * shift register and transmission will continue").
     * `ta_underflowed` is set only when Timer A runs (START, INMODE 0):
     * a stopped timer holds the count and a one-shot timer advances it
     * once per restart (CC-43). NO SPMODE TEST HERE, deliberately: a
     * transmission starts only from an SDR write with SPMODE = 1 (CC-45)
     * and is abandoned on SPMODE 1 -> 0 (CC-44), so sdr_out_left != 0
     * implies SPMODE = 1 (the spec's invariant, asserted by T-B10).
     */
    if (ta_underflowed && cia->sdr_out_left != 0u) {
        cia->sdr_out_left--;
        if (cia->sdr_out_left == 0u) {
            icr_raise(cia, AM_CIA_ICR_SP);
            if (cia->sdr_out_pending != 0u) {
                cia->sdr_out_pending = 0u;
                cia->sdr_out_left = AM_CIA_SDR_OUT_UNDERFLOWS;
            }
        }
    }

    /*
     * Timer B (node0148): INMODE 00=E, 01=CNT edges, 10=Timer A
     * underflows, 11="Timer A underflow pulses WHILE CNT pin is held
     * high". Mode 01 cannot fire (no CNT driver, no edges). Mode 11
     * is a LEVEL gate, and CNT idles high (inference from node0141:
     * open drain implies a pulled-up bus), so mode 11 fires exactly
     * as mode 10 until a CNT driver exists (Gate 2 re-attempt
     * condition 2). Modes 10/11 chain on THIS tick's A underflow.
     */
    if ((cia->crb & AM_CIA_CR_START) != 0u) {
        uint8_t inmode = (uint8_t)(cia->crb & AM_CIA_CRB_INMODE_MASK);
        if (inmode == AM_CIA_CRB_INMODE_E) {
            (void)timer_step(cia, &cia->tb, 1);
        } else if ((inmode == AM_CIA_CRB_INMODE_TA
                        || inmode == AM_CIA_CRB_INMODE_CNT_TA)
                   && ta_underflowed) {
            (void)timer_step(cia, &cia->tb, 1);
        }
    }
    return AM_OK;
}

/*
 * R0561 (ADR-0022 Amendment A1 D3, RATIFIED 2026-11-15) - n E TICKS AT ONCE.
 *
 * LEMMA L1, the whole argument: am_cia_e_tick above does three things -
 * clears both pb_pulse; steps Timer A when START and INMODE = 0; steps Timer
 * B when START and INMODE = 00, or on THIS tick's Timer A underflow when
 * INMODE = 10/11 - and timer_step does nothing but decrement a non-zero
 * counter. So a run of ticks on which no running E timer reaches 0 (the
 * first underflow of a running E timer is at tick counter + 1; a chained
 * Timer B moves only on Timer A's underflow, then absent too) is exactly one
 * subtraction per running E counter plus clearing both pulses; every other
 * tick IS am_cia_e_tick, called here, the unchanged reference code and still
 * the only code that executes an underflow. The subtraction cannot wrap: it
 * is taken only when counter + 1 > (the ticks subtracted).
 *   [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A2, R0565,
 *   A2.5): am_cia_e_tick now does a fourth thing - on a Timer A underflow
 *   while a transmission runs, it counts the output mode's sdr_out_left
 *   down and at 0 raises SP (and reloads a pending byte). That happens only
 *   on an underflow tick, which this function runs as am_cia_e_tick itself,
 *   in order; a pure run holds no underflow, so the lemma is unchanged. What
 *   the output mode changes is the horizon (am_cia_horizon below).]
 *
 * THE STATUS OF am_cia_e_tick IS DISCARDED for the reason am_chipset_tick
 * discards it: it fails only on a NULL or uninitialised chip, and that case
 * returns before the loop, unchanged, as am_cia_e_tick leaves it.
 */
void am_cia_advance(am_cia_t *cia, uint32_t n)
{
    if (cia == NULL || !cia->initialized) {
        return;
    }
    while (n > 0u) {
        /* the two run conditions, spelled as am_cia_e_tick spells them (written out here rather than in a helper: the
         * functions that may name a timer's control bits are a counted set, tests/check_cia_lazy_structure.sh (a)) */
        int ar = (cia->cra & AM_CIA_CR_START) != 0u && (cia->cra & AM_CIA_CRA_INMODE) == 0u;
        int br = (cia->crb & AM_CIA_CR_START) != 0u && (cia->crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_E;
        uint32_t ua = ar ? (uint32_t)cia->ta.counter + 1u : UINT32_MAX;
        uint32_t ub = br ? (uint32_t)cia->tb.counter + 1u : UINT32_MAX;
        uint32_t t = (ua < ub) ? ua : ub;     /* the tick of the first underflow */

        if (t > n) {
            /* a pure run: n subtractions, and the pulses a tick clears */
            if (ar) {
                cia->ta.counter = (uint16_t)(cia->ta.counter - n);
            }
            if (br) {
                cia->tb.counter = (uint16_t)(cia->tb.counter - n);
            }
            cia->ta.pb_pulse = 0u;
            cia->tb.pb_pulse = 0u;
            return;
        }
        /* the t - 1 pure ticks before it, then the underflow tick itself */
        if (ar) {
            cia->ta.counter = (uint16_t)(cia->ta.counter - (t - 1u));
        }
        if (br) {
            cia->tb.counter = (uint16_t)(cia->tb.counter - (t - 1u));
        }
        (void)am_cia_e_tick(cia);
        n -= t;
    }
}

/*
 * R0561 (ADR-0022 Amendment A1 D3) - THE HORIZON: the first tick on which an
 * ENABLED source underflows or an enabled chained Timer B is fed. Only such
 * a tick can move irq_line at its colour clock (node0142: a source raises
 * the IR bit and /IRQ only through its MASK bit); the underflow of a
 * disabled source sets its DATA bit and nothing a reader can see before the
 * chipset pays (A1 D1, findings 5.3). Pure; reads no clock.
 *
 * [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A2, R0565,
 * A2.5's dependency sentence: "re-check L1's text ... against am_cia_e_tick's
 * new output-mode block"; releases/R0561_Lazy_CIA/docs/rebase_record.txt).
 * L1 still holds: an underflow tick is am_cia_e_tick, so the output mode's
 * count runs in order inside am_cia_advance. But "only such a tick can move
 * irq_line" no longer does: since R0565 a Timer A underflow while a
 * transmission runs (sdr_out_left != 0) counts one, and the 16th raises SP
 * through icr_raise, which moves irq_line when SP is enabled - whether or not
 * Timer A's own mask bit is set. So Timer A's next underflow is also a
 * horizon tick while a transmission runs with SP enabled. sdr_out_left does
 * not move before that underflow (it moves only on one), so counter + 1 is
 * the exact tick, as for the other two conditions.]
 */
uint32_t am_cia_horizon(const am_cia_t *cia)
{
    uint32_t best = UINT32_MAX;
    int b_chained_enabled;
    int sp_enabled_transmission;

    if (cia == NULL || !cia->initialized) {
        return UINT32_MAX;
    }
    b_chained_enabled = (cia->crb & AM_CIA_CR_START) != 0u
        && ((cia->crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_TA
            || (cia->crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_CNT_TA)
        && (cia->icr_mask & AM_CIA_ICR_TB) != 0u;
    sp_enabled_transmission = cia->sdr_out_left != 0u && (cia->icr_mask & AM_CIA_ICR_SP) != 0u;   /* R0565's output mode (A2.2) */
    if ((cia->cra & AM_CIA_CR_START) != 0u && (cia->cra & AM_CIA_CRA_INMODE) == 0u
            && ((cia->icr_mask & AM_CIA_ICR_TA) != 0u || b_chained_enabled || sp_enabled_transmission)) {
        best = (uint32_t)cia->ta.counter + 1u;
    }
    if ((cia->crb & AM_CIA_CR_START) != 0u && (cia->crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_E
            && (cia->icr_mask & AM_CIA_ICR_TB) != 0u) {
        uint32_t tb = (uint32_t)cia->tb.counter + 1u;
        if (tb < best) {
            best = tb;
        }
    }
    return best;
}

/* ------------------------------------------------------------------ */
/* TOD                                                                 */
/* ------------------------------------------------------------------ */

am_status_t am_cia_tod_tick(am_cia_t *cia)
{
    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!cia->tod_running) {
        /* node013C: stopped by a time write until the LSB write */
        return AM_OK;
    }
    cia->tod = (cia->tod + 1u) & 0x00FFFFFFu;
    /*
     * "A programmable alarm is provided for generating an interrupt at
     * a desired time" (node013C). Compared after the increment, so an
     * alarm equal to the value just reached fires on reaching it.
     */
    if (cia->tod == (cia->alarm & 0x00FFFFFFu)) {
        icr_raise(cia, AM_CIA_ICR_ALARM);
    }
    return AM_OK;
}

/* ------------------------------------------------------------------ */
/* Ports                                                               */
/* ------------------------------------------------------------------ */

/*
 * node0131: "When you READ a PR register, you read the actual current
 * state of the I/O pins ... regardless of whether you have set them to
 * be inputs or outputs." An output pin's state is its driven latch; an
 * input pin's is the wired input level (idle-high pull-ups, node0131/
 * node0153). PB6/PB7 are overridden by their timer's output when PBON
 * is set - and the DDR interaction IS documented (node0135): "This
 * function overrides the DDRB control bit and forces the appropriate
 * PB line to become an output." The override is transcription, not
 * convention.
 */
static uint8_t port_read(uint8_t latch, uint8_t ddr, uint8_t input)
{
    return (uint8_t)((latch & ddr) | (input & (uint8_t)~ddr));
}

static uint8_t prb_read(const am_cia_t *cia)
{
    uint8_t v = port_read(cia->prb, cia->ddrb, cia->port_b_input);

    if ((cia->cra & AM_CIA_CR_PBON) != 0u) {
        uint8_t out = ((cia->cra & AM_CIA_CR_OUTMODE) != 0u)
                          ? cia->ta.pb_toggle : cia->ta.pb_pulse;
        v = (uint8_t)((v & ~0x40u) | (out ? 0x40u : 0x00u));
    }
    if ((cia->crb & AM_CIA_CR_PBON) != 0u) {
        uint8_t out = ((cia->crb & AM_CIA_CR_OUTMODE) != 0u)
                          ? cia->tb.pb_toggle : cia->tb.pb_pulse;
        v = (uint8_t)((v & ~0x80u) | (out ? 0x80u : 0x00u));
    }
    return v;
}

/*
 * R0419 - the CIA-A serial receiver (ADR-0034; F-KB2, F-KB3, F-KB4).
 *
 * node013F, the whole mechanism verbatim: "In input mode, data on the
 * SP pin is shifted into the shift register on the rising edge of the
 * signal applied to the CNT pin. After eight CNT pulses, the data in
 * the shift register is dumped into the serial data register and an
 * interrupt is generated."
 *
 * MSB FIRST. node0140: "SDR data is shifted out MSB first. Serial
 * input data should appear in this same format." So the first bit
 * received ends up in bit 7 - which is what makes the keyboard's
 * transmitted order 6-5-4-3-2-1-0-7 (node0173) land in SDR as a
 * rotate-left-by-one of the key code. This function knows nothing
 * about that encoding; it only shifts, and the encoding is the
 * keyboard's business (R-b) and the oracle's knob.
 */
static void serial_shift_bit(am_cia_t *cia)
{
    uint8_t bit;

    /*
     * The pin, after the open-drain wired AND (node0141): this chip
     * pulling SP low wins over any external high.
     *
     * The sp_drive_low term is UNREACHABLE TODAY and is kept
     * deliberately, in the ADR-0033 D3 idiom that names an
     * invariant so a later writer cannot break it silently: this
     * function runs only while SPMODE selects input, and
     * sp_drive_low is set only while SPMODE selects output, so the
     * two are mutually exclusive by construction. Written out
     * because the day a second writer of sp_drive_low appears - the
     * bidirectional master/slave bus of node0141, say - the pin
     * composition must already be the wired AND and not a bare
     * sp_ext. (R0419 Gate 2, F-8: mutation-confirmed unreachable.)
     */
    bit = (uint8_t)((cia->sp_ext != 0u && cia->sp_drive_low == 0u) ? 1u : 0u);

    cia->sdr_shift = (uint8_t)((cia->sdr_shift << 1) | bit);
    cia->sdr_bits = (uint8_t)(cia->sdr_bits + 1u);

    if (cia->sdr_bits >= 8u) {
        /* "the data in the shift register is dumped into the serial
         * data register and an interrupt is generated" - both halves,
         * at the same instant, on the EIGHTH pulse and not before. */
        cia->sdr = cia->sdr_shift;
        cia->sdr_bits = 0u;
        icr_raise(cia, AM_CIA_ICR_SP);
    }
}

am_status_t am_cia_serial_input(am_cia_t *cia, int sp_level, int cnt_level)
{
    uint8_t cnt_new;
    uint8_t cnt_old;

    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* Any nonzero stores 1 - the am_chipset_serial_rx convention, so a
     * caller passing a mask or a raw sample cannot smuggle a third
     * level into a two-level line. */
    cnt_old = cia->cnt_ext;
    cia->sp_ext = (uint8_t)((sp_level != 0) ? 1u : 0u);
    cnt_new = (uint8_t)((cnt_level != 0) ? 1u : 0u);
    cia->cnt_ext = cnt_new;

    /*
     * RISING EDGE ONLY. node013F says "the rising edge"; node0198's
     * opening sentence loosely says "on each transition of this line",
     * but its own next sentence is specific - "The rising edge of this
     * pulse clocks in the data" - and Appendix F's register
     * description governs. Recorded at F-KB4 so the loose sentence is
     * never mistaken for a second source.
     *
     * INPUT MODE ONLY (CRA6 SPMODE, node0147): while the guest holds
     * the shift register in output mode - which on CIA-A is the
     * keyboard handshake - external CNT edges clock nothing in. The
     * partial bit count is deliberately NOT cleared by a mode change:
     * nothing in the corpus says the shift register clears, and
     * inventing a clear would be inventing an observable.
     */
    if (cnt_old == 0u && cnt_new != 0u
            && (cia->cra & AM_CIA_CRA_SPMODE) == 0u) {
        serial_shift_bit(cia);
    }
    return AM_OK;
}

int am_cia_sp_pin(const am_cia_t *cia)
{
    if (cia == NULL || !cia->initialized) {
        return 1;   /* idle high, the am_cia_port_a_pin shape */
    }
    /* Open-drain wired AND (node0141). A keyboard model watches this
     * to see the guest's handshake pulse (F-KB6). */
    return (cia->sp_ext != 0u && cia->sp_drive_low == 0u) ? 1 : 0;
}

int am_cia_sp_pulse_take(am_cia_t *cia)
{
    /*
     * TAKE-AND-CLEAR, SINGLE CONSUMER. Returns 1 exactly once per
     * guest-driven SP low pulse, however narrow, then clears - so the
     * keyboard model, the one consumer, cannot see a stale pulse
     * twice. The single-consumer contract is normative (ADR-0034 D9.7):
     * a second consumer would STEAL the pulse, so if one is ever needed
     * this becomes a non-destructive read with an explicit clear.
     */
    if (cia == NULL || !cia->initialized) {
        return 0;
    }
    if (cia->sp_pulse != 0u) {
        cia->sp_pulse = 0u;
        return 1;
    }
    return 0;
}

uint8_t am_cia_serial_phase(const am_cia_t *cia)
{
    if (cia == NULL || !cia->initialized) {
        return 0u;
    }
    return cia->sdr_bits;
}

int am_cia_cnt_pin(const am_cia_t *cia)
{
    if (cia == NULL || !cia->initialized) {
        return 1;   /* idle high, the am_cia_port_a_pin shape */
    }
    /* This release drives CNT nowhere - the output-mode CNT clock
     * (node0140) stays deferred - so the pin is the external level. */
    return (cia->cnt_ext != 0u) ? 1 : 0;
}

int am_cia_port_a_pin(const am_cia_t *cia, uint8_t bit)
{
    if (cia == NULL || !cia->initialized || bit > 7u) {
        return 1; /* a floating, pulled-up line - defensive, never a crash */
    }
    return (port_read(cia->pra, cia->ddra, cia->port_a_input) >> bit) & 1u;
}

/*
 * R0452 (ADR-0055 D3) - port B's pin, the am_cia_port_a_pin shape.
 *
 * It is prb_read and nothing else, so the pin a board-wiring caller sees
 * and the byte a program reads from PRB are ONE spelling: the latch where
 * DDRB makes the bit an output, the pulled-up input where it does not
 * (node0131), and node0135's PBON override on PB6/PB7 ("This function
 * overrides the DDRB control bit and forces the appropriate PB line to
 * become an output"). The machine's one caller reads PB3 (SEL0*), which is
 * not a PBON bit; the entry takes any bit because the drive layer will
 * read SEL1*-SEL3* and MTR* through it.
 *
 * Total, like am_cia_port_a_pin: a NULL or uninitialized chip, or a bit
 * above 7, reads 1 - a floating, pulled-up line, never a crash path.
 */
int am_cia_port_b_pin(const am_cia_t *cia, uint8_t bit)
{
    if (cia == NULL || !cia->initialized || bit > 7u) {
        return 1;
    }
    return (prb_read(cia) >> bit) & 1u;
}

/*
 * R0452 (ADR-0055 D3) - the board's wiring presents new levels on some of
 * port A's input lines. Only the `mask` bits of `port_a_input` change, to
 * `value`'s; the others keep whatever the wiring already presents.
 *
 * WHY A MASKED ENTRY AND NOT A FIELD WRITE: port A carries four unrelated
 * wires on CIA-A (node0117: PA0 OVL, PA1 LED, PA2-PA5 the disk sense
 * lines, PA6-PA7 the fire buttons), and the disk derivation owns four of
 * them. Its one caller passes the literal mask 0x3Cu, and
 * tests/check_disk_sense_structure.sh pins that literal, so the overlay
 * wire PA0 - which memory re-derives from this same field after every PRA
 * or DDRA write - cannot be reached from the disk path (ADR-0055 D5 cases
 * 6 and 7). This is still WIRING DATA in ADR-0022 D1's sense: it changes
 * what an input-direction pin reads, never a register, so node0131's
 * read-the-pins rule and the DDR gating in port_read are untouched.
 */
am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask, uint8_t value)
{
    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    cia->port_a_input = (uint8_t)((cia->port_a_input & (uint8_t)~mask) | (value & mask));
    return AM_OK;
}

/*
 * R0462 (ADR-0061 D4.5) - FLAG's negative edge. node0132: "Any negative
 * transition on FLAG will set the FLAG interrupt bit."
 *
 * The whole of it is one icr_raise, the same path the four other sources
 * take, so the mask, the IR bit and /IRQ behave here exactly as they do
 * for a timer underflow - there is nothing special about this source
 * except that until now nothing drove it. On CIA-B its driver is the
 * disk index (am_chipset_disk_index); the pin's LEVEL is not modelled,
 * because node0142 gives the interrupt an edge and nothing in Appendix F
 * makes the level readable.
 */
am_status_t am_cia_flag_input(am_cia_t *cia)
{
    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    icr_raise(cia, AM_CIA_ICR_FLAG);
    return AM_OK;
}

/* ------------------------------------------------------------------ */
/* Register file                                                       */
/* ------------------------------------------------------------------ */

am_status_t am_cia_read(am_cia_t *cia, uint8_t reg, uint8_t *out_value)
{
    uint32_t tod_view;

    if (cia == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (reg > 0x0Fu) {
        return AM_ERROR_INVALID_ARGUMENT; /* the ROUTER's defect, not masked */
    }

    tod_view = cia->tod_latched ? cia->tod_latch : cia->tod;

    switch (reg) {
    case AM_CIA_REG_PRA:
        *out_value = port_read(cia->pra, cia->ddra, cia->port_a_input);
        return AM_OK;
    case AM_CIA_REG_PRB:
        *out_value = prb_read(cia);
        return AM_OK;
    case AM_CIA_REG_DDRA: *out_value = cia->ddra; return AM_OK;
    case AM_CIA_REG_DDRB: *out_value = cia->ddrb; return AM_OK;
    case AM_CIA_REG_TALO: *out_value = (uint8_t)(cia->ta.counter & 0xFFu); return AM_OK;
    case AM_CIA_REG_TAHI: *out_value = (uint8_t)(cia->ta.counter >> 8);   return AM_OK;
    case AM_CIA_REG_TBLO: *out_value = (uint8_t)(cia->tb.counter & 0xFFu); return AM_OK;
    case AM_CIA_REG_TBHI: *out_value = (uint8_t)(cia->tb.counter >> 8);   return AM_OK;
    case AM_CIA_REG_TODLO:
        /*
         * node013C: "All TOD registers latch on a read of MSB event
         * and remain latched until after a read of LSB event."
         */
        *out_value = (uint8_t)(tod_view & 0xFFu);
        cia->tod_latched = 0u;
        return AM_OK;
    case AM_CIA_REG_TODMID:
        *out_value = (uint8_t)((tod_view >> 8) & 0xFFu);
        return AM_OK;
    case AM_CIA_REG_TODHI:
        cia->tod_latch = cia->tod;
        cia->tod_latched = 1u;
        *out_value = (uint8_t)((cia->tod_latch >> 16) & 0xFFu);
        return AM_OK;
    case AM_CIA_REG_UNUSED:
        *out_value = 0x00u; /* "not used" in both node012E maps */
        return AM_OK;
    case AM_CIA_REG_SDR: *out_value = cia->sdr; return AM_OK;
    case AM_CIA_REG_ICR: {
        /*
         * node0142: "When you read the DATA register, its contents are
         * cleared (set to 0), and the IRQ line returns to a high
         * state." IR (bit 7) reads 1 when any enabled source is set.
         */
        uint8_t ir = ((cia->icr_data & cia->icr_mask & AM_CIA_ICR_SOURCE_MASK) != 0u)
                         ? AM_CIA_ICR_IR : 0u;
        *out_value = (uint8_t)(cia->icr_data | ir);
        cia->icr_data = 0u;
        cia->irq_line = 0u;
        return AM_OK;
    }
    case AM_CIA_REG_CRA: *out_value = cia->cra; return AM_OK;
    case AM_CIA_REG_CRB: *out_value = cia->crb; return AM_OK;
    default:
        return AM_ERROR_INVALID_ARGUMENT; /* unreachable: reg <= 0x0F */
    }
}

/*
 * Timer high-byte write rules - TWO composed sources:
 *
 * node0139: "The timer latch is loaded into the timer ... following a
 * write to the high byte of the prescalar while the timer is stopped.
 * If the timer is running, a write to the high byte will load the
 * timer latch but not the counter."
 *
 * node0137 (fetched complete only at Gate 2; rev 1 wrongly excluded
 * this as unsourced lore): "In one-shot mode, a write to timer-high
 * (register 5 for timer A, register 7 for Timer B) will transfer the
 * timer latch to the counter and initiate counting REGARDLESS of the
 * start bit." Commodore's own example (node02E1, 8520_timing.asm)
 * relies on exactly this: it sets RUNMODE, never START, and writes
 * TALO then TAHI. Starting a timer sets the toggle output high
 * (node0136) - via timer_started.
 */
static void timer_started(am_cia_t *cia, am_cia_timer_t *t, int is_b)
{
    /* node0136: "The toggle output is set high whenever the timer is
     * started" */
    t->pb_toggle = 1u;
    if (is_b) {
        cia->crb = (uint8_t)(cia->crb | AM_CIA_CR_START);
    } else {
        cia->cra = (uint8_t)(cia->cra | AM_CIA_CR_START);
    }
}

static void timer_write_high(am_cia_t *cia, am_cia_timer_t *t, int is_b, uint8_t value)
{
    uint8_t cr = is_b ? cia->crb : cia->cra;

    t->latch = (uint16_t)((t->latch & 0x00FFu) | ((uint16_t)value << 8));
    if ((cr & AM_CIA_CR_RUNMODE) != 0u) {
        /* one-shot: load AND start, regardless of START (node0137) */
        t->counter = t->latch;
        timer_started(cia, t, is_b);
    } else if ((cr & AM_CIA_CR_START) == 0u) {
        t->counter = t->latch;
    }
}

am_status_t am_cia_write(am_cia_t *cia, uint8_t reg, uint8_t value)
{
    if (cia == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cia->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (reg > 0x0Fu) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    switch (reg) {
    case AM_CIA_REG_PRA:  cia->pra = value;  return AM_OK;
    case AM_CIA_REG_PRB:  cia->prb = value;  return AM_OK;
    case AM_CIA_REG_DDRA: cia->ddra = value; return AM_OK;
    case AM_CIA_REG_DDRB: cia->ddrb = value; return AM_OK;
    case AM_CIA_REG_TALO:
        cia->ta.latch = (uint16_t)((cia->ta.latch & 0xFF00u) | value);
        return AM_OK;
    case AM_CIA_REG_TAHI:
        timer_write_high(cia, &cia->ta, 0, value);
        return AM_OK;
    case AM_CIA_REG_TBLO:
        cia->tb.latch = (uint16_t)((cia->tb.latch & 0xFF00u) | value);
        return AM_OK;
    case AM_CIA_REG_TBHI:
        timer_write_high(cia, &cia->tb, 1, value);
        return AM_OK;
    case AM_CIA_REG_TODLO:
    case AM_CIA_REG_TODMID:
    case AM_CIA_REG_TODHI: {
        uint32_t shift = (reg == AM_CIA_REG_TODLO) ? 0u
                       : (reg == AM_CIA_REG_TODMID) ? 8u : 16u;
        uint32_t keep = ~(0xFFu << shift) & 0x00FFFFFFu;

        if ((cia->crb & AM_CIA_CRB_ALARM) != 0u) {
            /*
             * CRB7=1: the write sets the ALARM, which shares the TOD
             * addresses and is write-only (node013C). Read as: the
             * stop/restart rule below is TOD's own setting protocol
             * ("This assures that TOD will always start at the desired
             * time") and does not apply to alarm writes - an
             * INTERPRETATION recorded in the design document Sec 4,
             * reversible in these three lines.
             */
            cia->alarm = (cia->alarm & keep) | ((uint32_t)value << shift);
            return AM_OK;
        }
        cia->tod = (cia->tod & keep) | ((uint32_t)value << shift);
        /*
         * node013C: "TOD is automatically stopped whenever a write to
         * the register occurs. The clock will not start again until
         * after a write to the LSB event register."
         */
        cia->tod_running = (reg == AM_CIA_REG_TODLO) ? 1u : 0u;
        return AM_OK;
    }
    case AM_CIA_REG_UNUSED:
        return AM_OK; /* write ignored */
    case AM_CIA_REG_SDR:
        /*
         * Stored and readable. R0419 makes the INPUT direction real
         * (am_cia_serial_input); OUTPUT mode stays deferred, because
         * it needs Timer A as a baud generator and drives CNT as an
         * output (node0140) - a separate mechanism with no consumer
         * yet. A guest write to SDR therefore still only stores.
         * [R0565 (ADR-0022 Amendment A2, RATIFIED 2026-11-22): no
         * longer - Double Dragon and Shinobi are its consumers. A write
         * with SPMODE = 1 starts a transmission when none is running,
         * and otherwise marks the byte pending (node0140: "Transmission
         * will start following a write to the serial data register").
         * CC-45: the test is made on the CRA AT THE WRITE - a byte
         * written with SPMODE = 0 is never transmitted by a later
         * SPMODE 0->1. CC-43: START and RUNMODE are not tested - a
         * stopped or one-shot Timer A arms all the same. The count
         * begins with the first underflow AFTER the write: the E tick
         * runs before any CPU transfer at its CCK (am_chipset_tick), so
         * an underflow in the write's own colour clock preceded it.
         * CNT as an output is still not modelled.]
         */
        cia->sdr = value;
        if ((cia->cra & AM_CIA_CRA_SPMODE) != 0u) {
            if (cia->sdr_out_left == 0u) {
                cia->sdr_out_left = AM_CIA_SDR_OUT_UNDERFLOWS;
            } else {
                cia->sdr_out_pending = 1u;
            }
        }
        return AM_OK;
    case AM_CIA_REG_ICR:
        /*
         * node0142's set/clear protocol: bit7=1 sets the 1-bits of
         * the written mask, bit7=0 clears them; 0-bits never change.
         */
        if ((value & AM_CIA_ICR_IR) != 0u) {
            cia->icr_mask = (uint8_t)((cia->icr_mask | value) & AM_CIA_ICR_SOURCE_MASK);
            /* enabling a mask bit for an ALREADY-PENDING source raises
             * IR at once - "any interrupt that is enabled ... will set
             * the IR bit" reads as a level condition, not an edge. */
            if ((cia->icr_data & cia->icr_mask & AM_CIA_ICR_SOURCE_MASK) != 0u) {
                cia->irq_line = 1u;
            }
        } else {
            cia->icr_mask = (uint8_t)(cia->icr_mask & (uint8_t)~value & AM_CIA_ICR_SOURCE_MASK);
        }
        return AM_OK;
    case AM_CIA_REG_CRA:
        /* R0565 (ADR-0022 Amendment A2, CC-44): a write that takes
         * SPMODE from 1 to 0 abandons a running transmission and its
         * pending byte; no SP is raised for it, and an SP already
         * raised stays in ICR (the counters are abandoned, not the
         * interrupt). The sources are silent; vAmiga's reading. Tested
         * before `cra` is overwritten, below. */
        if ((cia->cra & AM_CIA_CRA_SPMODE) != 0u && (value & AM_CIA_CRA_SPMODE) == 0u) {
            cia->sdr_out_left = 0u;
            cia->sdr_out_pending = 0u;
        }
        if ((value & AM_CIA_CR_LOAD) != 0u) {
            /* strobe (node0146: "there is no data storage; bit 4 will
             * always read back a zero and writing a 0 has no effect") */
            cia->ta.counter = cia->ta.latch;
        }
        if ((value & AM_CIA_CR_START) != 0u
                && (cia->cra & AM_CIA_CR_START) == 0u) {
            cia->ta.pb_toggle = 1u; /* started: toggle high (node0136) */
        }
        cia->cra = (uint8_t)(value & (uint8_t)~AM_CIA_CR_LOAD);
        /*
         * R0419 - THE HANDSHAKE (F-KB6). node0198: the handshake "is
         * issued by the processor pulsing the SP line low then high",
         * and KDAT *is* the SP pin (node0197). SP is open drain
         * (node0141) and CRA6 SPMODE selects output (node0147), so the
         * guest pulls the line low by taking the shift register to
         * output and releases it by taking it back to input. DiagROM
         * does exactly that - bset #6 / wait / bclr #6 on CRA - which
         * is the Family B corroboration recorded at F-KB6.
         *
         * CONVENTION (CC-37), stated with what the sources DO say
         * next to it (A-v), because rev 1 of this comment claimed a
         * silence that is not there. node0140 addresses output-mode
         * SP directly: "If no further data is to be transmitted
         * after the eighth CNT pulse, CNT will return high and SP
         * will remain at the LEVEL OF THE LAST DATA BIT
         * TRANSMITTED." So the one documented output-mode level is
         * DATA-DEPENDENT, and it does not describe the case here -
         * SPMODE set with no transmission ever started, where there
         * is no "last data bit".
         *
         * What the model does, and its scope: it drives SP low on
         * SPMODE=1 and releases on SPMODE=0, INDEPENDENTLY of SDR's
         * contents. That is narrower than node0140 and is licensed
         * only for the handshake, which is the sole use both
         * families document - node0198's "pulsing the SP line low
         * then high", and DiagROM's bset #6 / bclr #6. A guest that
         * loads SDR and then sets SPMODE would, on the documented
         * reading, see a data-dependent level; it sees low here.
         * Owner: the milestone release flow. Trigger: a source or
         * measurement for the level when no transmission has run.
         * (R0419 Gate 2, F-4.)
         */
        {
            uint8_t drive = ((cia->cra & AM_CIA_CRA_SPMODE) != 0u) ? 1u : 0u;

            /*
             * The falling edge of the guest's handshake, LATCHED at the
             * write that causes it, not discovered later by comparing
             * samples (node0173: the keyboard "must be able to detect
             * pulses greater than or equal to 1 microsecond", and its
             * detection "will typically use a hardware latch"; R0420
             * Gate 2 attempts 5-6, the sampled edge lost any pulse
             * narrower than a model tick and adjacent CRA writes
             * deadlocked the keyboard in SYNC forever).
             *
             * Armed only on THIS chip's own SPMODE 0->1 drive, NOT on an
             * external sp_ext falling: on the wire KDAT is one line and
             * the keyboard cannot tell the computer's low from a third
             * party's, so a real keyboard would latch either - but under
             * solution B only the guest handshakes (there is no wire and
             * no external device on this pin), so arming on the external
             * low would be modelling a stimulus that never arrives. If a
             * genuine external driver on SP is ever added (the node0141
             * multi-8520 bus), this is where it arms too.
             */
            if (cia->sp_drive_low == 0u && drive != 0u) {
                cia->sp_pulse = 1u;
            }
            cia->sp_drive_low = drive;
        }
        return AM_OK;
    case AM_CIA_REG_CRB:
        if ((value & AM_CIA_CR_LOAD) != 0u) {
            cia->tb.counter = cia->tb.latch;
        }
        if ((value & AM_CIA_CR_START) != 0u
                && (cia->crb & AM_CIA_CR_START) == 0u) {
            cia->tb.pb_toggle = 1u;
        }
        cia->crb = (uint8_t)(value & (uint8_t)~AM_CIA_CR_LOAD);
        return AM_OK;
    default:
        return AM_ERROR_INVALID_ARGUMENT;
    }
}
