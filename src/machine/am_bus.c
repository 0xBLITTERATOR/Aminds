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
    /*
     * R0396: the parity rule has ONE spelling now. R0395 added
     * am_chipset_slot_is_cpu_eligible so the chipset and the bus would
     * agree on one definition, and left this local copy behind - which
     * made that claim false. AM_SLOT_CPU_ELIGIBLE is the shared
     * definition; it is a macro rather than a cross-module call because
     * this predicate sits inside the denial loop, the hottest path in
     * the machine, and a call per iteration is a real cost on the
     * bare-metal target.
     */
    return AM_SLOT_CPU_ELIGIBLE(bus->timing->hpos);
}

/*
 * R0396 - the trace hook. Called ONLY behind `bus->trace != NULL`, so
 * a machine with tracing off never reaches it and never pays for it.
 */
static void trace_record(am_bus_t *bus, uint8_t kind, uint32_t address,
                         uint16_t waits, uint16_t published_n,
                         uint8_t is_write, uint8_t width, uint8_t cls)
{
    am_bus_trace_t *tr = bus->trace;
    am_bus_trace_record_t *rec;

    if (tr->count >= tr->capacity) {
        tr->dropped++;   /* counted, never silent - R0387 S-5 */
        return;
    }
    rec = &tr->records[tr->count];
    rec->cck = bus->timing->cck;
    rec->address = address;
    rec->waits = waits;
    rec->published_n = published_n;
    rec->kind = kind;
    rec->is_write = is_write;
    rec->width = width;
    rec->cls = cls;
    rec->reserved = 0u;  /* explicit: two traces are compared byte-wise */
    tr->count++;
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
    /*
     * R0407 (ADR-0023 Decision 4, re-attempt condition 9): and so does
     * the connector's own drive. am_machine_reset returns the model to
     * POWER-ON POSTURE, and a held external interrupt is not modelled
     * state that survives it - a test that wants a held line after a
     * reset drives the field again, deliberately. Note the asymmetry
     * with am_chipset_reset, which does NOT touch this field: the
     * chipset has no claim to the connector, and the RESET instruction
     * therefore leaves it alone while a machine reset clears it. Two
     * questions, two answers, both decided rather than inherited.
     *
     * am_bus_init needs no line of its own: it memsets the whole struct,
     * exactly as it does for prev_ipl.
     */
    bus->external_ipl = 0u;
    return AM_OK;
}

am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls)
{
    am_status_t status;
    uint16_t waits = 0u;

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
    /* R0396: that day arrived. `address` and `is_write` are consulted
     * by the trace hook below, exactly as this comment anticipated -
     * and no signature had to change to get them. */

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
            waits++;   /* what H-3 is a hypothesis ABOUT */
        }
    }

    /*
     * Granted. The caller performs its own transfer immediately, at
     * this CCK; the cycle's two colour clocks become debt, paid before
     * anything can observe the machine again.
     */
    bus->cpu_word_cycles++;
    bus->cycle_cck_debt = (uint8_t)AM_BUS_CYCLE_CCK;
    /*
     * R0396. Recorded AT the grant, before the two CCK become debt, so
     * `cck` is the machine time the transfer happens at rather than the
     * time the next observer would see. One predictable branch when
     * tracing is off.
     */
    if (bus->trace != NULL) {
        trace_record(bus, (uint8_t)AM_BUS_TRACE_CYCLE, address, waits, 0u,
                     (uint8_t)(is_write ? 1 : 0), (uint8_t)width, (uint8_t)cls);
    }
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

am_status_t am_bus_trace_attach(am_bus_t *bus, am_bus_trace_t *trace,
                                am_bus_trace_record_t *storage,
                                uint32_t capacity)
{
    if (bus == NULL || trace == NULL || storage == NULL || capacity == 0u) {
        /* A trace with nowhere to write is refused, not accepted and
         * then silently dropping everything. */
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    trace->records = storage;
    trace->capacity = capacity;
    trace->count = 0u;
    trace->dropped = 0u;   /* an attach always starts a FRESH trace */
    bus->trace = trace;
    return AM_OK;
}

am_status_t am_bus_trace_detach(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    bus->trace = NULL;   /* the trace keeps whatever it recorded */
    return AM_OK;
}

am_status_t am_bus_trace_compare(const am_bus_trace_t *a,
                                 const am_bus_trace_t *b,
                                 am_bus_trace_divergence_t *out)
{
    uint32_t i;
    uint32_t shorter;

    if (a == NULL || b == NULL || out == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    out->diverged = 0;
    out->index = 0u;
    out->field = NULL;

    /*
     * A trace that DROPPED records is not compared as if it were
     * complete. Reporting "identical up to record N" about a trace that
     * silently stopped recording at N would be the exact failure R0387
     * found in the vector runner, and it is refused here by design.
     */
    if (a->dropped != 0u || b->dropped != 0u) {
        out->diverged = 1;
        out->index = (a->dropped != 0u) ? a->count : b->count;
        out->field = "trace incomplete: records were dropped";
        return AM_OK;
    }

    shorter = (a->count < b->count) ? a->count : b->count;
    for (i = 0u; i < shorter; i++) {
        const am_bus_trace_record_t *ra = &a->records[i];
        const am_bus_trace_record_t *rb = &b->records[i];
        const char *field = NULL;

        /* Named fields, in the order a reader would want them: what
         * kind of event, then where, then when, then how long it
         * waited. "Record 4013 differs" is not actionable; this is. */
        if (ra->kind != rb->kind)                     { field = "kind"; }
        else if (ra->address != rb->address)          { field = "address"; }
        else if (ra->is_write != rb->is_write)        { field = "direction"; }
        else if (ra->width != rb->width)              { field = "width"; }
        else if (ra->cls != rb->cls)                  { field = "access class"; }
        else if (ra->cck != rb->cck)                  { field = "cck"; }
        else if (ra->waits != rb->waits)              { field = "waits"; }
        else if (ra->published_n != rb->published_n)  { field = "published n"; }
        else if (ra->reserved != rb->reserved)        { field = "reserved (must be 0)"; }

        if (field != NULL) {
            out->diverged = 1;
            out->index = i;
            out->field = field;
            return AM_OK;
        }
    }
    if (a->count != b->count) {
        out->diverged = 1;
        out->index = shorter;
        out->field = "length: one trace ran out while the other continued";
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

    /*
     * R0396 - the boundary marker, recorded AFTER the remainder is
     * charged so its cck is the instruction's true end. Without these a
     * divergence report could say "the 4013th cycle differs" but not
     * which instruction contained it, and locating a divergence is the
     * entire point of a comparison mode.
     */
    if (bus->trace != NULL) {
        trace_record(bus, (uint8_t)AM_BUS_TRACE_BOUNDARY, 0u, 0u, published_n,
                     0u, 0u, 0u);
    }

    bus->cpu_word_cycles = 0u;
    return AM_OK;
}
