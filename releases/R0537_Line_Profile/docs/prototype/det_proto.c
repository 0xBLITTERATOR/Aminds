/* R0537 Gate 1 prototype (non-normative): the machine's barrier-hash stream with the E-LPROF sites ON (a host provider, smp_lprof.c through its seam)
 * against OFF. Kickstart 1.3 read in place, the board's loop shape (guest_run_kickstart): step, line watch, line barriers, rebase.
 * Build ON:  gcc ... -DAM_LINE_PROFILE=1 -DDET_ON=1 ...   Build OFF: without them.   Optional -DDET_CORRUPT=1: the provider writes the machine (positive control). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#ifdef DET_ON
#define LP_HOST_SEAM 1
static uint64_t g_now;
static am_machine_t g_m;
#ifdef DET_CORRUPT
static unsigned g_corrupt_calls, g_started;
#define DET_HOOK() do { if (g_started && ++g_corrupt_calls == 5000u) { g_m.cpu.pc ^= 2u; } } while (0)
#else
#define DET_HOOK() do { } while (0)
#endif
static inline uint64_t lp_cyc(void) { uint64_t v = g_now; g_now += 7u; DET_HOOK(); return v; }
void uart0_puts(const char *s) { (void)s; }
void uart0_tx_flush(void) {}
uint64_t am_pmu_rpi4_cycles_sync(void) { return 0; }
#include "smp_lprof.c"
#else
static am_machine_t g_m;
#endif
static uint64_t g_fold = 1469598103934665603ull, g_nb;
static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t li, uint64_t h)
{
    (void)ctx; (void)frame; (void)vpos; (void)li;
    g_fold = (g_fold ^ h) * 1099511628211ull; g_nb++;
}
static uint8_t g_rom[262144];
int main(int argc, char **argv)
{
    am_line_t line = {0}; am_line_watch_t w; FILE *f; unsigned long fields = argc > 1 ? strtoul(argv[1], 0, 10) : 100, nf = 0;
    f = fopen("/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom", "rb"); if (!f || fread(g_rom, 1, sizeof g_rom, f) != sizeof g_rom) return 2; fclose(f);
#ifdef DET_ON
    smp_lprof_calibrate(1);
#endif
    if (am_machine_init(&g_m) != AM_OK) return 3;
    line.on_barrier = on_barrier;
    if (am_memory_load_rom(&g_m.memory, g_rom, sizeof g_rom) != AM_OK || am_line_attach(&g_m, &line) != AM_OK || am_machine_reset(&g_m) != AM_OK) return 4;
    am_line_watch_init(&w, &g_m);
#if defined(DET_ON) && defined(DET_CORRUPT)
    g_started = 1u;
#endif
    while (nf < fields) {
        unsigned b;
        if (am_machine_step(&g_m) != AM_OK) return 5;
        b = am_line_watch_step(&w, &g_m);
        if (b & AM_LINE_WATCH_LINE) {
            if (am_machine_line_barriers(&g_m, &line) != AM_OK) return 6;
#ifdef DET_ON
            if (b & AM_LINE_WATCH_FIELD) { smp_lprof_field(0u, 1u); }
#endif
            if (b & AM_LINE_WATCH_FIELD) nf++;
            am_line_watch_rebase(&w, &g_m);
        }
    }
    printf("barriers=%llu fold=%016llx\n", (unsigned long long)g_nb, (unsigned long long)g_fold);
#ifdef DET_ON
    printf("profile: lines n=%llu ro=%llu pr=%llu bad=%u\n", (unsigned long long)g_win.cs[0].n, (unsigned long long)g_win.xs.ro, (unsigned long long)g_win.xs.pr, g_lp.bad);
#endif
    return 0;
}
