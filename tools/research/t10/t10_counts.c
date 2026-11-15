/*
 * bus_trace_r0559.c - R0559 T5's per-cycle bus trace and end-state digest (ADR-0041 Amendment A1 D8 T5, RATIFIED 2026-11-15; R0545 Q6:
 * the per-cycle bus trace is a mandatory proof). Adapted from R0545's bench harness (releases/R0545_Bus_CIA_Research/tools/bench_bus.c,
 * read, not modified): the machine in the board's shipped posture - am_machine_step loop, display and audio sinks attached with trivial
 * bodies, the presentation log started, the keyboard and pointing models bound and ticked per field, no line or barrier hashing - the
 * Kickstart ROM and the diskette read in place (no byte of either is printed or stored).
 *
 *   -t  the per-cycle bus trace (ADR-0064 D5, am_bus_trace_attach): every granted CPU bus cycle's record (cck, address, waits, kind,
 *       class, e_wait, steal_wait) folded into an FNV-1a 64 digest, drained after every step; the trace is blind to audio DMA (ADR-0041
 *       D4's re-labelling), which is why it is a non-interference check here and the per-line hash and T2 carry the audio;
 *   -d  the rows and the audio samples folded into a stream digest;
 *   the END-STATE digest is printed in every mode: the CPU's registers, cck, INTREQ/INTENA/DMACON, both CIAs' timers and ICR data, the
 *       four EXACT audio period counters (through am_chipset_aud_percnt; with R0559_PRE_A1, the unchanged machine's field) and the
 *       four channel states.
 * One source, built against the unchanged machine (-DR0559_PRE_A1) and against the candidate; equal digests are the proof.
 * usage: bus_trace_r0559 <rom> <adf> <fields> [-t | -d]
 */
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
#include "aminds/am_bus.h"

#if 0
#define EXACT(c) (g_m.chipset.aud_percnt[(c)])
#else
#define EXACT(c) am_chipset_aud_percnt(&g_m.chipset, (c))
#endif

extern unsigned long long t10_c[16];
static unsigned long long t10_prev[16], t10_lp[16]; static int t10_lines;
static am_machine_t g_m;
static am_disk_medium_t g_med;
static uint8_t g_rom[262144];
static am_present_log_t g_plog;
static am_kbd_model_t g_kbd;
static am_pointing_model_t g_ptr;
static uint64_t g_fieldno, g_field_done, g_nsamp, g_dig = 1469598103934665603ULL, g_tdig = 1469598103934665603ULL, g_nrec;
static int g_want_dig, g_want_trace;
static am_bus_trace_record_t g_trec[4096];
static am_bus_trace_t g_tr;

static uint64_t h64(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    while (n--) { h = (h ^ *b++) * 1099511628211ULL; }
    return h;
}
static void drain_trace(void)
{
    uint32_t k;
    for (k = 0u; k < g_tr.count; k++) { g_tdig = h64(g_tdig, &g_trec[k], sizeof g_trec[k]); }
    g_nrec += g_tr.count;
    g_tr.count = 0u;
}
static void on_line(void *c, const am_display_line_t *l)
{
    (void)c;
    if (g_want_dig == 2) {
        unsigned k; unsigned long long d[16];
        for (k = 0; k < 16; k++) { d[k] = t10_c[k] - t10_lp[k]; t10_lp[k] = t10_c[k]; }
        printf("L f=%llu v=%u skip=%llu eval=%llu slot=%llu h0=%llu notout=%llu cnt0=%llu aw=%llu dw=%llu pay=%llu exact_ev_out_win=%llu st=%u%u%u%u q=%02x\n",
               (unsigned long long)g_fieldno, (unsigned)l->vpos, d[2], d[3], d[7], d[5], d[10], d[11], d[8], d[9], d[4], d[13],
               g_m.chipset.aud_state[0], g_m.chipset.aud_state[1], g_m.chipset.aud_state[2], g_m.chipset.aud_state[3], g_m.chipset.aud_quiet);
    }
    if (g_want_dig == 1) {
        uint16_t v = l->vpos;
        g_dig = h64(g_dig, &v, sizeof v);
        g_dig = h64(g_dig, l->colour, (size_t)l->units * 2u);
    }
}
static void on_frame(void *c) { (void)c; g_field_done = 1u; }
static void on_sample(void *c, int16_t l, int16_t r)
{
    (void)c;
    g_nsamp++;
    if (g_want_dig) { g_dig = h64(g_dig, &l, sizeof l); g_dig = h64(g_dig, &r, sizeof r); }
}

int main(int argc, char **argv)
{
    FILE *f;
    uint32_t fields, field = 0u;
    am_display_sink_t ds;
    am_audio_sink_t as;
    uint64_t steps = 0u, h = 1469598103934665603ULL;
    unsigned q;

    if (argc < 4) { fprintf(stderr, "usage: %s <rom> <adf> <fields> [-t | -d]\n", argv[0]); return 2; }
    f = fopen(argv[1], "rb");
    if (f == NULL || fread(g_rom, 1, sizeof g_rom, f) != sizeof g_rom) { return 2; }
    fclose(f);
    f = fopen(argv[2], "rb");
    if (f == NULL || fread(g_med.bytes, 1, sizeof g_med.bytes, f) != sizeof g_med.bytes) { return 2; }
    fclose(f);
    fields = (uint32_t)strtoul(argv[3], NULL, 10);
    g_want_dig = (argc > 4 && strcmp(argv[4], "-d") == 0) ? 1 : (argc > 4 && strcmp(argv[4], "-L") == 0) ? 2 : 0;
    g_want_trace = (argc > 4 && strcmp(argv[4], "-t") == 0);
    if (am_machine_init(&g_m) != AM_OK) { return 3; }
    if (am_memory_load_rom(&g_m.memory, g_rom, sizeof g_rom) != AM_OK) { return 3; }
    if (am_machine_reset(&g_m) != AM_OK) { return 3; }
    if (am_machine_disk_insert(&g_m, &g_med) != AM_OK) { return 3; }
    am_kbd_model_init(&g_kbd); am_kbd_bind(&g_kbd, &g_m.chipset.cia_a);
    am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame; (void)am_machine_attach_display_sink(&g_m, &ds);
    memset(&as, 0, sizeof as); as.on_sample = on_sample; (void)am_machine_attach_audio_sink(&g_m, &as);
    (void)am_machine_present_start(&g_m, &g_plog);
    if (g_want_trace) { (void)am_bus_trace_attach(&g_m.bus, &g_tr, g_trec, 4096u); }
    while (field < fields) {
        if (am_machine_step(&g_m) != AM_OK) { printf("step failed at field %u\n", field); return 4; }
        steps++;
        if (g_want_trace) { drain_trace(); }
        if (g_field_done) {
            g_field_done = 0u; field++; g_fieldno = field;
            if (g_want_dig == 2 || g_want_dig == 3) {} 
            { unsigned k; printf("F %u", field); for (k = 0; k < 16; k++) { printf(" %llu", t10_c[k] - t10_prev[k]); t10_prev[k] = t10_c[k]; }
              printf(" st=%u%u%u%u q=%02x per=%u,%u,%u,%u dm=%04x\n", g_m.chipset.aud_state[0], g_m.chipset.aud_state[1], g_m.chipset.aud_state[2], g_m.chipset.aud_state[3], g_m.chipset.aud_quiet,
                     g_m.chipset.aud_per[0], g_m.chipset.aud_per[1], g_m.chipset.aud_per[2], g_m.chipset.aud_per[3], g_m.chipset.dmacon); }
            am_kbd_model_tick(&g_kbd, 20000u); am_pointing_model_field(&g_ptr);
        }
    }
    h = h64(h, g_m.cpu.d, sizeof g_m.cpu.d); h = h64(h, g_m.cpu.a, sizeof g_m.cpu.a);
    h = h64(h, &g_m.cpu.pc, sizeof g_m.cpu.pc); h = h64(h, &g_m.cpu.sr, sizeof g_m.cpu.sr);
    h = h64(h, &g_m.timing.cck, sizeof g_m.timing.cck);
    h = h64(h, &g_m.chipset.intreq, 2); h = h64(h, &g_m.chipset.intena, 2); h = h64(h, &g_m.chipset.dmacon, 2);
    h = h64(h, &g_m.chipset.cia_a.ta, sizeof g_m.chipset.cia_a.ta); h = h64(h, &g_m.chipset.cia_a.tb, sizeof g_m.chipset.cia_a.tb);
    h = h64(h, &g_m.chipset.cia_b.ta, sizeof g_m.chipset.cia_b.ta); h = h64(h, &g_m.chipset.cia_b.tb, sizeof g_m.chipset.cia_b.tb);
    for (q = 0u; q < 4u; q++) { uint16_t e = EXACT(q); h = h64(h, &e, sizeof e); }
    h = h64(h, g_m.chipset.aud_state, sizeof g_m.chipset.aud_state);
    h = h64(h, &g_m.chipset.cia_a.icr_data, 1); h = h64(h, &g_m.chipset.cia_b.icr_data, 1);
    printf("TOTAL fields %u steps %llu samples %llu state %016llx stream %016llx trace %016llx records %llu dropped %u\n", fields,
           (unsigned long long)steps, (unsigned long long)g_nsamp, (unsigned long long)h, (unsigned long long)g_dig,
           (unsigned long long)g_tdig, (unsigned long long)g_nrec, (unsigned)g_tr.dropped);
    return 0;
}
