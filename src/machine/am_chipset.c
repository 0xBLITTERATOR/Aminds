#include "aminds/am_chipset.h"
#include <stddef.h>
#include <string.h>

/*
 * R0395 - THE FIXED DMA SLOT GRID, and the resolution of finding F-13.
 *
 * F-13 recorded that the AHRM labels the two parity classes
 * OPPOSITELY in two places: Chapter 6 says "The 68000 uses only the
 * even-numbered memory access cycles" (F-6), while Chapter 2's Copper
 * section names the other parity class for the fixed channels. The
 * structural fact - fixed channels on one parity class, CPU / Copper /
 * blitter competing for the other - is consistent everywhere; only the
 * labels disagree, and F-13 asked that it be resolved against the
 * primary source rather than by inheriting whichever label a record
 * happened to use.
 *
 * RESOLVED IN FAVOUR OF FIGURE 6-9 AND CHAPTER 6, which agree with
 * each other: the fixed channels sit on ODD positions and the 68000
 * takes the EVEN ones. Two primary statements agree, one disagrees.
 * That is a majority of the sources, not a preference, and it is also
 * the reading under which the AHRM's own explanation works - the CPU
 * "appears to have the memory all of the time" precisely because no
 * fixed channel ever lands on a cycle it could have used. The test
 * suite asserts that property directly, so the choice is checkable
 * rather than merely stated.
 *
 * Chapter 2's labelling is recorded as the outlier. If the Copper
 * Release finds hardware evidence for the opposite convention, this
 * table and that test flip together and nothing else has to move.
 *
 * WHAT THE PARITY RULE DETERMINES, AND WHAT IT DOES NOT. Figure 6-9
 * gives each region's slot COUNT but its resolution does not show
 * every individual index (that is hypothesis H-5). Combining the count
 * with the parity rule settles three regions outright:
 *
 *   refresh  four slots in $00-$07 -> the four odd positions exactly.
 *            H-5 is answered by arithmetic, not by reading the figure
 *            again: four slots, four odd positions, no freedom left.
 *   audio    four slots in $10-$17 -> the four odd positions exactly.
 *   sprite   sixteen slots in $18-$37 -> the sixteen odd positions.
 *
 * and leaves ONE genuinely open:
 *
 *   disk     THREE slots among FOUR odd positions in $08-$0F. Parity
 *            does not say which one is unused. CONVENTION H-M8: the
 *            three lowest odd positions, $09/$0B/$0D, leaving $0F
 *            free. Adopted so behaviour is deterministic and testable,
 *            NOT claimed as read from the figure. Trigger: a legible
 *            reading of Figure 6-9 at that region, or the Custom
 *            Chipset release that implements disk DMA.
 *
 * The honest shape of this is worth keeping: three regions fell out of
 * the sources, one did not, and the one that did not is labelled a
 * convention rather than quietly rounded into the pattern.
 */
am_status_t am_chipset_slot_class(uint16_t cck, am_slot_class_t *out_class)
{
    if (out_class == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /* Every fixed channel sits on an odd position; an even one is never
     * claimed by the fixed grid. This single line is the parity rule. */
    if ((cck & 1u) == 0u) {
        *out_class = AM_SLOT_CLASS_FREE;
        return AM_OK;
    }

    if (cck <= 0x07u) {
        *out_class = AM_SLOT_CLASS_REFRESH;   /* $01 $03 $05 $07 */
    } else if (cck <= 0x0Fu) {
        /* CONVENTION H-M8: three of the four odd positions. */
        *out_class = (cck <= 0x0Du) ? AM_SLOT_CLASS_DISK : AM_SLOT_CLASS_FREE;
    } else if (cck <= 0x17u) {
        *out_class = AM_SLOT_CLASS_AUDIO;     /* $11 $13 $15 $17, channels 0-3 */
    } else if (cck <= 0x37u) {
        *out_class = AM_SLOT_CLASS_SPRITE;    /* sixteen slots, sprites 0-7 */
    } else {
        /* $38 and beyond: nothing is FIXED here. Conditional bitplane
         * DMA lives in this range and is Agnus's, not this table's. */
        *out_class = AM_SLOT_CLASS_FREE;
    }
    return AM_OK;
}

am_status_t am_chipset_slot_is_cpu_eligible(uint16_t cck, int *out_eligible)
{
    if (out_eligible == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /* AHRM Ch. 6 / finding F-6, one definition shared by everyone who
     * needs it, so nobody re-spells the parity test locally. */
    *out_eligible = AM_SLOT_CPU_ELIGIBLE(cck) ? 1 : 0;
    return AM_OK;
}

am_status_t am_chipset_init(am_chipset_t *chipset)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(chipset, 0, sizeof(*chipset));
    chipset->initialized = 1;
    return AM_OK;
}

am_status_t am_chipset_reset(am_chipset_t *chipset)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0353: a reset chipset presents nothing. Zeroed explicitly rather
     * than by a memset of the whole struct, because `initialized` must
     * survive reset - the same shape am_bus_reset uses for its own
     * bookkeeping.
     */
    chipset->ipl = 0u;
    return AM_OK;
}

am_status_t am_chipset_ipl(const am_chipset_t *chipset, uint8_t *out_level)
{
    if (chipset == NULL || out_level == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    *out_level = chipset->ipl;
    return AM_OK;
}

am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0352: a no-op participant hook. The parameter is the contract's
     * shape - every clocked participant is told which colour clock it
     * has arrived at - and is deliberately unconsulted until the Custom
     * Chipset milestone gives this function something to do. Marked
     * used explicitly rather than omitted from the signature, so that
     * filling it in later changes no call site (ADR-0015 Decision 4).
     */
    (void)timing;
    return AM_OK;
}
