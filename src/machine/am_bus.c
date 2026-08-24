#include "aminds/am_bus.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include <stddef.h>
#include <string.h>

/*
 * One granted word bus cycle is four 68000 clock periods (research
 * finding F-9), and the 68000 clock is exactly 2 x CCK (ADR-0013
 * Decision 1), so a grant costs exactly two colour clocks. Named rather
 * than written as a literal 2, because the two 2s in this file mean
 * different things: this one is a bus-cycle duration, the other is the
 * clocks-per-CCK ratio already named by am_timing.h.
 */
#define AM_BUS_CYCLE_CCK 2u

/*
 * Enters one colour clock, in ADR-0015 Decision 4's order and no other:
 * Timing first, then every clocked participant in the AHRM's historical
 * priority order. Today that participant list is one no-op hook; it is
 * called anyway, so that the order is structural code and the Custom
 * Chipset milestone fills a slot that already exists rather than
 * inventing one (Manifest Sec 7.2 - the order is not a comment).
 *
 * The arbiter test is deliberately NOT here: whether a pending access
 * may be granted at the CCK just entered is the caller's step (3), and
 * an idle elapse has nothing pending to test.
 */
static am_status_t enter_one_cck(am_bus_t *bus)
{
    am_status_t status;

    status = am_timing_tick(bus->timing);
    if (status != AM_OK) {
        return status;
    }
    return am_chipset_tick(bus->chipset, bus->timing);
}

/*
 * Pays the outstanding cycle debt one colour clock at a time,
 * decrementing only after a clock has actually been consumed - so a
 * participant that fails mid-settle leaves the REMAINING debt
 * outstanding rather than silently forgiving it.
 */
static am_status_t settle_debt(am_bus_t *bus)
{
    am_status_t status;

    while (bus->cycle_cck_debt > 0u) {
        status = enter_one_cck(bus);
        if (status != AM_OK) {
            return status;
        }
        bus->cycle_cck_debt--;
    }
    return AM_OK;
}

/*
 * The eligibility rule, in one place: a slot is CPU-eligible if and
 * only if hpos is EVEN (H-3, read from Figure 6-9's structure - see
 * am_bus.h). A plain, non-fallible internal function, in the same shape
 * and for the same reason as am_timing.c's own line-length helper.
 */
static int cpu_slot_is_eligible(const am_bus_t *bus)
{
    return (bus->timing->hpos & 1u) == 0u;
}

am_status_t am_bus_init(am_bus_t *bus, struct am_timing *timing,
                        struct am_chipset *chipset)
{
    if (bus == NULL || timing == NULL || chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * The precondition check precedes the zeroing deliberately, exactly
     * as am_timing_init's own range check does: a rejected init must
     * leave the caller's struct genuinely untouched, not
     * zeroed-then-rejected.
     */
    if (!timing->initialized || !chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    memset(bus, 0, sizeof(*bus));
    bus->timing = timing;
    bus->chipset = chipset;
    bus->initialized = 1;
    return AM_OK;
}

am_status_t am_bus_reset(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * Bookkeeping only. `timing` and `chipset` are deliberately NOT
     * cleared: wiring is identity, not state (ADR-0015 Decision 8), and
     * a machine that lost its wiring on reset would have to be re-wired
     * by someone - which would put a second wiring site into the
     * codebase and break Decision 1's structural rule.
     */
    bus->cpu_word_cycles = 0u;
    bus->cycle_cck_debt = 0u;
    /*
     * R0353: the sample history goes with the bookkeeping. After a
     * reset no level has been presented yet, so the first level the
     * poll sees is always a genuine edge - which is the behaviour a
     * machine coming out of reset must have.
     */
    bus->prev_ipl = 0u;
    return AM_OK;
}

am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls)
{
    am_status_t status;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (width != AM_BUS_WIDTH_BYTE && width != AM_BUS_WIDTH_WORD) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (cls != AM_BUS_ACCESS_ARBITRATED && cls != AM_BUS_ACCESS_UNCONDITIONED) {
        return AM_ERROR_INVALID_ARGUMENT; /* validated as width is - never
                                           * defaulted or clamped (ADR-0016 D3/C7) */
    }
    /*
     * Carried, not consulted - see am_bus.h. Marked used explicitly so
     * that the day a trace hook or a region decode arrives, it attaches
     * to parameters that are already here rather than to a signature
     * change rippling through every accessor.
     */
    (void)address;
    (void)is_write;

    /* ALL validation is complete: from here on machine time may move,
     * and every path below either grants or reports a real failure. */

    /* (2) of the deferred-elapse model: the previous grant's own two
     * CCK are consumed before this access is tested against a slot. */
    status = settle_debt(bus);
    if (status != AM_OK) {
        return status;
    }

    /*
     * (3): the pending access is tested first against the CCK the
     * machine is ALREADY at - its start CCK, whose participants' state
     * is current by construction. Each denial costs exactly one CCK,
     * entered through the same (1)-(2) order.
     *
     * R0356 (ADR-0016 Decision 3): the eligibility test is what the
     * access class selects, and it is ALL it selects. An UNCONDITIONED
     * cycle - ROM, CIA, placeholder devices, unmapped space - never
     * contended for the chip bus on real hardware, so it proceeds
     * straight to its grant; the grant itself (the debt, the transfer
     * point, the cpu_word_cycles accounting) is identical for both
     * classes, per U5's double-charge argument in am_bus.h.
     */
    if (cls == AM_BUS_ACCESS_ARBITRATED) {
        while (!cpu_slot_is_eligible(bus)) {
            status = enter_one_cck(bus);
            if (status != AM_OK) {
                return status;
            }
        }
    }

    /*
     * Granted. The caller performs its own transfer immediately, at
     * this CCK; the cycle's two colour clocks become debt, paid before
     * anything can observe the machine again.
     */
    bus->cpu_word_cycles++;
    bus->cycle_cck_debt = (uint8_t)AM_BUS_CYCLE_CCK;
    return AM_OK;
}

am_status_t am_bus_settle(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return settle_debt(bus);
}

am_status_t am_bus_elapse(am_bus_t *bus, uint32_t cck)
{
    am_status_t status;
    uint32_t i;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    for (i = 0u; i < cck; i++) {
        status = enter_one_cck(bus);
        if (status != AM_OK) {
            return status;
        }
    }
    return AM_OK;
}

am_status_t am_bus_instruction_boundary(am_bus_t *bus, uint16_t published_n)
{
    am_status_t status;
    uint32_t documented_cck;
    uint32_t granted_cck;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* The last granted cycle finishes before the remainder is measured
     * against it. */
    status = am_bus_settle(bus);
    if (status != AM_OK) {
        return status;
    }

    /*
     * ADR-0015 Decision 5(ii). The refusal is the whole point: n/2 on
     * an odd n would silently discard half a colour clock, and half a
     * colour clock of drift per instruction is exactly the kind of
     * invisible error this project exists to not have.
     */
    if ((published_n & 1u) != 0u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    documented_cck = (uint32_t)published_n / 2u;
    granted_cck = (uint32_t)bus->cpu_word_cycles * AM_BUS_CYCLE_CCK;

    if (documented_cck > granted_cck) {
        status = am_bus_elapse(bus, documented_cck - granted_cck);
        if (status != AM_OK) {
            return status;
        }
    }
    /*
     * else: convention X-C6. The granted bus time already meets or
     * exceeds the published cost, so nothing further is charged and the
     * total stands at the time actually granted. Reachable only for a
     * Group-0-consumed execution with a deep effective address, whose
     * pre-fault cycles the sources do not document (hypothesis H-8);
     * the invariant 4*(r+w) <= n over every published cell is what
     * makes that the only reachable case.
     */

    bus->cpu_word_cycles = 0u;
    return AM_OK;
}
