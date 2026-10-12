/* PROTOTYPE (scratch): the shape of the K and forced-wait wrappers: a loop of am_cores_worker_step with a CNTPCT_EL0 read before each call
 * (the forced-wait delay's clock; the K bracket's PMU pair is not prototyped - core 1's PMU has never been programmed, F-K). */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
static inline uint64_t rd_cntpct(void) { uint64_t v; __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory"); return v; }
static uint32_t g_lfsr = 0xACE1u;
static uint32_t lfsr_next(void) { g_lfsr = (g_lfsr >> 1) ^ (uint32_t)(-(int32_t)(g_lfsr & 1u) & 0xD0000001u); return g_lfsr; }
volatile uint64_t g_proto_ticks;
void smp_den_worker_main(am_cores_t *c)
{
    for (;;) {
        uint64_t d = lfsr_next() % 4697u, t = rd_cntpct();
        while (rd_cntpct() - t < d) { }
        if (am_cores_worker_step(c) == 0u) {
            break;
        }
        g_proto_ticks++;
    }
}
