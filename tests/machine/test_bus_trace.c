/*
 * R0396 - the bus trace instrument.
 *
 * What is asserted here is not "it records things" but the four
 * properties the instrument is only useful if it has: off by default,
 * deterministic, honest about dropping, and able to say WHERE two runs
 * diverge rather than merely that they do.
 */
#include <stdio.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"

static int g_failures = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (cond) { printf("  [PASS] %s\n", (msg)); }                         \
        else { printf("  [FAIL] %s\n", (msg)); g_failures++; }                \
    } while (0)

#define CAP 256
static am_bus_trace_record_t g_rec_a[CAP];
static am_bus_trace_record_t g_rec_b[CAP];

static void drive(am_machine_t *m, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        (void)am_bus_cpu_cycle(&m->bus, (uint32_t)(0x1000 + i * 2), (i & 1),
                               AM_BUS_WIDTH_WORD, AM_BUS_ACCESS_ARBITRATED, &m->memory);
    }
    (void)am_bus_instruction_boundary(&m->bus, 20u, &m->memory);
}

static void test_the_record_is_byte_comparable(void)
{
    am_bus_trace_record_t r;

    printf("test_the_record_is_byte_comparable\n");
    CHECK(sizeof(am_bus_trace_record_t) == 24u,
          "a record is exactly 24 bytes - laid out with no implicit padding, so "
          "two traces compared byte-for-byte give a meaningful answer");
    memset(&r, 0xFF, sizeof(r));
    r.e_wait = 0u;
    r.steal_wait = 0u;
    /*
     * R0410 (ADR-0026 Decision 3, declared in that ADR's Amends record)
     * - THE ONE TEST-SEMANTICS CHANGE OF THAT RELEASE, and it is named
     * there rather than discovered here. This assertion used to read
     * `r.reserved == 0` and to say "the reserved half-word exists and is
     * settable to zero". There is no reserved half-word any more:
     * `steal_wait` - the colour clocks a cycle spent denied by bitplane
     * theft - consumed exactly the one uint16_t R0408's own split left
     * over. The record still does not grow, which is the property that
     * actually mattered and which the size assertion above still holds
     * everyone to.
     *
     * R0408's original note is kept, because its argument is the reason
     * this field could be added at all: the E wait came OUT of this
     * record's old 32-bit reserved word - a sibling uint16_t beside a
     * uint16_t reserved half - rather than being added to the end of the
     * struct. The size assertion above is what makes that a contract
     * instead of an intention: growing the record would have changed the
     * byte-comparison determinism contract every trace comparison in
     * this file rests on.
     */
    CHECK(r.steal_wait == 0u,
          "*** the last reserved half-word is GONE, spent on steal_wait - the "
          "bitplane-theft counter R0410 needed - and the record is STILL 24 bytes, "
          "so two traces are still comparable byte-for-byte");
    CHECK(r.e_wait == 0u,
          "*** and the E wait still sits beside it in the same 32 bits the reserved "
          "word used to occupy - two siblings now, no reserve left, which is a "
          "decision the next field to want space has to make openly");
}

static void test_tracing_is_off_by_default(void)
{
    am_machine_t m = {0};

    printf("test_tracing_is_off_by_default\n");
    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(m.bus.trace == NULL,
          "*** a freshly composed machine is NOT tracing - which is why every "
          "suite written before R0396 still runs in exactly its old configuration");
    drive(&m, 4);
    CHECK(m.bus.trace == NULL, "and driving it does not turn tracing on");
}

static void test_attach_refuses_a_trace_with_nowhere_to_write(void)
{
    am_machine_t m = {0};
    am_bus_trace_t tr;

    printf("test_attach_refuses_a_trace_with_nowhere_to_write\n");
    (void)am_machine_init(&m);
    CHECK(am_bus_trace_attach(&m.bus, &tr, g_rec_a, 0u) == AM_ERROR_INVALID_ARGUMENT,
          "*** a zero capacity is REFUSED, not accepted and then silently dropping "
          "every record");
    CHECK(am_bus_trace_attach(&m.bus, &tr, NULL, CAP) == AM_ERROR_INVALID_ARGUMENT,
          "so is NULL storage");
    CHECK(m.bus.trace == NULL, "and a refused attach leaves tracing off");
}

static void test_a_trace_records_cycles_and_boundaries(void)
{
    am_machine_t m = {0};
    am_bus_trace_t tr;
    uint32_t cycles = 0u;
    uint32_t boundaries = 0u;
    uint32_t i;

    printf("test_a_trace_records_cycles_and_boundaries\n");
    (void)am_machine_init(&m);
    CHECK(am_bus_trace_attach(&m.bus, &tr, g_rec_a, CAP) == AM_OK, "attach succeeds");
    drive(&m, 6);

    for (i = 0u; i < tr.count; i++) {
        if (tr.records[i].kind == (uint8_t)AM_BUS_TRACE_CYCLE) { cycles++; }
        if (tr.records[i].kind == (uint8_t)AM_BUS_TRACE_BOUNDARY) { boundaries++; }
    }
    CHECK(cycles == 6u, "six granted bus cycles produced six CYCLE records");
    CHECK(boundaries == 1u,
          "*** and the instruction boundary is IN the stream - without it a "
          "divergence report could name a cycle but not the instruction holding it");
    CHECK(tr.dropped == 0u, "nothing was dropped");
    CHECK(tr.records[0].address == 0x1000u && tr.records[1].address == 0x1002u,
          "addresses are recorded, and in order");
    CHECK(tr.records[0].is_write == 0u && tr.records[1].is_write == 1u,
          "so is the direction");
}

/*
 * H-3 is a hypothesis about EXACTLY this number. A trace that did not
 * record it could never settle the thing the instrument exists for.
 */
static void test_the_wait_count_is_recorded(void)
{
    am_machine_t m = {0};
    am_bus_trace_t tr;
    uint32_t i;
    int saw_a_wait = 0;
    int saw_no_wait = 0;

    printf("test_the_wait_count_is_recorded\n");
    (void)am_machine_init(&m);
    (void)am_bus_trace_attach(&m.bus, &tr, g_rec_a, CAP);
    for (i = 0u; i < 20u; i++) {
        (void)am_bus_cpu_cycle(&m.bus, 0x2000u, 0, AM_BUS_WIDTH_WORD,
                               AM_BUS_ACCESS_ARBITRATED, &m.memory);
        (void)am_bus_elapse(&m.bus, i & 1u, &m.memory); /* deliberately mis-phase some */
    }
    for (i = 0u; i < tr.count; i++) {
        if (tr.records[i].kind != (uint8_t)AM_BUS_TRACE_CYCLE) { continue; }
        if (tr.records[i].waits > 0u) { saw_a_wait = 1; }
        if (tr.records[i].waits == 0u) { saw_no_wait = 1; }
    }
    CHECK(saw_no_wait == 1, "an in-phase access records zero waits");
    CHECK(saw_a_wait == 0,
          "*** and an access issued from an odd slot records zero waits too - R0506 "
          "retired H-3's mis-phase: the 68000 takes the first open slot of either "
          "parity, and `waits` stays 0 on an uncontended bus (the field remains, as "
          "the instrument's history and for a future owner)");
}

static void test_dropping_is_counted_and_poisons_a_comparison(void)
{
    am_machine_t m = {0};
    am_bus_trace_t small;
    am_bus_trace_t full;
    am_bus_trace_divergence_t d;

    printf("test_dropping_is_counted_and_poisons_a_comparison\n");
    (void)am_machine_init(&m);
    (void)am_bus_trace_attach(&m.bus, &small, g_rec_a, 4u);
    drive(&m, 10);
    CHECK(small.count == 4u && small.dropped > 0u,
          "a buffer that ran out COUNTS what it lost - it never just stops");

    memset(&full, 0, sizeof(full));
    full.records = g_rec_b;
    full.capacity = CAP;
    full.count = 4u;
    memcpy(g_rec_b, g_rec_a, 4u * sizeof(am_bus_trace_record_t));
    CHECK(am_bus_trace_compare(&small, &full, &d) == AM_OK, "compare returns AM_OK");
    CHECK(d.diverged == 1 && d.field != NULL,
          "*** and an incomplete trace DIVERGES rather than comparing equal to its "
          "own prefix. Saying 'identical' about a trace that silently stopped is "
          "the exact failure R0387 found in the vector runner");
}

static void test_two_identical_runs_produce_identical_traces(void)
{
    am_machine_t a = {0};
    am_machine_t b = {0};
    am_bus_trace_t ta;
    am_bus_trace_t tb;
    am_bus_trace_divergence_t d;

    printf("test_two_identical_runs_produce_identical_traces\n");
    (void)am_machine_init(&a);
    (void)am_machine_init(&b);
    (void)am_bus_trace_attach(&a.bus, &ta, g_rec_a, CAP);
    (void)am_bus_trace_attach(&b.bus, &tb, g_rec_b, CAP);
    drive(&a, 12);
    drive(&b, 12);

    CHECK(ta.count == tb.count && ta.count > 0u, "both runs recorded the same amount");
    CHECK(memcmp(ta.records, tb.records, ta.count * sizeof(am_bus_trace_record_t)) == 0,
          "*** the two traces are identical BYTE FOR BYTE - the property that makes "
          "a reference trace usable as a reference at all");
    (void)am_bus_trace_compare(&ta, &tb, &d);
    CHECK(d.diverged == 0, "and compare agrees they do not diverge");
}

static void test_compare_names_the_field_that_differs(void)
{
    am_bus_trace_t ta;
    am_bus_trace_t tb;
    am_bus_trace_divergence_t d;

    printf("test_compare_names_the_field_that_differs\n");
    memset(g_rec_a, 0, sizeof(g_rec_a));
    memset(g_rec_b, 0, sizeof(g_rec_b));
    ta.records = g_rec_a; ta.capacity = CAP; ta.count = 3u; ta.dropped = 0u;
    tb.records = g_rec_b; tb.capacity = CAP; tb.count = 3u; tb.dropped = 0u;
    g_rec_b[2].waits = 1u;

    (void)am_bus_trace_compare(&ta, &tb, &d);
    CHECK(d.diverged == 1 && d.index == 2u,
          "compare finds the FIRST differing record, not just that one exists");
    CHECK(d.field != NULL && strcmp(d.field, "waits") == 0,
          "*** and NAMES the field - 'record 2 differs' is not something a person "
          "can act on; 'record 2, waits' is");

    g_rec_b[2].waits = 0u;
    tb.count = 2u;
    (void)am_bus_trace_compare(&ta, &tb, &d);
    CHECK(d.diverged == 1 && d.index == 2u && d.field != NULL,
          "a length mismatch with a common prefix reports where the shorter ran out");
}

int main(void)
{
    printf("=== Aminds R0396 - the bus trace instrument ===\n\n");
    test_the_record_is_byte_comparable();
    test_tracing_is_off_by_default();
    test_attach_refuses_a_trace_with_nowhere_to_write();
    test_a_trace_records_cycles_and_boundaries();
    test_the_wait_count_is_recorded();
    test_dropping_is_counted_and_poisons_a_comparison();
    test_two_identical_runs_produce_identical_traces();
    test_compare_names_the_field_that_differs();
    printf("\n=== RESULT: %s ===\n", g_failures == 0 ? "ALL CHECKS PASSED" : "FAILURES");
    return g_failures == 0 ? 0 : 1;
}
