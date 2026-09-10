/* Research instrument (Historical Boot readiness, C3.1): run a whole ROM image
 * on the host machine model for N PAL frames and report where it gets to.
 * Committed as research evidence (the ROM image itself is never committed).
 * This variant (R0449 ADR-0055 D2/D6): the gated sense-line derivation plus a
 * log of every CIA-B port-B pin change, sampled at instruction granularity. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_timing.h"
#include "aminds/am_cia.h"

static am_machine_t g_m;
static unsigned char g_rom[262144];
static uint16_t g_frame[312][912];
static uint16_t g_units[312];
static unsigned long g_lines, g_frames, g_nonblack_lines;
static int g_first_content_frame = -1;
static unsigned long g_pc_hist[64];   /* 4 KB buckets over the ROM window */
static unsigned long g_pc_ram, g_pc_other;
static unsigned long g_steps_stopped;
static uint32_t g_ring[4096]; static unsigned g_ring_n;

static void on_line(void *ctx, const am_display_line_t *l)
{
    unsigned i; int nb = 0;
    (void)ctx;
    if (l->vpos < 312) {
        g_units[l->vpos] = l->units;
        for (i = 0; i < l->units && i < 912; i++) {
            g_frame[l->vpos][i] = l->colour[i];
            if (l->colour[i] != 0) nb = 1;
        }
    }
    g_lines++;
    if (nb) g_nonblack_lines++;
}

/* EXPERIMENT (R0449 ADR-0055 D6): ADR-0055 rev 2's gated derivation, emulated at instruction
 * granularity - DF0 (SEL0* = CIA-B PB3) present and empty; DF1-3 absent (pull-ups). */
static void sense_refresh(am_machine_t *m)
{
    const am_cia_t *b = &m->chipset.cia_b;
    uint8_t pins = (uint8_t)((b->prb & b->ddrb) | (uint8_t)~b->ddrb);   /* PB3 is not a PBON bit */
    uint8_t v = ((pins & 0x08u) == 0u) ? 0x38u : 0x3Cu;                /* selected: PA2=0, PA3-5=1 */
    m->chipset.cia_a.port_a_input = (uint8_t)((m->chipset.cia_a.port_a_input & (uint8_t)~0x3Cu) | v);
}
static uint8_t g_last_prb_pins = 0xFF; static unsigned long g_prb_events;
static void on_frame(void *ctx) { (void)ctx; g_frames++; }

static void dump_ppm(const char *path)
{
    FILE *f = fopen(path, "wb"); unsigned y, x;
    if (!f) return;
    fprintf(f, "P6\n912 312\n255\n");
    for (y = 0; y < 312; y++) for (x = 0; x < 912; x++) {
        uint16_t c = g_frame[y][x];
        unsigned char rgb[3] = { (unsigned char)(((c >> 8) & 15) * 17), (unsigned char)(((c >> 4) & 15) * 17), (unsigned char)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void status(const char *tag)
{
    am_machine_t *m = &g_m; unsigned distinct = 0, y, x; uint16_t seen[64]; unsigned ns = 0;
    for (y = 0; y < 312; y += 4) for (x = 0; x < 912; x += 8) {
        uint16_t c = g_frame[y][x]; unsigned k; int found = 0;
        for (k = 0; k < ns; k++) if (seen[k] == c) { found = 1; break; }
        if (!found && ns < 64) seen[ns++] = c;
    }
    distinct = ns;
    printf("[%s] cck=%llu pc=%06X sr=%04X stopped=%d ovl=%d ciaA pra=%02X ddra=%02X ciaB prb=%02X | dmacon=%04X intena=%04X intreq=%04X adkcon=%04X bplcon0=%04X diwstrt=%04X ddfstrt=%04X cop1lc=%06X cop_pc=%06X color0=%03X color1=%03X | dsk_pt=%06X dsk_len=%04X dsk_sync=%04X dsk_lencnt=%04X | frames=%lu nonblack_lines=%lu distinct_colours~%u\n",
           tag, (unsigned long long)m->timing.cck, (unsigned)m->cpu.pc, (unsigned)m->cpu.sr, m->cpu.stopped, m->memory.overlay,
           m->chipset.cia_a.pra, m->chipset.cia_a.ddra, m->chipset.cia_b.prb,
           m->chipset.dmacon, m->chipset.intena, m->chipset.intreq, m->chipset.adkcon, m->chipset.bplcon0, m->chipset.diwstrt, m->chipset.ddfstrt,
           (unsigned)m->chipset.cop1lc, (unsigned)m->chipset.cop_pc, m->chipset.den_color[0], m->chipset.den_color[1],
           (unsigned)m->chipset.dsk_pt, m->chipset.dsk_len, m->chipset.dsk_sync, m->chipset.dsk_lencnt, g_frames, g_nonblack_lines, distinct);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr; am_display_sink_t sink;
    unsigned long long limit, steps = 0; unsigned i; char path[256];
    if (argc < 3) { fprintf(stderr, "usage: %s rom frames [ppm-prefix]\n", argv[0]); return 1; }
    frames = (unsigned)atoi(argv[2]);
    f = fopen(argv[1], "rb"); if (!f) return 1; n = fread(g_rom, 1, sizeof g_rom, f); fclose(f);
    if (am_machine_init(m) != AM_OK) return 1;
    if (am_memory_load_rom(&m->memory, g_rom, (uint32_t)n) != AM_OK) { fprintf(stderr, "load_rom refused\n"); return 2; }
    if (am_machine_reset(m) != AM_OK) return 1;
    sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = NULL;
    (void)am_machine_attach_display_sink(m, &sink);
    status("reset");
    for (fr = 1; fr <= frames; fr++) {
        limit = (unsigned long long)fr * AM_TIMING_CCK_PER_FRAME_PAL;
        while (m->timing.cck < limit) {
            uint32_t pc = m->cpu.pc;
            g_ring[g_ring_n++ & 4095u] = pc;
            if (m->cpu.stopped) g_steps_stopped++;
            else if (pc >= 0xFC0000u && pc < 0x1000000u) g_pc_hist[(pc - 0xFC0000u) >> 12]++;
            else if (pc < 0x080000u || (pc >= 0xC00000u && pc < 0xC80000u)) g_pc_ram++;
            else g_pc_other++;
            sense_refresh(m);
            { const am_cia_t *b=&m->chipset.cia_b; uint8_t pins=(uint8_t)((b->prb & b->ddrb)|(uint8_t)~b->ddrb);
              if (pins != g_last_prb_pins) { g_prb_events++; if (g_prb_events <= 4000) printf("PRB fr=%lu cck=%llu pc=%06X pins=%02X (MTR=%d SEL3..0=%d%d%d%d SIDE=%d DIR=%d STEP=%d)\n", g_frames, (unsigned long long)m->timing.cck, (unsigned)m->cpu.pc, pins, (pins>>7)&1,(pins>>6)&1,(pins>>5)&1,(pins>>4)&1,(pins>>3)&1,(pins>>2)&1,(pins>>1)&1,pins&1); g_last_prb_pins=pins; } }
            if (am_machine_step(m) != AM_OK) { printf("step failed at pc=%06X cck=%llu\n", (unsigned)m->cpu.pc, (unsigned long long)m->timing.cck); goto done; }
            steps++;
        }
        if (g_first_content_frame < 0 && g_nonblack_lines > 0) {
            g_first_content_frame = (int)fr; status("first-content");
            if (argc > 3) { snprintf(path, sizeof path, "%s_first.ppm", argv[3]); dump_ppm(path); }
        }
        if (fr % 25 == 0 || fr == frames) { char tag[32]; snprintf(tag, sizeof tag, "frame %u", fr); status(tag); }
    }
done:
    printf("steps=%llu stopped-steps=%lu pc-in-RAM=%lu pc-elsewhere=%lu\n", steps, g_steps_stopped, g_pc_ram, g_pc_other);
    printf("ROM PC histogram (4 KB buckets from $FC0000, instruction steps):\n");
    for (i = 0; i < 64; i++) if (g_pc_hist[i]) printf("  $%06X: %lu\n", 0xFC0000u + i * 4096u, g_pc_hist[i]);
    {   /* the last 4096 instruction PCs, distinct, with counts (the final loop) */
        unsigned k, j, nd = 0; uint32_t d[512]; unsigned cnt[512];
        for (k = 0; k < 4096u && k < g_ring_n; k++) { uint32_t pc = g_ring[k]; int f = 0; for (j = 0; j < nd; j++) if (d[j] == pc) { cnt[j]++; f = 1; break; } if (!f && nd < 512) { d[nd] = pc; cnt[nd] = 1; nd++; } }
        printf("last 4096 steps: %u distinct PCs%s\n", nd, nd >= 512 ? " (capped)" : "");
        for (j = 0; j < nd && j < 48; j++) printf("  %06X x%u\n", (unsigned)d[j], cnt[j]);
    }
    {   /* the copper list at cop1lc, 24 words, and the bitplane pointer / a few words of plane data */
        uint32_t a = m->chipset.cop1lc; unsigned k; uint16_t w;
        printf("copper list @%06X:", (unsigned)a);
        for (k = 0; k < 24; k++) { if (am_memory_storage_read16(&m->memory, a + 2u * k, &w) == AM_OK) printf(" %04X", w); }
        printf("\nbpl_pt[0]=%06X ddfstop=%04X diwstop=%04X bpl1mod=%04X\n", (unsigned)m->chipset.bpl_pt[0], m->chipset.ddfstop, m->chipset.diwstop, m->chipset.bpl1mod);
    }
    if (argc > 3) { snprintf(path, sizeof path, "%s_last.ppm", argv[3]); dump_ppm(path); printf("frame dumped: %s\n", path); }
    return 0;
}
