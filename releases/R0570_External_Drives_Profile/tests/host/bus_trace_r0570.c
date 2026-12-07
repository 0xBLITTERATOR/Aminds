/*
 * bus_trace_r0570.c - R0570 12.3 (specs/external_drives_machine.txt; ADR-0091 D9): the per-cycle bus trace (ADR-0064 D5) of the XD DF0
 * profile against the default library's. R0559's instrument (releases/R0559_Lazy_Audio/tests/host/bus_trace_r0559.c, read, not modified),
 * adapted: the machine in the board's posture - am_machine_step, display and audio sinks with trivial bodies, the presentation log started,
 * the keyboard and pointing models bound and ticked per field, no line - the ROM and the diskette read in place (no byte of either is
 * printed or stored). Built against aminds_machine (r0570_bus_trace_default) and aminds_machine_xd_check (r0570_bus_trace_xd: AM_EXT_DRIVES
 * with AM_EXT_DRIVES_CHECK, the merged word's invariant asserted at every colour clock's entry, spec 6.3). In the XD build the instrument
 * also asserts, after EVERY step, that with DF0 alone the merged word equals DF0's own boundary (spec 6.3's DF0-alone assertion).
 *   digest T: every granted CPU bus cycle's record folded (FNV-1a 64), drained after every step;
 *   digest D: the rows and the audio samples folded;
 *   digest E: the end state (CPU registers, cck, INTREQ/INTENA/DMACON, both CIAs' timers and ICR data, DF0's scalars).
 * usage: bus_trace_r0570 <rom> <adf> <fields>       prints "T <hex> D <hex> E <hex> records <n> steps <n> df0_alone_violations <n>"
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

static am_machine_t g_m;
static am_disk_medium_t g_med;
static uint8_t g_rom[262144];
static am_present_log_t g_plog;
static am_kbd_model_t g_kbd;
static am_pointing_model_t g_ptr;
static uint64_t g_field_done, g_dig = 1469598103934665603ULL, g_tdig = 1469598103934665603ULL, g_nrec, g_steps, g_viol;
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
static void on_line(void *ctx, const am_display_line_t *l)
{
    (void)ctx;
    g_dig = h64(g_dig, &l->vpos, sizeof l->vpos);
    g_dig = h64(g_dig, &l->units, sizeof l->units);
    g_dig = h64(g_dig, l->colour, (size_t)l->units * sizeof(uint16_t));
}
static void on_frame(void *ctx) { (void)ctx; g_field_done++; }
static void on_sample(void *ctx, int16_t l, int16_t r) { int16_t v[2]; (void)ctx; v[0] = l; v[1] = r; g_dig = h64(g_dig, v, sizeof v); }

static int load(const char *p, uint8_t *b, size_t n)
{
    FILE *f = fopen(p, "rb");
    size_t got;
    if (!f) return 0;
    got = fread(b, 1, n, f);
    fclose(f);
    return got == n;
}

int main(int argc, char **argv)
{
    am_display_sink_t ds;
    am_audio_sink_t as;
    uint32_t fields;
    uint64_t e = 1469598103934665603ULL;
    if (argc < 4) { fprintf(stderr, "usage: %s rom adf fields\n", argv[0]); return 2; }
    fields = (uint32_t)strtoul(argv[3], 0, 10);
    if (!load(argv[1], g_rom, sizeof g_rom) || !load(argv[2], g_med.bytes, sizeof g_med.bytes)) { fprintf(stderr, "cannot read the ROM or the ADF\n"); return 2; }
    if (am_machine_init(&g_m) != AM_OK || am_memory_load_rom(&g_m.memory, g_rom, (uint32_t)sizeof g_rom) != AM_OK) return 3;
    if (am_machine_reset(&g_m) != AM_OK || am_machine_disk_insert(&g_m, &g_med) != AM_OK) return 3;
    am_kbd_model_init(&g_kbd); am_kbd_bind(&g_kbd, &g_m.chipset.cia_a);
    am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = NULL; (void)am_machine_attach_display_sink(&g_m, &ds);
    as.on_sample = on_sample; as.ctx = NULL; (void)am_machine_attach_audio_sink(&g_m, &as);
    (void)am_machine_present_start(&g_m, &g_plog);
    if (am_bus_trace_attach(&g_m.bus, &g_tr, g_trec, 4096u) != AM_OK) return 3;   /* R0559's order: after the log */
    while (g_field_done < fields) {
        uint64_t before = g_field_done;
        if (am_machine_step(&g_m) != AM_OK) { fprintf(stderr, "step failed at field %llu\n", (unsigned long long)g_field_done); return 4; }
        g_steps++;
        drain_trace();
#ifdef AM_EXT_DRIVES
        if (g_m.bus.drv_next != am_drive_next_boundary_cck(&g_m.drive)) g_viol++;   /* spec 6.3: DF0 alone, after every step */
#endif
        if (g_field_done != before) { am_kbd_model_tick(&g_kbd, 19967u); am_pointing_model_field(&g_ptr); }
    }
    e = h64(e, g_m.cpu.d, sizeof g_m.cpu.d); e = h64(e, g_m.cpu.a, sizeof g_m.cpu.a); e = h64(e, &g_m.cpu.pc, sizeof g_m.cpu.pc);
    e = h64(e, &g_m.cpu.sr, sizeof g_m.cpu.sr); e = h64(e, &g_m.timing.cck, sizeof g_m.timing.cck);
    e = h64(e, &g_m.chipset.intreq, sizeof g_m.chipset.intreq); e = h64(e, &g_m.chipset.intena, sizeof g_m.chipset.intena);
    e = h64(e, &g_m.chipset.dmacon, sizeof g_m.chipset.dmacon);
    /* [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A1 D7.5 (viii), RATIFIED 2026-11-15, "R0561: ratifico; Q1 a; Q2 a;
     * Q3 b; Q4 a"; releases/R0561_Lazy_CIA/docs/rebase_record.txt): the CIAs' timers and ICR data hashed into digest E were the STORED
     * fields; under A1 they are exact only with the deferred E ticks paid, so they are read through the exact view,
     * am_chipset_cia_exact - the same bytes the stored fields held before A1, as R0561 amended R0559's bus_trace_r0559.c. Both builds
     * (aminds_machine, aminds_machine_xd_check) carry A1. Amended where it lives.] */
    {
        am_cia_t ea, eb;

        memset(&ea, 0, sizeof ea); memset(&eb, 0, sizeof eb);
        (void)am_chipset_cia_exact(&g_m.chipset, 0u, &ea); (void)am_chipset_cia_exact(&g_m.chipset, 1u, &eb);
        e = h64(e, &ea.ta.counter, 2); e = h64(e, &ea.tb.counter, 2); e = h64(e, &ea.icr_data, 1);
        e = h64(e, &eb.ta.counter, 2); e = h64(e, &eb.tb.counter, 2); e = h64(e, &eb.icr_data, 1);
    }
    e = h64(e, &g_m.drive.cyl, 1); e = h64(e, &g_m.drive.motor, 1); e = h64(e, &g_m.drive.word, 2); e = h64(e, &g_m.drive.next_boundary_cck, 8);
    e = h64(e, &g_m.drive.prev_pins, 1); e = h64(e, &g_m.drive.chng, 1);
    printf("T %016llx D %016llx E %016llx records %llu dropped %u steps %llu df0_alone_violations %llu\n", (unsigned long long)g_tdig,
           (unsigned long long)g_dig, (unsigned long long)e, (unsigned long long)g_nrec, (unsigned)g_tr.dropped, (unsigned long long)g_steps,
           (unsigned long long)g_viol);
    return 0;
}
