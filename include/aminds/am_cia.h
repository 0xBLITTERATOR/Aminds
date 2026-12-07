/*
 * am_cia.h - the 8520 Complex Interface Adapter model (ADR-0022, R0406).
 *
 * ONE chip model, TWO instances (chipset-owned): the A500 carries two
 * identical 8520 parts whose differences are board wiring, so the
 * wiring is per-instance data, never per-instance code (ADR-0022 D1).
 *
 * Ground truth: R0404's research record (F-CC7..F-CC11) PLUS the five
 * Appendix F leaves fetched at R0405's Gate 2 - nodes 014F/0150/0151/
 * 0152/0153 (R0404's "fetched complete" claim was false; erratum in
 * R0405's release document). Nothing in this module is recalled
 * knowledge; where the sources are silent the behaviour falls under
 * the stated partiality rule CC-5 (ADR-0022 rev 2 D5: Appendix F is a
 * partial description; unstated behaviour is modelled as ABSENT) or a
 * numbered convention (CC-1..CC-3) named at its point of use.
 *
 * WHAT THIS MODULE DOES NOT KNOW (ADR-0022 D7): interrupts beyond its
 * own /IRQ line level (INTENA/INTREQ are the interrupt-integration
 * release's), the memory map (routing is the caller's), the overlay
 * (the machine wires am_cia_port_a_pin(cia_a, 0) to it), and every
 * external pin driver (keyboard, disk, CNT, FLAG - absent this
 * milestone; inputs read their idle levels).
 */
#ifndef AMINDS_AM_CIA_H
#define AMINDS_AM_CIA_H

#include <stdint.h>
#include "aminds/am_status.h"

/*
 * Register select = address bits A11-A8 (F-CC7: "Address bits A11,
 * A10, A9, and A8 are used to specify which of the 16 internal
 * registers you want to access"). Names per the node012E maps.
 */
enum {
    AM_CIA_REG_PRA    = 0x0,
    AM_CIA_REG_PRB    = 0x1,
    AM_CIA_REG_DDRA   = 0x2,
    AM_CIA_REG_DDRB   = 0x3,
    AM_CIA_REG_TALO   = 0x4,
    AM_CIA_REG_TAHI   = 0x5,
    AM_CIA_REG_TBLO   = 0x6,
    AM_CIA_REG_TBHI   = 0x7,
    AM_CIA_REG_TODLO  = 0x8,
    AM_CIA_REG_TODMID = 0x9,
    AM_CIA_REG_TODHI  = 0xA,
    AM_CIA_REG_UNUSED = 0xB,   /* "not used" in both maps - reads 0, write ignored */
    AM_CIA_REG_SDR    = 0xC,
    AM_CIA_REG_ICR    = 0xD,
    AM_CIA_REG_CRA    = 0xE,
    AM_CIA_REG_CRB    = 0xF
};

/*
 * ICR source bits (node0142: "There are five sources of interrupts on
 * the 8520"), plus IR/SETCLR at bit 7. Bits 5-6 exist in neither the
 * source list nor the register description: write-ignored, read-zero
 * (nodes 0147/0149's unused-bits rule, applied to the same silicon).
 */
#define AM_CIA_ICR_TA     0x01u
#define AM_CIA_ICR_TB     0x02u
#define AM_CIA_ICR_ALARM  0x04u
#define AM_CIA_ICR_SP     0x08u
#define AM_CIA_ICR_FLAG   0x10u
#define AM_CIA_ICR_IR     0x80u
#define AM_CIA_ICR_SOURCE_MASK 0x1Fu

/*
 * CRA layout (node0147, verbatim table): bit7 unused, bit6 SPMODE,
 * bit5 INMODE (0=E, 1=CNT), bit4 LOAD (a STROBE - forces
 * counter:=latch, never stored), bit3 RUNMODE (0=continuous,
 * 1=one-shot), bit2 OUTMODE (0=pulse, 1=toggle), bit1 PBON, bit0 START.
 * CRB (node0149): bit7 ALARM (0=TOD writes set time, 1=set alarm),
 * bits6-5 INMODE (00=E, 01=CNT, 10=Timer A underflow, 11=CNT+Timer A),
 * bits4-0 as CRA.
 */
#define AM_CIA_CR_START   0x01u
#define AM_CIA_CR_PBON    0x02u
#define AM_CIA_CR_OUTMODE 0x04u
#define AM_CIA_CR_RUNMODE 0x08u
#define AM_CIA_CR_LOAD    0x10u
#define AM_CIA_CRA_INMODE 0x20u
#define AM_CIA_CRA_SPMODE 0x40u
#define AM_CIA_CRB_INMODE_MASK 0x60u
#define AM_CIA_CRB_INMODE_E    0x00u
#define AM_CIA_CRB_INMODE_CNT  0x20u
#define AM_CIA_CRB_INMODE_TA   0x40u
#define AM_CIA_CRB_INMODE_CNT_TA 0x60u
#define AM_CIA_CRB_ALARM  0x80u

typedef struct am_cia_timer {
    uint16_t counter;      /* 16-bit READ-ONLY down counter (node0133) */
    uint16_t latch;        /* 16-bit WRITE-ONLY reload latch; resets to
                            * ALL ONES (node0153). The counter resets to
                            * ZERO (interpretation I-2, ADR-0022 D5) -
                            * observable: a timer started without a
                            * period write underflows on its FIRST E
                            * step (ICR TA at once), THEN runs 65536-E
                            * periods from this latch                  */
    uint8_t pb_toggle;     /* toggle flip-flop for OUTMODE=toggle      */
    uint8_t pb_pulse;      /* 1 for the E period after an underflow    */
} am_cia_timer_t;

typedef struct am_cia {
    int initialized;

    /* Ports: output latches + direction. A read mixes latch and input
     * idle per DDR - see am_cia_read. */
    uint8_t pra, prb, ddra, ddrb;

    am_cia_timer_t ta, tb;
    uint8_t cra, crb;      /* LOAD strobe (bit 4) never stored */

    /*
     * TOD (node013C): 24-bit counter, positive-edge increments.
     * tod_running: cleared by any TIME write, set again by the TODLO
     * (LSB) write - "This assures that TOD will always start at the
     * desired time." tod_latched: set by a TODHI (MSB) read, cleared
     * by a TODLO (LSB) read; reads are served from tod_latch while
     * set, and "The TOD clock continues to count when the output
     * registers are latched."
     */
    uint32_t tod;
    uint32_t tod_latch;
    uint32_t alarm;        /* write-only via CRB7; "any read of a TOD
                            * address will read time" */
    uint8_t tod_running;
    uint8_t tod_latched;

    uint8_t sdr;

    /*
     * R0419 (ADR-0034, F-KB4): the CIA-A SERIAL RECEIVER.
     *
     * node013F is the whole mechanism, verbatim: "In input mode, data
     * on the SP pin is shifted into the shift register on the rising
     * edge of the signal applied to the CNT pin. After eight CNT
     * pulses, the data in the shift register is dumped into the serial
     * data register and an interrupt is generated."
     *
     * Two structural facts that shape this block. First, the SHIFT
     * REGISTER AND SDR ARE SEPARATE: `sdr` changes only on the eighth
     * pulse, never progressively, so a guest reading SDR mid-byte sees
     * the PREVIOUS byte - which is the whole reason the eighth-pulse
     * transfer is worth modelling rather than shifting `sdr` directly.
     * Second, SP and CNT are OPEN DRAIN (node0141: "Both CNT and SP
     * outputs are open drain to allow such a common bus"), so each pin
     * is the wired AND of the external device's drive and this chip's
     * own - the same shape ADR-0033 D4 uses for the pot port.
     */
    uint8_t sdr_shift;     /* the shift register (node013F), NOT `sdr` */
    uint8_t sdr_bits;      /* CNT rising edges accumulated, 0..7        */
    uint8_t sp_ext;        /* external drive on SP; idle 1 (pull-up)    */
    uint8_t cnt_ext;       /* external drive on CNT; idle 1 (pull-up)   */
    uint8_t sp_drive_low;  /* 1 = this CIA is pulling SP low (SPMODE=1) */
    uint8_t sp_pulse;      /* R0420 (ADR-0034 D9, pulse-latch clause): sticky
                            * record that THIS CIA drove SP low since the
                            * latch was last taken. node0173: "The handshake
                            * detection on the keyboard end will typically
                            * use a hardware latch. The keyboard must be able
                            * to detect pulses greater than or equal to 1
                            * microsecond." A sampled edge cannot honour that
                            * - any pulse between two samples is invisible -
                            * so the LATCH lives with the pin's owner, which
                            * sees every write, and the keyboard model takes
                            * it instead of comparing samples. */

    /* ICR (node0142): write-only MASK, read-only DATA, IR = any
     * enabled source, /IRQ asserted while IR. DATA cleared by the
     * read; /IRQ released by it. */
    uint8_t icr_data;
    uint8_t icr_mask;
    uint8_t irq_line;      /* 1 = /IRQ asserted. OBSERVABLE, and consumed
                            * by nothing until the interrupt-integration
                            * release (ADR-0022 D7). */

    /*
     * Wiring data (ADR-0022 D1): the idle level an INPUT-direction
     * port bit reads. SOURCED: "Ports A and B have passive pull-up
     * devices" (node0131); "a read of the ports will return all highs
     * because of passive pull-ups" (node0153). Both default to 0xFF at
     * reset; a future driver (keyboard, disk) lowers bits by wiring,
     * not by patching the chip.
     *
     * R0452 (ADR-0055 D3): on CIA-A, port_a_input bits 2-5 (the disk
     * sense lines CHNG*, WPRO*, TK0*, RDY*, node0117) are DERIVED
     * wiring - the internal drive DF0, present and empty, answers when
     * CIA-B PB3 (SEL0*) selects it. They are recomputed from that pin
     * immediately before every guest read of CIA-A PRA (am_memory.c,
     * through am_chipset_disk_sense -> am_cia_port_a_input_bits, mask
     * 0x3C), so between two such reads this field holds a CACHE of the
     * wiring, correct as of the last PRA read. Bits 0, 1, 6 and 7 keep
     * the idle behaviour above. Writers: am_cia.c alone
     * (tests/check_disk_sense_structure.sh).
     */
    uint8_t port_a_input;
    uint8_t port_b_input;
    /*
     * R0565 (ADR-0022 Amendment A2, RATIFIED 2026-11-22; CC-43, CC-44, CC-45) - THE OUTPUT-MODE TRANSMISSION. node0140: "In
     * the output mode, Timer A is used as the baud rate generator. Data is shifted out on the SP pin at 1/2 the underflow
     * rate of Timer A ... After eight CNT pulses, an interrupt is generated". Eight CNT pulses at half the underflow rate are
     * AM_CIA_SDR_OUT_UNDERFLOWS (16) Timer A underflows [inferred, the product of node0140's two figures; vAmiga's 15 is the
     * recorded dissent].
     *   sdr_out_left    - Timer A underflows still to go in a running transmission; 0 = idle. Set to 16 by an SDR write
     *                     made with SPMODE = 1 when idle (CC-45); decremented by each Timer A underflow (am_cia_e_tick);
     *                     zeroed by CRA SPMODE 1 -> 0 (CC-44). A running transmission implies SPMODE = 1 (the invariant
     *                     that replaces a test in the tick, spec B rule 2).
     *   sdr_out_pending - 1 = SDR was rewritten during a transmission: at the 16th underflow the next byte starts.
     * Both are zeroed by am_cia_init's memset (and so by am_cia_reset), as the chip's other internal state is (node0153).
     * The SP PIN is not driven from the data: CC-37 stands (SPMODE = 1 pulls it low whatever SDR holds), and CNT as an output
     * is not modelled (no consumer on the A500's CIA-A; ADR-0022's deferral list keeps that one item).
     */
    uint8_t sdr_out_left;
    uint8_t sdr_out_pending;
} am_cia_t;

/* R0565 (ADR-0022 A2): Timer A underflows per output-mode byte - node0140's "eight CNT pulses" at "1/2 the underflow rate of
 * Timer A" [inferred: their product]; WinUAE counts 16, vAmiga raises SP at 15 (the dissent). */
#define AM_CIA_SDR_OUT_UNDERFLOWS 16u

am_status_t am_cia_init(am_cia_t *cia);
am_status_t am_cia_reset(am_cia_t *cia);

/*
 * Register access. reg is the A11-A8 select (0..15); a value above 15
 * is the CALLER's routing defect and is rejected, never masked.
 * Byte-wide by construction - the 8520 has no wider port (F-CC7:
 * "Software must use byte accesses to these address, and no other";
 * what a word access does to the WINDOW is the router's convention
 * CC-1, not this module's business).
 */
am_status_t am_cia_read(am_cia_t *cia, uint8_t reg, uint8_t *out_value);
am_status_t am_cia_write(am_cia_t *cia, uint8_t reg, uint8_t value);

/*
 * Clock feeds, derived from Master Machine Time by the chipset
 * (ADR-0022 D4). am_cia_e_tick is one E period = 5 CCK (F-CC1, exact;
 * phase per convention CC-3). am_cia_tod_tick is the instance's TOD
 * source event: line wrap for CIA-B (F-CC3, verified), frame wrap for
 * CIA-A (convention CC-2 under H-9 limb 2).
 */
am_status_t am_cia_e_tick(am_cia_t *cia);
am_status_t am_cia_tod_tick(am_cia_t *cia);

/*
 * R0561 (ADR-0022 Amendment A1 D3, RATIFIED 2026-11-15: "R0561: ratifico;
 * Q1 a; Q2 a; Q3 b; Q4 a") - the two pure helpers of the chipset's deferred
 * E ticks. The E phase stays stateless (ADR-0022 D4): neither reads a clock.
 *
 * am_cia_advance applies n E ticks at once and yields exactly the state n
 * applications of am_cia_e_tick yield (A1 D3, Lemma L1): every tick on which
 * a running timer underflows IS am_cia_e_tick, and a run of ticks with no
 * underflow is one subtraction from each running E counter plus clearing
 * both pb_pulse. A NULL or uninitialised chip is left unchanged, as
 * am_cia_e_tick leaves it. Its callers are the chipset's payment and its
 * exact view (tests/check_cia_lazy_structure.sh (b)).
 *
 * am_cia_horizon is the 1-based index of the first future tick on which an
 * ENABLED source underflows (its icr_mask bit set) or an enabled Timer B,
 * running and chained to Timer A (INMODE 10/11), is fed by Timer A's
 * underflow; UINT32_MAX when there is none (or the chip is NULL or
 * uninitialised). Earlier is always safe; later is never allowed (A1 D2,
 * invariant 2, whose H is defined without this function).
 */
void     am_cia_advance(am_cia_t *cia, uint32_t n);
uint32_t am_cia_horizon(const am_cia_t *cia);

/*
 * The DDR-gated effective level of port A bit `bit`: the latch where
 * the bit is an output, the pulled-up input level where it is not.
 * This is the OVL wire's read point (ADR-0022 D6): at reset DDRA=0,
 * so bit 0 reads 1 - the overlay asserted - which is ADR-0016 D4's
 * behaviour derived from the chip. Returns 0 or 1; a bit above 7 or a
 * NULL/uninitialized cia returns 1 (the pulled-up level - a defensive
 * read of a floating line, never a crash path).
 *
 * R0452 (ADR-0055 D3, C-1): for CIA-A bits 2-5 the input level this
 * reads is the one derived at the last guest read of PRA - the disk
 * sense lines are refreshed there and nowhere else. A reader OUTSIDE
 * the guest (a debugger, a state dump, a drive-layer diagnostic) must
 * call am_chipset_disk_sense first, the rule ADR-0054 D4 set for
 * am_chipset_denise_sync. No caller in src/ passes a CIA-A bit 2-5
 * (tests/check_disk_sense_structure.sh).
 */
int am_cia_port_a_pin(const am_cia_t *cia, uint8_t bit);

/*
 * R0452 (ADR-0055 D3) - port B's pin: the latch where DDRB makes the
 * bit an output, the pulled-up input where it does not, and node0135's
 * PBON override on PB6/PB7. It is the static prb_read that a PRB register
 * read uses, so the two can never disagree. The machine reads PB3
 * (SEL0*, the internal drive's select, node0117) through it. Returns 0
 * or 1; total in the am_cia_port_a_pin shape (a bit above 7 or a
 * NULL/uninitialized cia returns 1).
 */
int am_cia_port_b_pin(const am_cia_t *cia, uint8_t bit);

/*
 * R0452 (ADR-0055 D3) - the board presents new levels on port A's input
 * lines: only the `mask` bits of `port_a_input` change, to `value`'s.
 * Wiring data (ADR-0022 D1), never a register write. Its one caller in
 * the model is am_chipset_disk_sense, with the literal mask 0x3Cu
 * (PA2-PA5), so PA0 (OVL), PA1 (LED), PA6 and PA7 cannot be reached from
 * the disk path (tests/check_disk_sense_structure.sh pins the literal).
 *
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL),
 *          AM_ERROR_NOT_INITIALIZED (the field is then untouched).
 */
am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask, uint8_t value);

/*
 * R0462 (ADR-0061 D4.5) - THE FLAG PIN'S NEGATIVE EDGE, the fifth and
 * last of node0142's five interrupt sources to acquire a driver.
 *
 * node0132, verbatim: "FLAG is a negative edge-sensitive input ... Any
 * negative transition on FLAG will set the FLAG interrupt bit." So this
 * is an EVENT, not a level - the am_cia_serial_input shape rather than
 * am_chipset_serial_rx's - and the caller presents one call per
 * transition; a caller that fails to is a lost pulse, exactly as on the
 * wire.
 *
 * IT SETS THE ICR BIT AND NOTHING ELSE. Whether /IRQ goes low is the
 * mask's business, decided inside this chip as it is for the other four
 * sources; whether that reaches EXTER is am_chipset_tick's.
 *
 * ON CIA-B this is DSKINDEX* (node0117, Table 8-5), whose one driver is
 * am_chipset_disk_index. ON CIA-A it is the parallel port's ACK, which
 * has no driver and is not modelled.
 *
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL),
 *          AM_ERROR_NOT_INITIALIZED (the chip is then untouched).
 */
am_status_t am_cia_flag_input(am_cia_t *cia);

/*
 * R0419 - the CIA-A serial-receive seam (ADR-0034 D2/D3, F-KB3/F-KB4).
 *
 * The external device (on CIA-A, the keyboard: KDAT -> SP, KCLK -> CNT,
 * node0197) presents its two line levels. Any nonzero stores 1, the
 * house convention `am_chipset_serial_rx` states for two-level lines.
 *
 * THE STEP HAPPENS HERE, NOT IN A TICK, and for the reason ADR-0033 D3
 * settled for the quadrature counters: the shift register has no
 * model-side timebase - CNT *is* its clock (node013F) - so a caller's
 * call rate cannot override a timebase that does not exist. This is the
 * `am_chipset_disk_input` seam shape, not `am_chipset_serial_rx`'s.
 * The caller must therefore present each distinct line state once; a
 * skipped CNT rising edge is a lost bit, exactly as on the wire.
 */
am_status_t am_cia_serial_input(am_cia_t *cia, int sp_level, int cnt_level);

/* The resulting pin levels, after the open-drain wired AND (node0141).
 * `am_cia_sp_pin` is how a keyboard model observes the guest's
 * handshake: the guest drives SP low by setting SPMODE (F-KB6). */
int am_cia_sp_pin(const am_cia_t *cia);
int am_cia_cnt_pin(const am_cia_t *cia);

/*
 * R0420 (ADR-0034 D9.4, mechanism clause): the serial receiver's bit
 * phase - how many CNT rising edges have accumulated since the last
 * eighth-pulse transfer (0..7). Read-only, total (NULL/uninitialised
 * reads 0). This exists so the keyboard model can discharge its
 * alignment obligation by ASKING THE OWNER of the phase rather than
 * mirroring it: R0420's first mechanism kept a model-side copy of this
 * count, and Gate 2 attempt 4 found the two ways a mirror drifts - it
 * counted bits clocked while no receiver was bound, and a model reset
 * zeroed it while the receiver kept its phase. Sec 15.6: one
 * authoritative owner; everyone else reads through the interface.
 */
uint8_t am_cia_serial_phase(const am_cia_t *cia);

/*
 * R0420 (ADR-0034 D9, pulse-latch clause): take-and-clear the handshake
 * pulse latch - returns 1 exactly once per guest-driven SP low pulse,
 * however narrow. Total (NULL/uninitialised reads 0). This is the second
 * ask-the-owner accessor of the keyboard seam, for the same 15.6 reason
 * as am_cia_serial_phase: the pin's history belongs to the pin's owner,
 * and a model-side sample of it misses what happens between samples.
 */
int am_cia_sp_pulse_take(am_cia_t *cia);

#endif /* AMINDS_AM_CIA_H */
