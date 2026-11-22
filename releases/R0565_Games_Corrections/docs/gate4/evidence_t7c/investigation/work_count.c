/* work_count.c - board investigation of R0563 A3 (2026-11-21), host only: field_time.c's machine posture; per field, the EMULATED machine's work:
 * steps, stopped-CPU steps (each one colour clock), executed 68000 instructions, interrupts taken per level, colour clocks with the blitter busy
 * (sampled at step boundaries, weighted by the step's colour clocks), a hash of the executed PC stream and a hash of (PC, cck) pairs.
 * usage: work_count <rom> <adf> <fields> [irqlog_from irqlog_to] */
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
static am_machine_t g_m; static am_disk_medium_t g_med; static uint8_t g_rom[262144]; static am_present_log_t g_plog;
static am_kbd_model_t g_kbd; static am_pointing_model_t g_ptr; static uint64_t g_field_done, g_nsamp;
static void on_line(void *c, const am_display_line_t *l) { (void)c; (void)l; }
static void on_frame(void *c) { (void)c; g_field_done = 1u; }
static void on_sample(void *c, int16_t l, int16_t r) { (void)c; (void)l; (void)r; g_nsamp++; }
static uint64_t mix(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h * 0xff51afd7ed558ccdull; }
int main(int argc, char **argv)
{
    FILE *f; uint32_t fields, field = 0u, lf = 0u, lt = 0u; unsigned l;
    am_display_sink_t ds; am_audio_sink_t as;
    uint64_t irqs = 0u, steps = 0u, sstop = 0u, ins = 0u, irq[8] = {0}, bltcck = 0u, hpc = 0u, hpt = 0u, cck0, stopcck = 0u, per1cck = 0u;
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (f == NULL || fread(g_rom, 1, sizeof g_rom, f) != sizeof g_rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (f == NULL || fread(g_med.bytes, 1, sizeof g_med.bytes, f) != sizeof g_med.bytes) return 2; fclose(f);
    fields = (uint32_t)strtoul(argv[3], NULL, 10);
    if (argc >= 6) { lf = (uint32_t)strtoul(argv[4], NULL, 10); lt = (uint32_t)strtoul(argv[5], NULL, 10); }
    if (am_machine_init(&g_m) != AM_OK) return 3;
    if (am_memory_load_rom(&g_m.memory, g_rom, sizeof g_rom) != AM_OK) return 3;
    if (am_machine_reset(&g_m) != AM_OK) return 3;
    if (am_machine_disk_insert(&g_m, &g_med) != AM_OK) return 3;
    am_kbd_model_init(&g_kbd); am_kbd_bind(&g_kbd, &g_m.chipset.cia_a);
    am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame; (void)am_machine_attach_display_sink(&g_m, &ds);
    memset(&as, 0, sizeof as); as.on_sample = on_sample; (void)am_machine_attach_audio_sink(&g_m, &as);
    (void)am_machine_present_start(&g_m, &g_plog);
    cck0 = g_m.timing.cck;
    while (field < fields) {
        int st0 = g_m.cpu.stopped; unsigned i0 = (g_m.cpu.sr >> 8) & 7u; uint32_t pc0 = g_m.cpu.pc, sp0 = g_m.cpu.ssp; uint64_t c0 = g_m.timing.cck, dc;
        int busy0 = g_m.chipset.blt_busy;
        int p1 = (g_m.chipset.aud_per[0] == 1u) + (g_m.chipset.aud_per[1] == 1u) + (g_m.chipset.aud_per[2] == 1u) + (g_m.chipset.aud_per[3] == 1u);
        if (am_machine_step(&g_m) != AM_OK) { printf("step failed at field %u\n", field); return 4; }
        dc = g_m.timing.cck - c0; steps++;
        if (st0) { sstop++; stopcck += dc; }
        else { ins++; hpc = mix(hpc, pc0); hpt = mix(mix(hpt, pc0), c0); }
        if (busy0) bltcck += dc;
        if (p1 == 4) per1cck += dc;
        {
            unsigned i1 = (g_m.cpu.sr >> 8) & 7u;
            if (i1 > i0 && (g_m.cpu.sr & 0x2000u) != 0u) {
                irq[i1]++; if (g_m.cpu.ssp + 6u == sp0) irqs++;
                if (field + 1u >= lf && field + 1u <= lt) printf("I f=%u L%u cck=%llu v=%u h=%u frompc=%06x stopped=%d intreq=%04x intena=%04x\n", field + 1u, i1,
                    (unsigned long long)c0, (unsigned)g_m.timing.vpos, (unsigned)g_m.timing.hpos, (unsigned)pc0, st0, g_m.chipset.intreq, g_m.chipset.intena);
            }
        }
        if (g_field_done) {
            g_field_done = 0u; field++;
            printf("F %u steps=%llu stop=%llu ins=%llu cck=%llu stopcck=%llu bltcck=%llu per1cck=%llu irq=", field, (unsigned long long)steps, (unsigned long long)sstop,
                   (unsigned long long)ins, (unsigned long long)(g_m.timing.cck - cck0), (unsigned long long)stopcck, (unsigned long long)bltcck, (unsigned long long)per1cck);
            for (l = 1u; l < 8u; l++) printf("%llu%s", (unsigned long long)irq[l], l < 7u ? "," : "");
            printf(" strict=%llu", (unsigned long long)irqs); irqs = 0u; printf(" hpc=%016llx hpt=%016llx stopped=%d pc=%06x dmacon=%04x intena=%04x per=%u,%u,%u,%u\n", (unsigned long long)hpc, (unsigned long long)hpt,
                   (int)g_m.cpu.stopped, (unsigned)g_m.cpu.pc, g_m.chipset.dmacon, g_m.chipset.intena,
                   g_m.chipset.aud_per[0], g_m.chipset.aud_per[1], g_m.chipset.aud_per[2], g_m.chipset.aud_per[3]);
            steps = sstop = ins = bltcck = stopcck = per1cck = 0u; hpc = hpt = 0u; memset(irq, 0, sizeof irq); cck0 = g_m.timing.cck;
            am_kbd_model_tick(&g_kbd, 20000u); am_pointing_model_field(&g_ptr);
        }
    }
    return 0;
}
