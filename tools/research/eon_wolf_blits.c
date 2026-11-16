/*
 * eon_wolf_blits.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf).
 * NOT wired into CMake. Boots Kickstart + disk A on the host machine model
 * (am_machine_step) and logs every blit in [F0, F1): start field/line/hpos, PC,
 * BLTCON0/1, size, the CCK from BBUSY rising to BBUSY falling, CCK per word,
 * and how many of those CCK the CPU spent in a given PC range (a busy-wait,
 * --wait LO HI). Also a per-field summary of blit time. Counts only.
 * BUILD: gcc -O2 -I include -o eon_wolf_blits tools/research/eon_wolf_blits.c <build>/libaminds_machine.a
 * USE:   eon_wolf_blits <rom> <adf> <f0> <f1> [--quiet]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static int load(const char *p, void *buf, size_t n) { FILE *f = fopen(p, "rb"); size_t got; if (!f) return -1; got = fread(buf, 1, n, f); fclose(f); return got == n ? 0 : -1; }
int main(int argc, char **argv)
{
    uint32_t f0, f1, cur = 0xFFFFFFFFu; int quiet = argc > 5; uint8_t pb = 0; uint64_t bstart = 0, fblt = 0, fwords = 0; unsigned nb = 0;
    uint16_t c0 = 0, c1 = 0, w = 0, hh = 0, sv = 0, sh = 0; uint32_t spc = 0, sf = 0; uint32_t ptd = 0;
    if (argc < 5) return 2;
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10);
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    while (m.timing.frame < f1) {
        uint32_t pc = m.cpu.pc;
        if (m.timing.frame >= f0 && m.timing.frame != cur) {
            if (cur != 0xFFFFFFFFu) printf("FIELD %u blits %u words %llu blitcck %llu\n", cur, nb, (unsigned long long)fwords, (unsigned long long)fblt);
            cur = m.timing.frame; nb = 0; fblt = 0; fwords = 0;
        }
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED\n"); return 4; }
        if (m.timing.frame < f0) { pb = m.chipset.blt_busy; continue; }
        if (m.chipset.blt_busy && !pb) { bstart = m.timing.cck; c0 = m.chipset.blt_con0; c1 = m.chipset.blt_con1; w = m.chipset.blt_width; hh = m.chipset.blt_height; sv = m.timing.vpos; sh = m.timing.hpos; spc = pc; sf = m.timing.frame; ptd = m.chipset.blt_pt[3]; }
        if (!m.chipset.blt_busy && pb) {
            uint64_t d = m.timing.cck - bstart; uint32_t words = (c1 & 1u) ? hh : (uint32_t)w * hh;
            nb++; fblt += d; fwords += words;
            if (!quiet) printf("BLIT f=%u v=%u h=%u pc=%06X con0=%04X con1=%04X use=%c%c%c%c w=%u h=%u D=%06X cck=%llu perword=%.2f\n", sf, sv, sh, spc, c0, c1,
                   (c0 & 0x800) ? 'A' : '-', (c0 & 0x400) ? 'B' : '-', (c0 & 0x200) ? 'C' : '-', (c0 & 0x100) ? 'D' : '-', w, hh, ptd, (unsigned long long)d, words ? (double)d / words : 0.0);
        }
        pb = m.chipset.blt_busy;
    }
    return 0;
}
