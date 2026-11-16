/*
 * eon_wolf_bstep.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf).
 * NOT wired into CMake. Runs to field F, then for every instruction step while
 * a blit is busy in lines [V0, V1] prints: line/hpos, CCK delta, the PC, the
 * blitter's progress (row, word), the CPU bus cycles of the step and their
 * steal/waits, the copper state and PC. Counts only.
 * USE: eon_wolf_bstep <rom> <adf> <F> <V0> <V1>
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
int main(int argc, char **argv)
{
    uint32_t F, V0, V1;
    if (argc < 6) return 2;
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    F = strtoul(argv[3], 0, 10); V0 = strtoul(argv[4], 0, 10); V1 = strtoul(argv[5], 0, 10);
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    while (m.timing.frame <= F) {
        uint32_t pc = m.cpu.pc; uint16_t v = m.timing.vpos, hp = m.timing.hpos; uint64_t c0 = m.timing.cck; uint16_t r0 = m.chipset.blt_row, w0 = m.chipset.blt_word; uint8_t b0 = m.chipset.blt_busy; int on;
        on = (m.timing.frame == F && v >= V0 && v <= V1);
        if (on && !tr.records) am_bus_trace_attach(&m.bus, &tr, trec, 512);
        tr.count = 0;
        if (am_machine_step(&m) != AM_OK) return 4;
        if (on && (b0 || m.chipset.blt_busy)) {
            uint32_t k; unsigned n = 0, st = 0, wt = 0;
            for (k = 0; k < tr.count; k++) if (trec[k].kind == AM_BUS_TRACE_CYCLE) { n++; st += trec[k].steal_wait; wt += trec[k].waits; }
            printf("v=%u h=%u dcck=%llu pc=%06X sr=%04X blt r%u w%u -> r%u w%u busy %u->%u  cpu cyc %u steal %u wait %u  cop st=%u pc=%06X\n", v, hp, (unsigned long long)(m.timing.cck - c0), pc, m.cpu.sr, r0, w0, m.chipset.blt_row, m.chipset.blt_word, b0, m.chipset.blt_busy, n, st, wt, m.chipset.cop_state, m.chipset.cop_pc);
        }
    }
    return 0;
}
