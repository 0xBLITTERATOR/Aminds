/* scratch: the cost of one colour clock of a machine with everything idle (DMA off, CIA timers stopped, audio quiet, Copper off, Blitter idle):
 * a stopped 68000, am_machine_step (one clock per step) vs am_bus_elapse in line-sized chunks (the grant/settle loop's own shape). usage: bench_floor rom fields */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_present.h"
#include "aminds/am_bus.h"
static am_machine_t m; static uint8_t rom[262144]; static am_present_log_t plog; static uint64_t fr; static uint16_t fb[320][912];
static void on_line(void *c, const am_display_line_t *l) { unsigned n = l->units > 912 ? 912 : l->units; (void)c; if (l->vpos < 320) memcpy(fb[l->vpos], l->colour, n * 2); }
static void on_frame(void *c) { (void)c; fr++; }
static void on_sample(void *c, int16_t l, int16_t r) { (void)c; (void)l; (void)r; }
static double now_ms(void) { struct timespec ts; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts); return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6; }
int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); uint32_t fields = (uint32_t)atol(argv[2]); am_display_sink_t ds; am_audio_sink_t as; double t0; uint64_t n = 0;
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    am_machine_init(&m); am_memory_load_rom(&m.memory, rom, sizeof rom); am_machine_reset(&m);
    memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame; am_machine_attach_display_sink(&m, &ds);
    memset(&as, 0, sizeof as); as.on_sample = on_sample; am_machine_attach_audio_sink(&m, &as); am_machine_present_start(&m, &plog);
    m.cpu.stopped = 1;
    t0 = now_ms();
    while (fr < fields) { if (am_machine_step(&m) != AM_OK) { printf("fail\n"); return 1; } n++; }
    { double t = now_ms() - t0; printf("stopped-CPU step loop: %llu clocks, %.1f ms, %.2f ns per clock (one am_machine_step per clock)\n", (unsigned long long)n, t, t * 1e6 / n); }
    fr = 0; n = 0; t0 = now_ms();
    while (fr < fields) { if (am_bus_elapse(&m.bus, 2u, &m.memory) != AM_OK) { printf("fail2\n"); return 1; } n += 2; if ((n % 2270u) == 0u) am_bus_present(&m.bus); }
    { double t = now_ms() - t0; printf("am_bus_elapse(2) loop: %llu clocks, %.1f ms, %.2f ns per clock\n", (unsigned long long)n, t, t * 1e6 / n); }
    return 0;
}
