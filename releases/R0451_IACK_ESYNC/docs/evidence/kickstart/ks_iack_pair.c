/* R0451 Gate 2 attempt-4 C-1 evidence: the PLACEMENT effect, PAIRED. ks_iack_rev2.c plus, before
 * every step whose boundary poll predicts a taken entry, one fork() per alternative placement: the
 * child (an exact copy of the machine, pointers valid by construction) takes the same entry under the
 * variant and reports its step length through a pipe; the parent then takes the real P0 step. The
 * difference (variant - P0) is recorded per entry and classed by P0's own length: uncontended
 * (< 32 CCK), contended (32..999), starved (>= 1000). Idle variants have their k CCK subtracted (a
 * real idle placement takes it out of the 12 internal clocks). Linked against the EXACT scratch
 * plus two scratch-only knobs (place 2 = PCL first, place 3 = idle of k CCK first). The ROM is read
 * from its path outside the tree and never copied. Output: the same state lines as ks_iack_rev2.c
 * (so the parent run can be diffed against rev2_main_633cf84e_p0.out) and a table at the end. */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include "aminds/am_chipset.h"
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

extern int am_r0451_iack_place; extern unsigned am_r0451_idle_k;
#define NV 4
static const int v_place[NV] = { 1, 2, 3, 3 }; static const unsigned v_k[NV] = { 0u, 0u, 1u, 2u };
static const char *v_name[NV] = { "P1 (after the vector read)", "PCL-first (text layer)", "1 CCK idle first (line art)", "2 CCK idle first" };
static long long g_sum[NV][3]; static long long g_vmin[NV][3], g_vmax[NV][3]; static unsigned long g_n[3], g_pred, g_pred_hit, g_child_fail;
static int predicts_entry(const am_machine_t *m)
{
    uint8_t level = 0; unsigned mask = (m->cpu.sr >> 8) & 7u;
    if (am_chipset_ipl(&m->chipset, &level) != AM_OK) return 0;
    level = (uint8_t)(level | m->bus.external_ipl);
    if (level == 0u) return 0;
    if (level == 7u) return m->bus.prev_ipl != 7u;
    return level > mask;
}
int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr, i;
    unsigned long long limit, steps = 0; struct timespec t0, t1;
    if (argc < 3) { fprintf(stderr, "usage: %s rom frames\n", argv[0]); return 1; }
    frames = (unsigned)atoi(argv[2]);
    am_r0451_iack_place = 0;
    { unsigned v, c; for (v = 0; v < NV; v++) for (c = 0; c < 3; c++) { g_vmin[v][c] = 1000000; g_vmax[v][c] = -1000000; } }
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
            long long vd[NV]; int vok[NV]; int pred = predicts_entry(m);
            if (pred) {
                unsigned v; g_pred++;
                for (v = 0; v < NV; v++) {
                    int fd[2]; pid_t pid; long long d = -1; vok[v] = 0;
                    if (pipe(fd) != 0) { g_child_fail++; continue; }
                    fflush(stdout);
                    pid = fork();
                    if (pid == 0) {
                        long long dd; close(fd[0]);
                        am_r0451_iack_place = v_place[v]; am_r0451_idle_k = v_k[v];
                        dd = (am_machine_step(m) == AM_OK) ? (long long)(m->timing.cck - c0) : -1;
                        if (write(fd[1], &dd, sizeof dd) != (ssize_t)sizeof dd) _exit(2);
                        _exit(0);
                    }
                    close(fd[1]);
                    if (pid < 0 || read(fd[0], &d, sizeof d) != (ssize_t)sizeof d || d < 0) g_child_fail++; else { vd[v] = d - (long long)v_k[v]; vok[v] = 1; }
                    close(fd[0]); if (pid > 0) waitpid(pid, NULL, 0);
                }
            }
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
                if (pred) {
                    unsigned v, c = d < 32u ? 0u : (d < 1000u ? 1u : 2u); g_pred_hit++; g_n[c]++;
                    for (v = 0; v < NV; v++) if (vok[v]) { long long x = vd[v] - (long long)d; g_sum[v][c] += x; if (x < g_vmin[v][c]) g_vmin[v][c] = x; if (x > g_vmax[v][c]) g_vmax[v][c] = x; }
                }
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
    {
        unsigned v, c; static const char *cn[3] = { "uncontended (<32)", "contended (32..999)", "starved (>=1000)" };
        printf("PAIRED placement effect, variant - P0 on the same pre-entry state (CCK; idle variants net of k):\n");
        printf("predicted entries %lu, of which taken %lu; child failures %lu; class sizes: uncontended %lu, contended %lu, starved %lu\n", g_pred, g_pred_hit, g_child_fail, g_n[0], g_n[1], g_n[2]);
        for (v = 0; v < NV; v++) {
            printf("  %-30s", v_name[v]);
            for (c = 0; c < 3; c++) if (g_n[c]) printf(" | %s mean %+.2f (%+lld..%+lld)", cn[c], (double)g_sum[v][c] / (double)g_n[c], g_vmin[v][c], g_vmax[v][c]);
            printf("\n");
        }
    }
    return 0;
}
