/*
 * eon_wolf_probe.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf): no
 * Gates, no Freeze, may be discarded. NOT wired into CMake.
 *
 * Boots Kickstart on the host machine model (libaminds_machine, am_machine_step)
 * with disk A in DF0 and, from field F0 to F1, prints one line per field:
 * the PC page histogram (top pages), blitter starts (rising edges of BBUSY,
 * classified LINE / FILL / other with BLTCON0/1), COP1LC/COP2LC, BPLCON0,
 * DMACON, BPL1PT sampled at line 100. Nothing of the ROM or ADF content is
 * printed (addresses, register values and counts only).
 *
 * BUILD: gcc -O2 -I include -o eon_wolf_probe tools/research/eon_wolf_probe.c <build>/libaminds_machine.a
 * USE:   eon_wolf_probe <rom> <adf> <f0> <f1> [blitlog]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

static am_machine_t m;
static am_disk_medium_t medA;
static uint8_t rom[262144];

static int load(const char *p, void *buf, size_t n)
{
    FILE *f = fopen(p, "rb"); size_t got;
    if (!f) { perror(p); return -1; }
    got = fread(buf, 1, n, f); fclose(f);
    return got == n ? 0 : -1;
}
#define NB 1024
static struct { uint32_t pg; uint64_t n; } h[NB];
static void note(uint32_t pc)
{
    uint32_t pg = pc >> 8; unsigned i = pg & (NB - 1), k;
    for (k = 0; k < NB; k++) { unsigned j = (i + k) & (NB - 1);
        if (h[j].n == 0) { h[j].pg = pg; h[j].n = 1; return; }
        if (h[j].pg == pg) { h[j].n++; return; } }
}
static int cmp(const void *a, const void *b) { const typeof(h[0]) *x = a, *y = b; return (y->n > x->n) - (y->n < x->n); }

int main(int argc, char **argv)
{
    uint32_t f0, f1, cur = 0xFFFFFFFFu; int bl = 0; uint8_t pbusy = 0;
    unsigned nline = 0, nfill = 0, noth = 0; uint64_t steps = 0; uint32_t bpl1_100 = 0; uint16_t bpc0_100 = 0; int got100 = 0;
    if (argc < 5) { fprintf(stderr, "usage\n"); return 2; }
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10); bl = argc > 5;
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    while (m.timing.frame < f1) {
        uint32_t fr = m.timing.frame;
        if (fr >= f0) {
            if (fr != cur) {
                if (cur != 0xFFFFFFFFu) {
                    unsigned k, n = 0;
                    for (k = 0; k < NB; k++) if (h[k].n) h[n++] = h[k];
                    qsort(h, n, sizeof h[0], cmp);
                    printf("F %u steps %llu blits L%u F%u O%u cop1 %06X cop2 %06X bplcon0 %04X dmacon %04X intena %04X bpl1@100 %06X bc0@100 %04X pages", cur, (unsigned long long)steps, nline, nfill, noth,
                           m.chipset.cop1lc, m.chipset.cop2lc, m.chipset.bplcon0, m.chipset.dmacon, m.chipset.intena, bpl1_100, bpc0_100);
                    for (k = 0; k < n && k < 6; k++) printf(" %06X:%llu", h[k].pg << 8, (unsigned long long)h[k].n);
                    printf("\n");
                    memset(h, 0, sizeof h);
                }
                cur = fr; nline = nfill = noth = 0; steps = 0; got100 = 0;
            }
            note(m.cpu.pc); steps++;
            if (!got100 && m.timing.vpos >= 100) { got100 = 1; bpl1_100 = m.chipset.bpl_pt[0]; bpc0_100 = m.chipset.bplcon0; }
        }
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED f=%u pc=$%06X\n", m.timing.frame, m.cpu.pc); return 4; }
        if (fr >= f0) {
            uint8_t b = m.chipset.blt_busy;
            if (b && !pbusy) {
                uint16_t c0 = m.chipset.blt_con0, c1 = m.chipset.blt_con1;
                if (c1 & 1) nline++; else if (c1 & 0x18) nfill++; else noth++;
                if (bl) printf("B f=%u v=%u pc=%06X con0 %04X con1 %04X A %06X B %06X C %06X D %06X mod %04X %04X %04X %04X w %u h %u afwm %04X alwm %04X adat %04X bdat %04X\n", fr, m.timing.vpos, m.cpu.pc, c0, c1,
                               m.chipset.blt_pt[0], m.chipset.blt_pt[1], m.chipset.blt_pt[2], m.chipset.blt_pt[3], m.chipset.blt_mod[0], m.chipset.blt_mod[1], m.chipset.blt_mod[2], m.chipset.blt_mod[3],
                               m.chipset.blt_width, m.chipset.blt_height, m.chipset.blt_afwm, m.chipset.blt_alwm, m.chipset.blt_adat, m.chipset.blt_bdat);
            }
            pbusy = b;
        }
    }
    return 0;
}
