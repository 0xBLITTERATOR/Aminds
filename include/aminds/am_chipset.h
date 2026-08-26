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
 */
#ifndef AMINDS_AM_CHIPSET_H
#define AMINDS_AM_CHIPSET_H

#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_cia.h"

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
     * R0353: the interrupt level the chipset PRESENTS on IPL2-IPL0.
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
     * NO SOURCE WRITES IT YET. Paula's INTENA/INTREQ - a second,
     * independent masking layer deciding which chip sources drive the
     * IPL lines at all, upstream of and distinct from the SR mask -
     * arrive with the Custom Chipset milestone. Until then this is
     * deterministic INTERFACE STATE that tests drive directly, which is
     * what makes the machine's boundary poll testable without inventing
     * a peripheral (Manifest Sec 6.4).
     */
    uint8_t ipl;

    /*
     * R0406 (ADR-0022 Decision 2): the two 8520 CIAs. ONE chip model
     * instantiated twice - the A500 carries two identical parts and
     * every difference between them is board wiring, so the wiring is
     * per-instance DATA and never per-instance code (Decision 1).
     *
     * Sec 15.6 classes the CIAs as DEVICE state, so the placement here
     * is a choice and is argued rather than cited: the chipset already
     * receives the per-CCK tick the CIAs need (ADR-0015 D4), it owns
     * the interrupt backbone they feed next release, and four test
     * files already memcmp am_chipset_t, so determinism verification is
     * inherited for free.
     *
     * THAT LAST REASON IS ALSO A STANDING CONSTRAINT: no pointer may
     * ever enter am_chipset_t. A pointer would make two identical
     * machines compare unequal by address, and the free determinism
     * would silently become a false negative. am_cia_t is all scalars,
     * which is what keeps this true.
     */
    am_cia_t cia_a;
    am_cia_t cia_b;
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
 * A plain read: it advances no machine time, grants no bus cycle and
 * has no side effect of any kind. The BOUNDARY CCK it happens at is the
 * one the step begins on - H-7's convention, unchanged and still a
 * hypothesis (the sample point within the last bus cycle, Figure 5-11,
 * is not legible in the sources on hand).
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
