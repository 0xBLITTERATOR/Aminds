#define _POSIX_C_SOURCE 199309L
/*
 * R0396 - what does the bus trace hook cost when it is OFF?
 *
 * The instrument's contract says "zero cost when off". That is a claim
 * about a branch, and a claim about a branch is measurable, so it is
 * measured rather than asserted - the same discipline
 * bench_dispatch_cost applied to ADR-0018's index.
 *
 * The honest limit of this benchmark, stated because it matters: it
 * cannot produce a before/after against the pre-R0396 tree, because
 * that tree no longer exists in this build. What it CAN do is compare
 * tracing off against tracing on over an identical workload, and show
 * the off path against the cost of the work it sits inside. If the off
 * path is indistinguishable from the surrounding work, the branch is
 * doing what it claims.
 *
 * Run: cmake --build build --target bench_trace_hook_cost
 *      ./build/bench_trace_hook_cost
 */
#include <stdio.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"

#define CYCLES 2000000
#define TRACE_CAP 64

static am_machine_t g_machine;
static am_bus_trace_record_t g_storage[TRACE_CAP];
static am_bus_trace_t g_trace;

static double run(int with_trace)
{
    struct timespec t0;
    struct timespec t1;
    long i;

    g_machine.initialized = 0;
    (void)am_machine_init(&g_machine);
    if (with_trace) {
        (void)am_bus_trace_attach(&g_machine.bus, &g_trace, g_storage, TRACE_CAP);
    }

    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (i = 0; i < CYCLES; i++) {
        (void)am_bus_cpu_cycle(&g_machine.bus, 0x00001000u, 0,
                               AM_BUS_WIDTH_WORD, AM_BUS_ACCESS_ARBITRATED, &g_machine.memory);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    return (double)(t1.tv_sec - t0.tv_sec) + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9;
}

int main(void)
{
    double off;
    double on;

    printf("=== R0396 bus trace hook cost, %d bus cycles ===\n\n", CYCLES);

    (void)run(0);                 /* warm the caches; result discarded */
    off = run(0);
    on = run(1);

    printf("  tracing OFF   %.4f s   %.2f ns per bus cycle\n",
           off, off * 1e9 / (double)CYCLES);
    printf("  tracing ON    %.4f s   %.2f ns per bus cycle\n",
           on, on * 1e9 / (double)CYCLES);
    printf("  difference    %+.2f ns per cycle\n",
           (on - off) * 1e9 / (double)CYCLES);
    printf("\n  NOTE: the ON figure fills a %d-record buffer and then counts\n"
           "        drops, so it measures the hook and the drop path, not a\n"
           "        full recording run.\n", TRACE_CAP);
    printf("  trace after the ON run: %u recorded, %u dropped\n",
           (unsigned)g_trace.count, (unsigned)g_trace.dropped);
    return 0;
}
