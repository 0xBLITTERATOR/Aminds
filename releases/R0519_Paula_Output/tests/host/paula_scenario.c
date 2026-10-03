/*
 * paula_scenario.c - R0519's comparison programme (specs/paula_output.md
 * section 4, T1-T4 and T7). ONE source, built TWICE: against the new machine
 * (aminds_machine, target r0519_scenario_new) and against the Frozen
 * Reference (aminds_reference, target r0519_scenario_ref), as R0518's
 * denise_scenario.c. The two libraries define the same symbols, so they
 * cannot share one executable; test_paula_output runs both and compares
 * their output. Only API the two trees share is used, and every scenario is
 * driven by am_machine_step (the Reference has no am_machine_line).
 *
 *   steps  T1 + T3: four channels playing, a 68000 loop writing AUD1VOL every
 *          few clocks (raw values past 64 and past bit 6 included), the
 *          harness writing AUD3VOL between steps, and a RESET instruction
 *          mid-run; every sample printed with the index of the step that
 *          delivered it ("S step left right")
 *   fields T2: the same audio, and every field a NASTY blit (BLTPRI) started
 *          near the bottom of the field, so the 68000's step that contains
 *          the field wrap runs on past it and taps fall in its tail; a tap
 *          at the wrap clock itself is reported ("WRAPTAP"); per field the
 *          exporter's partition - audio hash and count closed at the step
 *          boundary after the wrap ("F field hash count")
 *   reset  T4: a machine reset between steps in the middle of a line, then a
 *          machine reset from inside on_frame (the nested case); samples
 *          with step indices and the two markers
 *   attach T7: no sink for a while, then attach, detach in the middle of a
 *          line, attach again in the middle of a line; samples and markers
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_display_sink.h"
#include <stdio.h>
#include <string.h>

static am_machine_t g_m;
static unsigned long g_steps;          /* steps completed so far */
static unsigned long g_samples;
static uint64_t g_fhash = 0xcbf29ce484222325ull;
static unsigned long g_fcount;
static int g_frame_flag;
static int g_reset_in_frame;           /* T4: reset from the next on_frame */
static unsigned long g_wraptaps;
static uint64_t g_wrap_cck;
static unsigned long g_tails;          /* T2: wrap steps with a cadence clock after the wrap */

static void w16(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g_m.memory, a, v); }
static void reg(uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&g_m.chipset, off, v); }

static void on_sample(void *ctx, int16_t l, int16_t r)
{
    uint16_t v[2];
    const unsigned char *b = (const unsigned char *)v;
    unsigned i;
    (void)ctx;
    printf("S %lu %d %d\n", g_steps, (int)l, (int)r);
    v[0] = (uint16_t)l; v[1] = (uint16_t)r;
    for (i = 0; i < 4u; i++) { g_fhash ^= b[i]; g_fhash *= 0x100000001b3ull; }
    g_fcount++;
    g_samples++;
}
static const am_audio_sink_t g_audio = { on_sample, NULL };

static void on_frame(void *ctx)
{
    (void)ctx;
    g_frame_flag = 1;
    g_wrap_cck = g_m.timing.cck;
    if ((g_m.timing.cck % 64u) == 0u) g_wraptaps++;   /* a cadence clock IS the wrap clock */
    if (g_reset_in_frame) {
        g_reset_in_frame = 0;
        printf("NESTED %d\n", (int)am_machine_reset(&g_m));
    }
}
static const am_display_sink_t g_display = { NULL, on_frame, NULL };

/* four waveforms, four channels, distinct periods; volumes past 64 and with
 * bit 6 set exercise the clamp min(v & 0x7F, 64) */
static void audio_on(void)
{
    static const uint16_t per[4] = { 300u, 411u, 523u, 679u };
    static const uint16_t vol[4] = { 64u, 40u, 0x007Fu, 0x0050u };
    unsigned x, i;
    for (x = 0; x < 4u; x++) {
        uint32_t lc = 0x2000u + 0x100u * x;
        for (i = 0; i < 16u; i++) w16(lc + 2u * i, (uint16_t)(((i * 37u + x * 91u) & 0xFFu) << 8 | ((i * 53u + x * 17u + 128u) & 0xFFu)));
        reg((uint16_t)(0x0A0 + 0x10u * x), 0u); reg((uint16_t)(0x0A2 + 0x10u * x), (uint16_t)lc);
        reg((uint16_t)(0x0A4 + 0x10u * x), 16u); reg((uint16_t)(0x0A6 + 0x10u * x), per[x]);
        reg((uint16_t)(0x0A8 + 0x10u * x), vol[x]);
    }
    reg(0x096, 0x820Fu);                          /* SET DMAEN AUD0-3EN */
}
static void cpu_loop(void)
{
    /* MOVE.W D0,$DFF0B8 (AUD1VOL) ; ADDQ.W #5,D0 ; BRA.S loop */
    w16(0x1000u, 0x33C0u); w16(0x1002u, 0x00DFu); w16(0x1004u, 0xF0B8u); w16(0x1006u, 0x5A40u); w16(0x1008u, 0x60F6u);
    g_m.cpu.pc = 0x1000u;
}
static int setup(void)
{
    memset(&g_m, 0, sizeof g_m);
    if (am_machine_init(&g_m) != AM_OK || am_machine_reset(&g_m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&g_m.memory, 0);
    w16(0x0F00u, 0x60FEu);                        /* BRA.S *          */
    w16(0x0F10u, 0x4E70u); w16(0x0F12u, 0x60FEu); /* RESET ; BRA.S *  */
    w16(0x2F00u, 0xFFFFu); w16(0x2F02u, 0xFFFEu); /* the Copper parked */
    reg(0x080, 0u); reg(0x082, 0x2F00u); reg(0x088, 0u);
    audio_on();
    cpu_loop();
    return 1;
}
/* after any reset: overlay off, the programme back */
static void resume(void)
{
    (void)am_memory_set_overlay(&g_m.memory, 0);
    reg(0x080, 0u); reg(0x082, 0x2F00u); reg(0x088, 0u);
    audio_on();
    cpu_loop();
}
static int step(void)
{
    am_status_t st = am_machine_step(&g_m);
    g_steps++;
    if (st != AM_OK) { printf("ERROR step %lu status %d\n", g_steps, (int)st); return 0; }
    return 1;
}
static void nasty_blit(void)
{
    reg(0x096, 0x8640u);                          /* SET BLTPRI DMAEN BLTEN (audio bits untouched) */
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTCON0, 0x09F0u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAMOD, 0u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0001u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAPTL, 0x0000u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0002u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTDPTL, 0x0000u);
    (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((64u << 6) | 40u));
}

int main(int argc, char **argv)
{
    const char *s = argc > 1 ? argv[1] : "";
    unsigned long i;
    if (!setup()) return 2;
    if (strcmp(s, "steps") == 0) {
        (void)am_bus_audio_attach(&g_m.bus, &g_audio);
        for (i = 0; i < 60000ul; i++) {
            if (i == 30000ul) {                   /* the RESET instruction, mid-run */
                g_m.cpu.pc = 0x0F10u;
                if (!step()) return 3;
                printf("RESETINSTR %lu\n", g_steps);
                resume();
            }
            if ((i % 777ul) == 0ul) reg(0x0D8, (uint16_t)(i & 0x7Fu));   /* AUD3VOL from the harness */
            if (!step()) return 3;
        }
    } else if (strcmp(s, "fields") == 0) {
        unsigned field = 0;
        (void)am_bus_audio_attach(&g_m.bus, &g_audio);
        (void)am_bus_display_attach(&g_m.bus, &g_display);
        while (field < 70u) {
            if (g_m.timing.vpos >= 300u && !g_m.chipset.blt_busy) nasty_blit();
            if (!step()) return 3;
            if (g_frame_flag) {                   /* the exporter's partition: after the step */
                g_frame_flag = 0;
                if (g_m.timing.cck / 64u > g_wrap_cck / 64u) g_tails++;   /* a tap in the wrap step's tail */
                printf("F %u %016llx %lu\n", field, (unsigned long long)g_fhash, g_fcount);
                g_fhash = 0xcbf29ce484222325ull; g_fcount = 0;
                field++;
            }
        }
        printf("WRAPTAP %lu\n", g_wraptaps);
        printf("TAILS %lu\n", g_tails);
    } else if (strcmp(s, "reset") == 0) {
        (void)am_bus_audio_attach(&g_m.bus, &g_audio);
        (void)am_bus_display_attach(&g_m.bus, &g_display);
        for (i = 0; i < 15000ul; i++) if (!step()) return 3;
        while (g_m.timing.hpos < 150u) if (!step()) return 3;
        printf("RESET %llu %d\n", (unsigned long long)g_m.timing.cck, (int)am_machine_reset(&g_m));
        resume();
        for (i = 0; i < 15000ul; i++) if (!step()) return 3;
        g_reset_in_frame = 1;
        while (g_reset_in_frame) if (!step()) return 3;
        printf("AFTERNESTED %lu\n", g_steps);
        resume();
        for (i = 0; i < 15000ul; i++) if (!step()) return 3;
    } else if (strcmp(s, "attach") == 0) {
        for (i = 0; i < 5000ul; i++) if (!step()) return 3;
        printf("ATTACH %d\n", (int)am_bus_audio_attach(&g_m.bus, &g_audio));
        for (i = 0; i < 10000ul; i++) if (!step()) return 3;
        while (g_m.timing.hpos < 100u || g_m.timing.hpos > 200u) if (!step()) return 3;
        printf("DETACH %u %d\n", (unsigned)g_m.timing.hpos, (int)am_bus_audio_detach(&g_m.bus));
        for (i = 0; i < 3000ul; i++) if (!step()) return 3;
        while (g_m.timing.hpos < 100u || g_m.timing.hpos > 200u) if (!step()) return 3;
        printf("ATTACH %u %d\n", (unsigned)g_m.timing.hpos, (int)am_bus_audio_attach(&g_m.bus, &g_audio));
        for (i = 0; i < 10000ul; i++) if (!step()) return 3;
    } else {
        fprintf(stderr, "usage: %s steps|fields|reset|attach\n", argv[0]);
        return 2;
    }
    printf("END steps=%lu samples=%lu\n", g_steps, g_samples);
    return 0;
}
