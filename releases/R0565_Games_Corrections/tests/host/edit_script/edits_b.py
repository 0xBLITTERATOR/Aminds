import sys
root = sys.argv[1]   # a tree root containing src/machine and include/aminds
def edit(rel, old, new, count=1):
    p = root + "/" + rel
    s = open(p).read()
    n = s.count(old)
    if n != count:
        raise SystemExit(f"{rel}: anchor found {n} times, expected {count}: {old[:80]!r}")
    s = s.replace(old, new)
    open(p, "w").write(s)
# ---- header: two fields after port_b_input
edit("include/aminds/am_cia.h", """    uint8_t port_a_input;
    uint8_t port_b_input;
} am_cia_t;""", """    uint8_t port_a_input;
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
#define AM_CIA_SDR_OUT_UNDERFLOWS 16u""")
# ---- tick
edit("src/machine/am_cia.c", """     * The intra-chip SDR-output->CNT loop (node0140) is
     * documented-but-deferred (ADR-0022 D5's list).
     */
    if ((cia->cra & AM_CIA_CR_START) != 0u
            && (cia->cra & AM_CIA_CRA_INMODE) == 0u) {
        ta_underflowed = timer_step(cia, &cia->ta, 0);
    }
""", """     * The intra-chip SDR-output->CNT loop (node0140) is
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
""")
# ---- SDR write
edit("src/machine/am_cia.c", """        /*
         * Stored and readable. R0419 makes the INPUT direction real
         * (am_cia_serial_input); OUTPUT mode stays deferred, because
         * it needs Timer A as a baud generator and drives CNT as an
         * output (node0140) - a separate mechanism with no consumer
         * yet. A guest write to SDR therefore still only stores.
         */
        cia->sdr = value;
        return AM_OK;""", """        /*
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
        return AM_OK;""")
# ---- CRA write (CC-44), before cra is overwritten
edit("src/machine/am_cia.c", """    case AM_CIA_REG_CRA:
        if ((value & AM_CIA_CR_LOAD) != 0u) {
            /* strobe (node0146: "there is no data storage; bit 4 will
             * always read back a zero and writing a 0 has no effect") */
            cia->ta.counter = cia->ta.latch;
        }""", """    case AM_CIA_REG_CRA:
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
        }""")
print("B ok", root)
