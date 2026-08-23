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
