/*
 * eon_wolf_bus.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf).
 * NOT wired into CMake. Boots Kickstart + disk A on the host machine model
 * (am_machine_step, the R0396 bus trace attached) and prints per window of
 * W fields: CPU bus cycles by region (chip, slow $C0, custom $DF, CIA $BF,
 * ROM), the CCK spent waiting (`waits`: mis-phase; `steal_wait`: Agnus DMA
 * claimant), instruction counts in supervisor vs user, the PC-page top 6,
 * and BPLCON0/DMACON at the window's end. Counts only.
 * BUILD: gcc -O2 -I include -o eon_wolf_bus tools/research/eon_wolf_bus.c <build>/libaminds_machine.a
 * USE:   eon_wolf_bus <rom> <adf> <f0> <f1> <W>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_bus.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static am_bus_trace_record_t trec[512]; static am_bus_trace_t tr;
static int load(const char *p, void *buf, size_t n) { FILE *f = fopen(p, "rb"); size_t got; if (!f) return -1; got = fread(buf, 1, n, f); fclose(f); return got == n ? 0 : -1; }
#define NB 1024
static struct { uint32_t pg; uint64_t n; } h[NB];
static void note(uint32_t pc) { uint32_t pg = pc >> 8; unsigned i = pg & (NB - 1), k; for (k = 0; k < NB; k++) { unsigned j = (i + k) & (NB - 1); if (h[j].n == 0) { h[j].pg = pg; h[j].n = 1; return; } if (h[j].pg == pg) { h[j].n++; return; } } }
static int cmp(const void *a, const void *b) { const typeof(h[0]) *x = a, *y = b; return (y->n > x->n) - (y->n < x->n); }
int main(int argc, char **argv)
{
    uint32_t f0, f1, W, wstart; uint64_t cyc[6] = {0}, wt[6] = {0}, st[6] = {0}, isup = 0, iusr = 0, cck0 = 0, dskact = 0, bltbusy = 0, ticks = 0;
    if (argc < 6) return 2;
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10); W = strtoul(argv[5], 0, 10); wstart = f0;
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    while (m.timing.frame < f1) {
        uint32_t k; uint64_t c0 = m.timing.cck;
        if (m.timing.frame >= f0 && !tr.records) { am_bus_trace_attach(&m.bus, &tr, trec, 512); cck0 = m.timing.cck; }
        if (tr.records && m.timing.frame >= wstart + W) {
            unsigned n = 0, j; static const char *rn[6] = {"chip","slow","cust","cia","rom","oth"};
            printf("WIN %u-%u cck=%llu ins sup=%llu usr=%llu dskdma_steps=%llu bltbusy_steps=%llu bplcon0=%04X dmacon=%04X |", wstart, wstart + W - 1, (unsigned long long)(m.timing.cck - cck0), (unsigned long long)isup, (unsigned long long)iusr, (unsigned long long)dskact, (unsigned long long)bltbusy, m.chipset.bplcon0, m.chipset.dmacon);
            for (j = 0; j < 6; j++) if (cyc[j]) printf(" %s:%llu/w%llu/s%llu", rn[j], (unsigned long long)cyc[j], (unsigned long long)wt[j], (unsigned long long)st[j]);
            for (j = 0; j < NB; j++) if (h[j].n) h[n++] = h[j];
            qsort(h, n, sizeof h[0], cmp); printf(" |");
            for (j = 0; j < n && j < 6; j++) printf(" %06X:%llu", h[j].pg << 8, (unsigned long long)h[j].n);
            printf("\n"); fflush(stdout);
            memset(h, 0, sizeof h); memset(cyc, 0, sizeof cyc); memset(wt, 0, sizeof wt); memset(st, 0, sizeof st); isup = iusr = dskact = bltbusy = 0; wstart += W; cck0 = m.timing.cck;
        }
        if (tr.records) { note(m.cpu.pc); if (m.cpu.sr & 0x2000) isup++; else iusr++; if (m.chipset.dsk_active) dskact++; if (m.chipset.blt_busy) bltbusy++; }
        tr.count = 0; tr.dropped = 0;
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED\n"); return 4; }
        (void)c0; (void)ticks;
        for (k = 0; k < tr.count; k++) {
            const am_bus_trace_record_t *r = &trec[k]; uint32_t a = r->address & 0xFFFFFFu; int g;
            if (r->kind != AM_BUS_TRACE_CYCLE) continue;
            if (a < 0x080000u) g = 0; else if (a >= 0xC00000u && a < 0xC80000u) g = 1; else if (a >= 0xDF0000u && a < 0xE00000u) g = 2; else if (a >= 0xBF0000u && a < 0xC00000u) g = 3; else if (a >= 0xF80000u) g = 4; else g = 5;
            cyc[g]++; wt[g] += r->waits; st[g] += r->steal_wait;
        }
    }
    return 0;
}
