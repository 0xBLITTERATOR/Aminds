/*
 * am_chipset.h
 *
 * Custom chipset subsystem boundary. R0002 - Machine Skeleton
 * established this as an architectural placeholder ONLY: it owned no
 * Agnus/Denise/Paula state and defined no OCS behavior.
 *
 * R0406 - CIA Implementation is the first Release of the Custom Chipset
 * milestone to put real device state behind that boundary: the two 8520
 * CIAs (ADR-0022). Agnus, Denise and Paula are still absent.
 *
 * R0407 - Interrupt Integration (ADR-0023) puts the first slice of PAULA
 * behind it: INTENA and INTREQ, the derived IPL level, and the PORTS/
 * EXTER wiring that connects the two CIAs' /IRQ lines to them. Agnus and
 * Denise are still absent, and so is every other Paula register.
 */
#ifndef AMINDS_AM_CHIPSET_H
#define AMINDS_AM_CHIPSET_H

#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_cia.h"

/*
 * THE FOUR CLAIMED CUSTOM REGISTERS (R0407, ADR-0023 Decision 2), as a
 * register SELECT the way am_cia.h spells the 8520's A11-A8 select.
 * Memory decodes addresses to one of these and calls the two entry
 * points below; the protocol, the masks and the derivation are Paula's,
 * behind this boundary (Manifest Sec 14.2).
 *
 * Each address responds in its DOCUMENTED DIRECTION ONLY, so the two
 * read selects and the two write selects are distinct values rather than
 * one register with two access modes: reading a write-only select or
 * writing a read-only one is a caller routing defect and is rejected,
 * never masked - the contract am_cia_read already gives a select above
 * 15. The memory decode never produces such a pair; it resolves a
 * direction mismatch to the window's placeholder before it gets here.
 */
enum {
    AM_CHIPSET_CUSTOM_INTENAR = 0,   /* $DFF01C, read  */
    AM_CHIPSET_CUSTOM_INTREQR = 1,   /* $DFF01E, read  */
    AM_CHIPSET_CUSTOM_INTENA  = 2,   /* $DFF09A, write */
    AM_CHIPSET_CUSTOM_INTREQ  = 3    /* $DFF09C, write */
};

/*
 * The bits this Release's own code and tests name. The remaining twelve
 * INTREQ bits exist in the level map (F-II5, in am_chipset.c) and have
 * no source wired to them yet - ADR-0023 Decision 7's "sources not yet
 * wired stay unwired"; they are not given names here for the sake of
 * completeness (Manifest Sec 6.5).
 *
 * AM_CHIPSET_INT_SETCLR is F-II2's protocol bit and is never stored;
 * INTEN is the master enable and exists in INTENA only ("enable only, no
 * request", node0036 - interpretation I-3's own subject).
 */
#define AM_CHIPSET_INT_SETCLR  ((uint16_t)0x8000u)  /* bit 15, set/clear   */
#define AM_CHIPSET_INT_INTEN   ((uint16_t)0x4000u)  /* bit 14, INTENA only */
#define AM_CHIPSET_INT_EXTER   ((uint16_t)0x2000u)  /* bit 13, level 6, CIA-B */
#define AM_CHIPSET_INT_PORTS   ((uint16_t)0x0008u)  /* bit  3, level 2, CIA-A */
#define AM_CHIPSET_INT_SOFT    ((uint16_t)0x0004u)  /* bit  2, level 1        */

/*
 * The STORED widths, interpretation I-3 (ADR-0023 Decision 1): INTENA
 * keeps bits 14-0 and INTREQ bits 13-0, because node0036 marks bit 14
 * "Master interrupt (enable only, no request)" and node0037 says the
 * request register's "bit assignments are identical to the enable
 * register". The function is settled by the sources; I-3 interprets only
 * whether a functionless bit-14 latch exists to read back, and follows
 * the functional statement: it does not. Observable: writing $C000 to
 * INTREQ reads $0000 from INTREQR. Reversible in one mask.
 */
#define AM_CHIPSET_INTENA_MASK ((uint16_t)0x7FFFu)
#define AM_CHIPSET_INTREQ_MASK ((uint16_t)0x3FFFu)

/*
 * Forward declaration ONLY, for am_chipset_tick's parameter below. The
 * chipset is told what colour clock it is at; it does not depend on the
 * TYPE content of the clock, so this header does not include
 * am_timing.h (ADR-0015 Alternative E3's structural discipline).
 * am_timing_t is a typedef for struct am_timing, so a caller holding
 * the typedef can pass it here without a cast.
 */
struct am_timing;

typedef struct am_chipset {
    int initialized;

    /*
     * The interrupt level the chipset PRESENTS on IPL2-IPL0.
     *
     * F-11's semantics exactly - the request IS the level being held,
     * not an event that was delivered once: "Interrupt requests
     * arriving at the processor do not force immediate exception
     * processing, but the requests are made pending. Pending interrupts
     * are detected between instruction executions" (M68000 User's
     * Manual Sec 6.3.2). 0 is the valid idle encoding, "all lines
     * negated indicates no interrupt request", and is the value at
     * init and at reset.
     *
     * R0407 (ADR-0023 Decision 3/4) REWRITES THE REST OF THIS CONTRACT.
     * R0353 shipped the field with a block headed "NO SOURCE WRITES IT
     * YET", which named this deterministic INTERFACE STATE that tests
     * drove directly - the only honest description available while Paula
     * did not exist. That era ends here and the block is SUPERSEDED
     * rather than kept beneath its update, because unlike R0326's
     * quarantine trail there is nothing left of it that is still true:
     *
     *   ipl is DERIVED, and Paula is its only author. It is recomputed
     *   from `intreq & intena & $3FFF` (with INTEN clear meaning no
     *   level at all) at two deterministic points - inside
     *   am_chipset_tick after the CIA lines are sampled, and at the end
     *   of any INTENA/INTREQ write. It is never a cache: no reader
     *   derives it lazily, which is what keeps a memcmp of two chipsets
     *   a legitimate determinism check.
     *
     * WHAT IT IS NOT: the level the CPU sees. The expansion connector
     * drives the same three wires without passing through Paula
     * (rkm_0305), so its raw drive lives on the bus as
     * am_bus_t.external_ipl and the machine's boundary poll composes the
     * two - convention CC-9, a bitwise OR, applied at the READ point and
     * nowhere else (ADR-0023 Decision 4). A test that wants to present a
     * level to the CPU without programming Paula drives THAT field; this
     * one answers only "what is the CHIPSET presenting", which is what
     * am_chipset_ipl's own sentence has always claimed and can now
     * claim accurately.
     */
    uint8_t ipl;

    /*
     * R0407 (ADR-0023 Decision 1): Paula's two interrupt control
     * registers - the enable mask and the request latch. Sec 15.6
     * assigns "custom registers" to the chipset outright, so unlike the
     * CIAs below no placement argument is needed.
     *
     * Stored widths per interpretation I-3 (AM_CHIPSET_INTENA_MASK /
     * AM_CHIPSET_INTREQ_MASK above). Scalars, because the no-pointer
     * constraint the CIA block below states applies to every field here
     * and because that is what makes machine_state_equal's memcmp cover
     * them for nothing.
     *
     * INTREQ IS A LATCH (F-II1: an interrupt request is "not
     * automatically reset"). Nothing clears a bit except a program's own
     * INTREQ write and am_chipset_reset - in particular a CIA releasing
     * its /IRQ line does not, which is the property the acceptance suite
     * asserts and the reason a handler carries two separate obligations.
     */
    uint16_t intena;
    uint16_t intreq;

    /*
     * R0406 (ADR-0022 Decision 2): the two 8520 CIAs. ONE chip model
     * instantiated twice - the A500 carries two identical parts and
     * every difference between them is board wiring, so the wiring is
     * per-instance DATA and never per-instance code (Decision 1).
     *
     * Sec 15.6 classes the CIAs as DEVICE state, so the placement here
     * is a choice and is argued rather than cited: the chipset already
     * receives the per-CCK tick the CIAs need (ADR-0015 D4), it owns
     * the interrupt backbone they feed next release, and five test
     * files already memcmp am_chipset_t, so determinism verification is
     * inherited for free. (R0406 wrote "four" and R0406's own
     * test_machine_cia.c was the fifth - corrected in place by R0407,
     * which ADR-0023's Consequences names as already stale.)
     *
     * THAT LAST REASON IS ALSO A STANDING CONSTRAINT: no pointer may
     * ever enter am_chipset_t. A pointer would make two identical
     * machines compare unequal by address, and the free determinism
     * would silently become a false negative. am_cia_t is all scalars,
     * which is what keeps this true.
     */
    am_cia_t cia_a;
    am_cia_t cia_b;

    /*
     * R0407 (ADR-0023 Decision 5, interpretation I-4): the previously
     * observed level of each CIA's /IRQ line - the EDGE detector's
     * memory, and the reason it can detect an edge at all.
     *
     * Each colour clock, am_chipset_tick compares the line above with
     * the value here and sets INTREQ bit 3 (CIA-A -> INT2*, PORTS) or
     * bit 13 (CIA-B -> INT6*, EXTER) on the FALLING edge - the
     * transition from released to asserted. F-II4 is transition-worded:
     * the bit "becomes a 1 WHEN the system line ... BECOMES a logic 0".
     *
     * The CIA -> bit wiring is chipset-level CODE and is stated as such
     * (ADR-0023 D5): ADR-0022 D1's data-not-code rule governs the chip
     * MODEL, while board wiring belongs where both instances and both
     * bits are visible - the chipset, which is this project's stand-in
     * for the A500 board.
     *
     * THE DISCLOSED COST, both halves (Manifest Sec 24.3): software that
     * clears INTREQ before satisfying the CIA loses the interrupt (RKM
     * node030C's documented hazard - a line that never rose cannot fall
     * again), and clearing a CIA's ICR mask while its /IRQ is still
     * asserted loses the NEXT event for the same reason, since node0142
     * returns the pin high only on an ICR READ. I-4 is an
     * interpretation, reversible in one comparison; its discharge
     * trigger is Paula documentation or hardware evidence.
     */
    uint8_t irq_prev_a;
    uint8_t irq_prev_b;
} am_chipset_t;

/*
 * THE FIXED DMA SLOT GRID (R0395). AHRM Figure 6-9, "DMA Time Slot
 * Allocation / Horizontal Line", as transcribed at R0325 from the
 * decoded figure itself (research finding F-5, source S1-fig) rather
 * than from recollection.
 *
 * This is DATA, not arbitration. It answers "which channel owns this
 * CCK of a horizontal line, by fixed allocation" and nothing else. Who
 * actually gets the bus - and what happens when a device does not
 * request its slot, leaving it open for others - is Agnus's job and
 * belongs to the Custom Chipset milestone. Encoding the grid first
 * means that release starts from a table checked against the figure
 * instead of building one while also building the arbiter.
 *
 * BITPLANE DMA IS NOT HERE. Its slots are CONDITIONAL - on the display
 * window, on DDFSTRT/DDFSTOP, and on resolution (Figure 6-9 gives
 * lores planes in slot order 4, 6, 2 then 3, 5, 1, and hires every
 * slot). A conditional claim is not a fixed allocation, so it is
 * Agnus's, not this table's.
 */
typedef enum am_slot_class {
    AM_SLOT_CLASS_FREE = 0,   /* Figure 6-9's open boxes: "Slots available
                                 for Blitter, Copper and 68000" */
    AM_SLOT_CLASS_REFRESH,    /* $00-$07, four slots */
    AM_SLOT_CLASS_DISK,       /* $08-$0F, three slots */
    AM_SLOT_CLASS_AUDIO,      /* $10-$17, four slots, channels 0-3 in order */
    AM_SLOT_CLASS_SPRITE      /* $18-$37, sixteen slots, sprites 0-7, two words each */
} am_slot_class_t;

/*
 * The fixed-allocation class of one CCK position within a horizontal
 * line. Returns AM_ERROR_INVALID_ARGUMENT for a NULL out pointer.
 *
 * Positions at or beyond $38 are FREE as far as the FIXED grid is
 * concerned; that is where conditional bitplane DMA lives, and this
 * function deliberately does not pretend to know about it.
 */
am_status_t am_chipset_slot_class(uint16_t cck, am_slot_class_t *out_class);

/*
 * THE PARITY RULE, in one place (R0396).
 *
 * AHRM Chapter 6 / finding F-6: "The 68000 uses only the even-numbered
 * memory access cycles." R0395 introduced the accessor below so the bus
 * and the chipset would share one definition, and the bus kept its own
 * local copy anyway - so this macro is the definition both now use.
 *
 * A macro rather than a function because the bus evaluates it inside
 * its denial loop, the hottest path in the machine; a cross-module call
 * per iteration is a real cost on the bare-metal target. The accessor
 * below remains the interface for callers that want a checked, status
 * returning form.
 */
#define AM_SLOT_CPU_ELIGIBLE(cck) ((((uint16_t)(cck)) & 1u) == 0u)

/*
 * Is this CCK position one the 68000 may be granted?
 *
 * AHRM Chapter 6 (finding F-6): "The 68000 uses only the even-numbered
 * memory access cycles." This is the predicate ADR-0013's H-3
 * convention already assumes; it is exposed here so the chipset and the
 * bus agree on one definition instead of each spelling `(cck & 1) == 0`.
 */
am_status_t am_chipset_slot_is_cpu_eligible(uint16_t cck, int *out_eligible);

am_status_t am_chipset_init(am_chipset_t *chipset);
am_status_t am_chipset_reset(am_chipset_t *chipset);

/*
 * Reports the interrupt level this chipset is presenting on IPL2-IPL0
 * (R0353, ADR-0015 Decision 10). This is the read the machine's own
 * boundary poll performs at the start of every step.
 *
 * R0407: the sentence above is unchanged and is now ACCURATE - the level
 * reported is Paula's own, derived from INTENA/INTREQ (ADR-0023 D3),
 * where R0353 could only report what a test had written. The poll then
 * ORs it with am_bus_t.external_ipl before presenting anything to the
 * CPU (CC-9); this function knows nothing about that, deliberately, and
 * must not be asked to - the chipset cannot report a level the chipset
 * is not presenting (ADR-0023 Alternative E).
 *
 * A plain read: it advances no machine time, grants no bus cycle and
 * has no side effect of any kind. The BOUNDARY CCK it happens at is the
 * one the step begins on - H-7's convention, unchanged and still a
 * hypothesis (the sample point within the last bus cycle, Figure 5-11,
 * is not legible in the sources on hand). H-7 becomes CONSEQUENTIAL with
 * this Release, because Paula now drives the level; the re-read of
 * Figure 5-11 is deferred to the E-sync/bus-timing release, which is the
 * first one whose model could distinguish the readings (ADR-0023 D7).
 *
 * `chipset` is const: presenting a level is something the chipset does
 * TO the CPU, and being asked what it is presenting changes nothing.
 *
 * Params: chipset - must be initialized.
 *         out_level - MANDATORY (never NULL): receives 0-7 on AM_OK,
 *                     and is left untouched otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL chipset or
 *          out_level), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_ipl(const am_chipset_t *chipset, uint8_t *out_level);

/*
 * THE CUSTOM-REGISTER ENTRY POINTS (R0407, ADR-0023 Decision 2) - the
 * whole of Paula's interrupt-register behaviour, on this side of the
 * chipset boundary. Memory decodes an address to a select and calls
 * one of these; it applies no protocol and selects no chip internals
 * (Manifest Sec 14.2), exactly as R0406 established with am_cia_read /
 * am_cia_write.
 *
 * WORD SEMANTICS, and that is not an accident: F-II2's SET/CLR protocol
 * cannot survive byte decomposition, because a write must reach Paula
 * whole to know whether it is setting or clearing. That is why
 * am_memory.c grew a WORD-level resolution clause for the $DFF000
 * window; the three-clause ordering invariant is written at that site.
 *
 * am_chipset_custom_read - `reg` must be a READ select
 * (AM_CHIPSET_CUSTOM_INTENAR/INTREQR). The stored value is returned
 * whole; its bit 15 is already 0, because the SET/CLR bit is protocol
 * and is never stored - which is convention CC-8 ("has no meaning in the
 * read-only addresses", F-II1) satisfied by construction rather than by
 * a second mask here.
 *
 * am_chipset_custom_write - `reg` must be a WRITE select
 * (AM_CHIPSET_CUSTOM_INTENA/INTREQ). F-II2 verbatim: bit 15 decides,
 * the written 1-bits are set or cleared, the 0-bits are untouched. The
 * value is masked to the register's stored width (I-3) and the
 * presented level is re-derived before returning.
 *
 * `chipset` is const on the read: reading INTENAR or INTREQR has no
 * documented side effect, unlike an 8520 ICR read.
 *
 * Params: chipset - must be initialized. reg - a select of the matching
 *         direction; anything else is a caller routing defect.
 *         out_value - MANDATORY (never NULL), untouched on any error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL, NULL out, or a select
 *          this direction does not own), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_custom_read(const am_chipset_t *chipset, uint8_t reg,
                                   uint16_t *out_value);
am_status_t am_chipset_custom_write(am_chipset_t *chipset, uint8_t reg,
                                    uint16_t value);

/*
 * One colour clock of chipset participation - step (2) of the machine's
 * per-CCK order (ADR-0015 Decision 4). R0352 introduced it as a
 * deliberate NO-OP; R0406 gives it its first real work and consumes the
 * parameter R0352 parked (ADR-0022 Decision 4). The R0352 statement is
 * kept beneath its update rather than deleted, the way R0326's
 * quarantine trail is kept:
 *
 *   THE THREE DERIVED EVENT STREAMS (ADR-0022 D4). No new clock exists
 *   (ADR-0013's authority); all three are computed from the post-tick
 *   Master Machine Time this function is handed:
 *     - E period: one am_cia_e_tick on BOTH instances every 5 CCK,
 *       because E = CPU clock/10 = 2*CCK/10 = CCK/5 (node014D; F-CC1 is
 *       exact - 3,546,895*2/10 = 709,379 Hz, the AHRM's own PAL figure
 *       to the digit). The phase is fixed at cck % 5 == 0, derived
 *       STATELESSLY from the master clock - convention CC-3, licensed
 *       by the M68000 UM's own "impossible to guarantee phase
 *       relationship of E to CLK", and PERMANENT: no discharge trigger
 *       exists or is expected.
 *     - CIA-B TOD: one am_cia_tod_tick per horizontal line wrap
 *       (F-CC3 limb 1, verified).
 *     - CIA-A TOD: one am_cia_tod_tick per frame wrap - convention
 *       CC-2 under H-9 limb 2, whose OBSERVABLE consequence is stated
 *       because it is a modelling choice and not merely a phase:
 *       CIA-A TOD is beam-locked at 50.08 Hz PAL, where a
 *       mains-derived tick would be 50.00 Hz and independent of video.
 *
 *   TICK-PATH INFALLIBILITY, a stated rule (design Sec 3): enter_one_cck
 *   advances the clock BEFORE the chipset sees the CCK, so a chipset
 *   failure would lose that colour clock irrecoverably. NO NEW FAILURE
 *   MODE may be added to this function's real-work path. The two
 *   argument rejections below are host-API misuse, not runtime
 *   failures: with a live chipset and a live clock this returns AM_OK.
 *
 *   R0407 (ADR-0023 D5) adds ONE step after those three streams, under
 *   the same rule: the two CIA /IRQ lines are observed, a FALLING edge
 *   sets its INTREQ bit (CIA-A -> bit 3, CIA-B -> bit 13), and the
 *   presented level is re-derived if anything changed. All of it is
 *   arithmetic on this struct's own fields - no call that can fail, so
 *   no new failure mode reaches the real-work path.
 *
 * It existed FIRST, empty, for one reason: the per-CCK order - Timing,
 * then every clocked participant in the AHRM's historical priority
 * order (F-6: fixed DMA channels, Copper, blitter), then the 68000 -
 * has to be STRUCTURAL CODE rather than a comment describing what a
 * later milestone will do (Manifest Sec 7.2). The Custom Chipset
 * milestone fills a call site that already runs in the right place,
 * instead of having to insert one and re-argue where it goes.
 *
 * `timing` is the clock the machine has just arrived at, const because
 * a participant reads machine time and never advances it (ADR-0013
 * Decision 3(d): initiation is not ownership). R0406 reads it; it must
 * therefore be non-NULL, where R0352 accepted anything and looked at
 * nothing.
 *
 * Params: chipset - must be initialized. timing - the machine's clock,
 *         non-NULL, already advanced to the CCK being announced.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing);

#endif /* AMINDS_AM_CHIPSET_H */
