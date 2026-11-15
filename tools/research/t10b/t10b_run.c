/*
 * t10b_run.c - research t10b (Roadmap section 6; no release, nothing merged). The machine in the board's shipped posture as R0559's
 * bus_trace_r0559.c drives it (am_machine_step loop, display and audio sinks attached with trivial bodies, the presentation log started,
 * the keyboard and pointing models bound and ticked per field); the Kickstart ROM and the diskette are read in place, no byte of either
 * is printed or stored.
 *
 * usage: t10b_run <rom> <adf> <fields> [<mark_field> <mark_vpos> <nlines>]
 *   With the mark: when field <mark_field> (1-based, counted as bus_trace_r0559 counts) reaches vpos <mark_vpos> the process raises
 *   SIGSTOP (the tracer, t10b_trace, starts single-stepping there) and raises SIGSTOP again <nlines> line starts later (the tracer stops
 *   there). Without a tracer the two stops are harmless only under a job-control shell; run it under t10b_trace.
 *   Per field it prints: F <n> steps=<am_machine_step calls in the field> vpos-lines=<line starts seen>.
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_present.h"

static am_machine_t g_m;
static am_disk_medium_t g_med;
static uint8_t g_rom[262144];
static am_present_log_t g_plog;
static am_kbd_model_t g_kbd;
static am_pointing_model_t g_ptr;
static uint64_t g_field_done, g_nsamp;

static void on_line(void *c, const am_display_line_t *l) { (void)c; (void)l; }
static void on_frame(void *c) { (void)c; g_field_done = 1u; }
static void on_sample(void *c, int16_t l, int16_t r) { (void)c; (void)l; (void)r; g_nsamp++; }

int main(int argc, char **argv)
{
    FILE *f;
    uint32_t fields, field = 0u, mf = 0u, mv = 0u, nl = 0u, seen = 0u;
    int armed = 0, tracing = 0;
    unsigned prev_v;
    am_display_sink_t ds;
    am_audio_sink_t as;
    uint64_t steps = 0u;

    if (argc < 4) { fprintf(stderr, "usage: %s <rom> <adf> <fields> [<mark_field> <mark_vpos> <nlines>]\n", argv[0]); return 2; }
    f = fopen(argv[1], "rb");
    if (f == NULL || fread(g_rom, 1, sizeof g_rom, f) != sizeof g_rom) { return 2; }
    fclose(f);
    f = fopen(argv[2], "rb");
    if (f == NULL || fread(g_med.bytes, 1, sizeof g_med.bytes, f) != sizeof g_med.bytes) { return 2; }
    fclose(f);
    fields = (uint32_t)strtoul(argv[3], NULL, 10);
    if (argc >= 7) { mf = (uint32_t)strtoul(argv[4], NULL, 10); mv = (uint32_t)strtoul(argv[5], NULL, 10); nl = (uint32_t)strtoul(argv[6], NULL, 10); armed = 1; }
    if (am_machine_init(&g_m) != AM_OK) { return 3; }
    if (am_memory_load_rom(&g_m.memory, g_rom, sizeof g_rom) != AM_OK) { return 3; }
    if (am_machine_reset(&g_m) != AM_OK) { return 3; }
    if (am_machine_disk_insert(&g_m, &g_med) != AM_OK) { return 3; }
    am_kbd_model_init(&g_kbd); am_kbd_bind(&g_kbd, &g_m.chipset.cia_a);
    am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame; (void)am_machine_attach_display_sink(&g_m, &ds);
    memset(&as, 0, sizeof as); as.on_sample = on_sample; (void)am_machine_attach_audio_sink(&g_m, &as);
    (void)am_machine_present_start(&g_m, &g_plog);
    prev_v = g_m.timing.vpos;
    while (field < fields) {
        if (am_machine_step(&g_m) != AM_OK) { printf("step failed at field %u\n", field); return 4; }
        steps++;
        if (g_m.timing.vpos != prev_v) {
            prev_v = g_m.timing.vpos;
            if (armed && field + 1u == mf && !tracing && prev_v == mv) { tracing = 1; seen = 0u; fflush(stdout); raise(SIGSTOP); }
            else if (tracing && ++seen == nl) { tracing = 0; armed = 0; raise(SIGSTOP); }
        }
        if (g_field_done) {
            g_field_done = 0u; field++;
            printf("F %u steps=%llu dmacon=%04x q=%02x per=%u,%u,%u,%u\n", field, (unsigned long long)steps, g_m.chipset.dmacon, g_m.chipset.aud_quiet,
                   g_m.chipset.aud_per[0], g_m.chipset.aud_per[1], g_m.chipset.aud_per[2], g_m.chipset.aud_per[3]);
            steps = 0u;
            am_kbd_model_tick(&g_kbd, 20000u); am_pointing_model_field(&g_ptr);
        }
    }
    printf("TOTAL fields %u samples %llu\n", fields, (unsigned long long)g_nsamp);
    return 0;
}
