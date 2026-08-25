/*
 * am_chipset.h
 *
 * Custom chipset subsystem boundary. R0002 - Machine Skeleton
 * establishes this as an architectural placeholder ONLY: it owns no
 * Agnus/Denise/Paula state and defines no OCS behavior. Real chipset
 * behavior is introduced by the Custom Chipset milestone (Roadmap
 * Sec 8), in a future Release.
 */
#ifndef AMINDS_AM_CHIPSET_H
#define AMINDS_AM_CHIPSET_H

#include <stdint.h>
#include "aminds/am_status.h"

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
 * per-CCK order (ADR-0015 Decision 4). R0352 introduces it as a
 * deliberate NO-OP: it owns no Agnus/Denise/Paula state and does
 * nothing at all.
 *
 * It exists NOW, empty, for one reason: the per-CCK order - Timing,
 * then every clocked participant in the AHRM's historical priority
 * order (F-6: fixed DMA channels, Copper, blitter), then the 68000 -
 * has to be STRUCTURAL CODE rather than a comment describing what a
 * later milestone will do (Manifest Sec 7.2). The Custom Chipset
 * milestone fills a call site that already runs in the right place,
 * instead of having to insert one and re-argue where it goes.
 *
 * `timing` is the clock the machine has just arrived at, const because
 * a participant reads machine time and never advances it (ADR-0013
 * Decision 3(d): initiation is not ownership). It is not consulted
 * today - there is nothing yet to consult it for.
 *
 * Params: chipset - must be initialized. timing - the machine's clock.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing);

#endif /* AMINDS_AM_CHIPSET_H */
