/*
 * eon_wolf_ctx.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf).
 * NOT wired into CMake. Boots Kickstart + disk A on the host machine model
 * (am_machine_step) and splits machine time (CCK per instruction step) per
 * window of W fields among: interrupt code (SR mask > 0), the demo's main
 * thread busy (context flag $C06A16 = 1, PC outside the idle wait at
 * $C033C2-$C033C9), its idle wait, the loader thread (context 2), plus the
 * loader's top PC pages and blitter-busy CCK. Counts only.
 * BUILD: gcc -O2 -I include -o eon_wolf_ctx tools/research/eon_wolf_ctx.c <build>/libaminds_machine.a
 * USE:   eon_wolf_ctx <rom> <adf> <f0> <f1> <W>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_bus.h"
static am_bus_trace_record_t trec[512]; static am_bus_trace_t tr; static uint64_t bc[3], bst[3], bwt[3], bblt[3];
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static int load(const char *p, void *buf, size_t n) { FILE *f = fopen(p, "rb"); size_t got; if (!f) return -1; got = fread(buf, 1, n, f); fclose(f); return got == n ? 0 : -1; }
#define NB 1024
static struct { uint32_t pg; uint64_t n; } h[NB];
static int g_shift = 8; static int g_main = 0;
static void note(uint32_t pc, uint64_t c) { uint32_t pg = pc >> g_shift; unsigned i = pg & (NB - 1), k; for (k = 0; k < NB; k++) { unsigned j = (i + k) & (NB - 1); if (h[j].n == 0) { h[j].pg = pg; h[j].n = c; return; } if (h[j].pg == pg) { h[j].n += c; return; } } }
static int cmp(const void *a, const void *b) { const typeof(h[0]) *x = a, *y = b; return (y->n > x->n) - (y->n < x->n); }
int main(int argc, char **argv)
{
    uint32_t f0, f1, W, wstart; uint64_t t_int = 0, t_main = 0, t_idle = 0, t_ld = 0, t_oth = 0, blt = 0;
    if (argc < 6) return 2;
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    if (argc > 6 && !strcmp(argv[6], "main")) { g_main = 1; g_shift = 1; }
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10); W = strtoul(argv[5], 0, 10); wstart = f0;
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    while (m.timing.frame < f1) {
        uint32_t pc = m.cpu.pc; uint16_t sr = m.cpu.sr, ctx = 0; uint64_t c0 = m.timing.cck, d; uint8_t bb = m.chipset.blt_busy;
        if (m.timing.frame >= f0 && m.timing.frame >= wstart + W) {
            unsigned n = 0, j; uint64_t tot = t_int + t_main + t_idle + t_ld + t_oth;
            printf("WIN %u-%u total %llu  int %.1f%%  main %.1f%%  idle %.1f%%  loader %.1f%%  other %.1f%%  bltbusy %.1f%%  bplcon0 %04X |", wstart, wstart + W - 1, (unsigned long long)tot,
                   100.0 * t_int / tot, 100.0 * t_main / tot, 100.0 * t_idle / tot, 100.0 * t_ld / tot, 100.0 * t_oth / tot, 100.0 * blt / tot, m.chipset.bplcon0);
            for (j = 0; j < NB; j++) if (h[j].n) h[n++] = h[j];
            qsort(h, n, sizeof h[0], cmp);
            for (j = 0; j < n && j < (unsigned)(g_main ? 25 : 5); j++) printf(" %06X:%.1f%%", h[j].pg << g_shift, 100.0 * h[j].n / tot);
            printf("\n   bus main cyc %llu steal %llu waits %llu (blt-busy cyc %llu) | loader cyc %llu steal %llu waits %llu (blt %llu) | int cyc %llu steal %llu waits %llu\n",
                (unsigned long long)bc[0], (unsigned long long)bst[0], (unsigned long long)bwt[0], (unsigned long long)bblt[0], (unsigned long long)bc[1], (unsigned long long)bst[1], (unsigned long long)bwt[1], (unsigned long long)bblt[1], (unsigned long long)bc[2], (unsigned long long)bst[2], (unsigned long long)bwt[2]);
            memset(bc, 0, sizeof bc); memset(bst, 0, sizeof bst); memset(bwt, 0, sizeof bwt); memset(bblt, 0, sizeof bblt);
            fflush(stdout);
            memset(h, 0, sizeof h); t_int = t_main = t_idle = t_ld = t_oth = blt = 0; wstart += W;
        }
        { uint16_t v = 0; (void)am_memory_storage_read16(&m.memory, 0xC06A16u, &v); ctx = v; }
        if (m.timing.frame >= f0 && !tr.records) am_bus_trace_attach(&m.bus, &tr, trec, 512);
        tr.count = 0;
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED\n"); return 4; }
        if (m.timing.frame < f0) continue;
        d = m.timing.cck - c0;
        { int g = (sr & 0x0700) ? 2 : (ctx == 2 ? 1 : 0); uint32_t k; if (!(sr & 0x0700) && ctx == 1 && pc >= 0xC033C2u && pc <= 0xC033C9u) g = -1;
          if (g >= 0) for (k = 0; k < tr.count; k++) if (trec[k].kind == AM_BUS_TRACE_CYCLE) { bc[g]++; bst[g] += trec[k].steal_wait; bwt[g] += trec[k].waits; if (bb) bblt[g]++; } }
        if (bb) blt += d;
        if (sr & 0x0700) t_int += d;
        else if (ctx == 1) { if (pc >= 0xC033C2u && pc <= 0xC033C9u) t_idle += d; else { t_main += d; if (g_main) note(pc, d); } }
        else if (ctx == 2) { t_ld += d; if (!g_main) note(pc, d); }
        else t_oth += d;
    }
    return 0;
}
