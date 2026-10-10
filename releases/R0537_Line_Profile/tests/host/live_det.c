/*
 * live_det.c - R0537 (specs/line_profile.md 5.3, LT11 "the machine does not notice", live on the host).
 *
 * The machine's complete barrier-hash stream with the E-LPROF sites ON against OFF. Kickstart 1.3 is read in place (never copied), the
 * board's loop shape (guest_run_kickstart: step, line watch, line barriers, rebase), N fields, and every barrier's hash folded (FNV-1a).
 *   OFF: built without LD_ON, and without AM_LINE_PROFILE for the model: the four macros expand to nothing.
 *   ON : built with LD_ON (smp_lprof.c through its seam is the provider of the four stamp functions: the REAL accounting code) and with
 *        AM_LINE_PROFILE=1 for the model.
 *   LD_CORRUPT (ON only): the positive control - the clock-read seam flips one bit of the machine's cpu.pc at the 5,000th read after the
 *        start, so the comparison can be seen to catch a stamp that writes the machine.
 * The LU13 mutant of mutate_lprof.sh turns the always-on seam hook below into that write: LT11 must then fail.
 *
 * Usage: live_det [fields [rom-path]]      prints "barriers=<n> fold=<hex>" and, ON, "profile: lines n= ro= pr= bad="
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"

static am_machine_t g_m;
static unsigned g_started __attribute__((unused));
static unsigned g_calls __attribute__((unused));
#ifdef LD_CORRUPT
#define LD_SEAM_HOOK() do { if (g_started && ++g_calls == 5000u) { g_m.cpu.pc ^= 2u; } } while (0)
#else
#define LD_SEAM_HOOK() do { } while (0)
#endif

#ifdef LD_ON
#define LP_HOST_SEAM 1
static uint64_t g_now;
static inline uint64_t lp_cyc(void) { uint64_t v = g_now; g_now += 7u; LD_SEAM_HOOK(); return v; }
void uart0_puts(const char *s) { (void)s; }
void uart0_tx_flush(void) {}
uint64_t am_pmu_rpi4_cycles_sync(void) { return 0u; }
#include "smp_lprof.c"
#endif

static uint64_t g_fold = 1469598103934665603ull, g_nb;
static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t li, uint64_t h)
{
    (void)ctx; (void)frame; (void)vpos; (void)li;
    g_fold = (g_fold ^ h) * 1099511628211ull;
    g_nb++;
}

static uint8_t g_rom[262144];

int main(int argc, char **argv)
{
    am_line_t line = { 0 };
    am_line_watch_t w;
    FILE *f;
    unsigned long fields = argc > 1 ? strtoul(argv[1], 0, 10) : 100ul, nf = 0ul;
    const char *rom = argc > 2 ? argv[2] : "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom";

    f = fopen(rom, "rb");
    if (f == NULL || fread(g_rom, 1u, sizeof g_rom, f) != sizeof g_rom) { fprintf(stderr, "cannot read the Kickstart ROM %s\n", rom); return 2; }
    fclose(f);
#ifdef LD_ON
    smp_lprof_calibrate(1);
#endif
    if (am_machine_init(&g_m) != AM_OK) { return 3; }
    line.on_barrier = on_barrier;
    if (am_memory_load_rom(&g_m.memory, g_rom, sizeof g_rom) != AM_OK || am_line_attach(&g_m, &line) != AM_OK || am_machine_reset(&g_m) != AM_OK) { return 4; }
    am_line_watch_init(&w, &g_m);
    g_started = 1u;
    while (nf < fields) {
        unsigned b;

        if (am_machine_step(&g_m) != AM_OK) { return 5; }
        b = am_line_watch_step(&w, &g_m);
        if (b & AM_LINE_WATCH_LINE) {
            if (am_machine_line_barriers(&g_m, &line) != AM_OK) { return 6; }
#ifdef LD_ON
            if (b & AM_LINE_WATCH_FIELD) { smp_lprof_field(0u, 1u); }
#endif
            if (b & AM_LINE_WATCH_FIELD) { nf++; }
            am_line_watch_rebase(&w, &g_m);
        }
    }
    printf("barriers=%llu fold=%016llx\n", (unsigned long long)g_nb, (unsigned long long)g_fold);
#ifdef LD_ON
    printf("profile: lines n=%llu ro=%llu pr=%llu bad=%u\n", (unsigned long long)g_win.cs[0].n, (unsigned long long)g_win.xs.ro, (unsigned long long)g_win.xs.pr, g_lp.bad);
#endif
    return 0;
}
