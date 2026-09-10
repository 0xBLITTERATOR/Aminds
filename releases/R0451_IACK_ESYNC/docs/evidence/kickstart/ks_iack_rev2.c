/* R0451 Gate 2 attempt-2 C-2 re-measurement instrument: ks_iack.c adapted to main at 633cf84e
 * (the ROM is read from its path outside the tree and never copied). Two changes, both forced by
 * what main now is: (1) NO sense-line emulation - R0452 (ADR-0055) derives DF0's sense lines in
 * the model itself at every CIA-A PRA read, so the instrument must not touch port_a_input;
 * (2) an entry is identified by the published Interrupt cell 44(5/3) of kind CONVENTION (base)
 * OR EXACT (revision 2's scratch, X-C7 discharged), plus the same airtight frame checks.
 * Counts every autovectored interrupt entry, histograms each entry step's CCK length, and
 * prints a state line every 25 frames for a base/scratch diff. */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
#include "aminds/am_display_sink.h"

static am_machine_t g_m;
static uint64_t g_fh = 1469598103934665603ull, g_last_fh; static unsigned long g_nb;
static void on_line(void *ctx, const am_display_line_t *l)
{
    unsigned i; (void)ctx;
    for (i = 0; i < l->units; i++) { g_fh ^= (uint64_t)l->colour[i] + 0x9E37u * (uint64_t)(l->vpos + 1u); g_fh *= 1099511628211ull; if (l->colour[i]) g_nb++; }
}
static void on_frame(void *ctx) { (void)ctx; g_last_fh = g_fh; g_fh = 1469598103934665603ull; }
static unsigned char g_rom[262144];
static unsigned long long g_hist[64]; static unsigned long long g_big[16], g_max; static unsigned long long g_top[8];
static unsigned long long g_entries, g_entry_cck, g_levels[8];

#ifdef PLACE1
extern int am_r0451_iack_place;
#endif
int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr, i;
    unsigned long long limit, steps = 0; struct timespec t0, t1;
    if (argc < 3) { fprintf(stderr, "usage: %s rom frames\n", argv[0]); return 1; }
    frames = (unsigned)atoi(argv[2]);
#ifdef PLACE1
    am_r0451_iack_place = 1;
#endif
    f = fopen(argv[1], "rb"); if (!f) return 1; n = fread(g_rom, 1, sizeof g_rom, f); fclose(f);
    if (am_machine_init(m) != AM_OK) return 1;
    if (am_memory_load_rom(&m->memory, g_rom, (uint32_t)n) != AM_OK) return 2;
    if (am_machine_reset(m) != AM_OK) return 1;
    { static am_display_sink_t sink; sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = NULL; (void)am_machine_attach_display_sink(m, &sink); }
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (fr = 1; fr <= frames; fr++) {
        limit = (unsigned long long)fr * AM_TIMING_CCK_PER_FRAME_PAL;
        while (m->timing.cck < limit) {
            uint64_t c0 = m->timing.cck;
            uint16_t sr0 = m->cpu.sr; uint32_t pc0 = m->cpu.pc;
            if (am_machine_step(m) != AM_OK) { printf("step failed at pc=%06X cck=%llu\n", (unsigned)m->cpu.pc, (unsigned long long)m->timing.cck); goto done; }
            steps++;
            {
                unsigned L = (m->cpu.sr >> 8) & 7u; uint32_t vec = 0, pcs = 0; uint16_t srs = 0;
                int entry = 0;
                if ((m->cpu.sr & 0x2000u) && L >= 1u
                    && m->cpu.last_instruction_timing.n == 44u
                    && m->cpu.last_instruction_timing.r == 5u && m->cpu.last_instruction_timing.w == 3u
                    && (m->cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_CONVENTION
                        || m->cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT)
                    && am_memory_storage_read32(&m->memory, (24u + L) * 4u, &vec) == AM_OK && vec == m->cpu.pc
                    && am_memory_storage_read16(&m->memory, m->cpu.ssp, &srs) == AM_OK && srs == sr0
                    && am_memory_storage_read32(&m->memory, m->cpu.ssp + 2u, &pcs) == AM_OK && pcs == pc0)
                    entry = 1;
                if (entry) {
                uint64_t d = m->timing.cck - c0;
                g_entries++; g_entry_cck += d; g_hist[d < 63u ? d : 63u]++;
                { unsigned b = 0; uint64_t x = d; while (x > 1u && b < 15u) { x >>= 1; b++; } g_big[b]++; if (d > g_max) g_max = d; }
                { unsigned k; for (k = 0; k < 8u; k++) if (d > g_top[k]) { unsigned j; for (j = 7u; j > k; j--) g_top[j] = g_top[j-1u]; g_top[k] = d; break; } }
                g_levels[(m->cpu.sr >> 8) & 7u]++;
                }
            }
        }
        {
            static int prev_bpl = -1; int bpl = (m->chipset.dmacon & 0x0300u) == 0x0300u;
            if (bpl != prev_bpl) { printf("  BPLEN&DMAEN %s at frame %u cck=%llu\n", bpl ? "ON" : "off", fr, (unsigned long long)m->timing.cck); prev_bpl = bpl; }
        }
        if (fr % 25 == 0 || fr == frames) {
            printf("[frame %u] cck=%llu pc=%06X sr=%04X stopped=%d dmacon=%04X intena=%04X intreq=%04X bplcon0=%04X cop1lc=%06X color0=%03X entries=%llu fhash=%016llx\n",
                   fr, (unsigned long long)m->timing.cck, (unsigned)m->cpu.pc, (unsigned)m->cpu.sr, m->cpu.stopped,
                   m->chipset.dmacon, m->chipset.intena, m->chipset.intreq, m->chipset.bplcon0, (unsigned)m->chipset.cop1lc,
                   m->chipset.den_color[0], g_entries, (unsigned long long)g_last_fh);
        }
    }
done:
    clock_gettime(CLOCK_MONOTONIC, &t1);
    printf("steps=%llu entries=%llu entry-cck-total=%llu mean=%.3f wall=%.3f s\n", steps, g_entries, g_entry_cck,
           g_entries ? (double)g_entry_cck / (double)g_entries : 0.0,
           (double)(t1.tv_sec - t0.tv_sec) + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9);
    printf("entry-step CCK histogram:");
    for (i = 0; i < 64u; i++) if (g_hist[i]) printf(" %u:%llu", i, g_hist[i]);
    printf("\nlog2 buckets (entry CCK in [2^b, 2^(b+1))):");
    for (i = 0; i < 16u; i++) if (g_big[i]) printf(" 2^%u:%llu", i, g_big[i]);
    printf("\nlongest entries:");
    for (i = 0; i < 8u; i++) printf(" %llu", g_top[i]);
    printf("\nentries by acknowledged level:");
    for (i = 1; i < 8u; i++) printf(" L%u:%llu", i, g_levels[i]);
    printf("\n");
    return 0;
}
