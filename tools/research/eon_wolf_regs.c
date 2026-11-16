/*
 * eon_wolf_regs.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf).
 * NOT wired into CMake. Boots Kickstart + disk A on the host machine model
 * (am_machine_step) and, in a field window, logs every CPU write to a chosen
 * set of custom registers (field, line, PC, register, the chipset's value
 * after the step), optionally logs every instruction's PC in a narrower
 * window (--pcs F0 F1), and dumps guest memory to local files at a field
 * (--dump F path): chip RAM 0-$7FFFF then slow RAM $C00000-$C7FFFF, 1 MB.
 * The dumps are for local disassembly only and are never committed.
 * BUILD: gcc -O2 -I include -o eon_wolf_regs tools/research/eon_wolf_regs.c <build>/libaminds_machine.a
 * USE:   eon_wolf_regs <rom> <adf> <f0> <f1> [--dump F path] [--pcs F0 F1] [--all]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_bus.h"

static am_machine_t m;
static am_disk_medium_t medA;
static uint8_t rom[262144];
static am_bus_trace_record_t trec[512];
static am_bus_trace_t tr;

static int load(const char *p, void *buf, size_t n)
{
    FILE *f = fopen(p, "rb"); size_t got;
    if (!f) { perror(p); return -1; }
    got = fread(buf, 1, n, f); fclose(f);
    return got == n ? 0 : -1;
}
static void dump(const char *path)
{
    FILE *o = fopen(path, "wb"); uint32_t a;
    if (!o) return;
    for (a = 0; a < 0x80000u; a += 2) { uint16_t w = 0; (void)am_memory_storage_read16(&m.memory, a, &w); fputc(w >> 8, o); fputc(w & 0xFF, o); }
    for (a = 0xC00000u; a < 0xC80000u; a += 2) { uint16_t w = 0; (void)am_memory_storage_read16(&m.memory, a, &w); fputc(w >> 8, o); fputc(w & 0xFF, o); }
    fclose(o);
}
static unsigned long long g_last_intreq_cck, g_last_cyc_cck[8]; static int g_nlast;
static uint32_t watch[16]; static int nwatch; static uint32_t bps[32]; static int nbp; static uint32_t peeks[8]; static int npeek;
static int interesting(uint32_t r)
{
    switch (r) {
    case 0x080: case 0x082: case 0x084: case 0x086: case 0x088: case 0x08A: case 0x096: case 0x09A: case 0x09C: case 0x100: case 0x02E: case 0x024: case 0x07E: case 0x09E: return 1;
    default: return 0;
    }
}
int main(int argc, char **argv)
{
    uint32_t f0, f1, dumpf = 0xFFFFFFFFu, pf0 = 1, pf1 = 0; const char *dpath = NULL; int i, all = 0;
    if (argc < 5) return 2;
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10);
    for (i = 5; i < argc; i++) {
        if (!strcmp(argv[i], "--dump") && i + 2 < argc) { dumpf = strtoul(argv[++i], 0, 10); dpath = argv[++i]; }
        else if (!strcmp(argv[i], "--pcs") && i + 2 < argc) { pf0 = strtoul(argv[++i], 0, 10); pf1 = strtoul(argv[++i], 0, 10); }
        else if (!strcmp(argv[i], "--all")) all = 1;
        else if (!strcmp(argv[i], "--watch") && i + 1 < argc && nwatch < 16) watch[nwatch++] = strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--noregs")) all = -1;
        else if (!strcmp(argv[i], "--bp") && i + 1 < argc && nbp < 32) bps[nbp++] = strtoul(argv[++i], 0, 16);
        else if (!strcmp(argv[i], "--peek") && i + 1 < argc && npeek < 8) peeks[npeek++] = strtoul(argv[++i], 0, 16);
    }
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    while (m.timing.frame < f1) {
        uint32_t fr = m.timing.frame, pc = m.cpu.pc, k; uint16_t vp = m.timing.vpos;
        if (dpath && fr >= dumpf) { dump(dpath); printf("DUMP f=%u v=%u\n", fr, vp); dpath = NULL; }
        if (fr >= f0 && !tr.records) am_bus_trace_attach(&m.bus, &tr, trec, 512);
        if (fr >= pf0 && fr < pf1) printf("P %u %u %06X d0=%08X d1=%08X a0=%06X\n", fr, vp, pc, m.cpu.d[0], m.cpu.d[1], m.cpu.a[0]);
        if (fr >= f0) { int q; for (q = 0; q < nbp; q++) if (pc == bps[q]) { int z; printf("BP f=%u v=%u h=%u pc=%06X", fr, vp, m.timing.hpos, pc);
            for (z = 0; z < 8; z++) printf(" d%d=%08X", z, m.cpu.d[z]); for (z = 0; z < 7; z++) printf(" a%d=%06X", z, m.cpu.a[z]); { uint32_t sp = (m.cpu.sr & 0x2000) ? m.cpu.ssp : m.cpu.usp; uint16_t h0 = 0, l0 = 0; (void)am_memory_storage_read16(&m.memory, sp, &h0); (void)am_memory_storage_read16(&m.memory, sp + 2, &l0); printf(" sp=%06X sr=%04X ret=%04X%04X", sp, m.cpu.sr, h0, l0); }
            for (z = 0; z < npeek; z++) { uint16_t hi = 0, lo = 0; (void)am_memory_storage_read16(&m.memory, peeks[z], &hi); (void)am_memory_storage_read16(&m.memory, peeks[z] + 2, &lo); printf(" [%06X]=%04X%04X", peeks[z], hi, lo); }
            printf(" cck=%llu last_intreq_w=%llu last_cyc=%llu", (unsigned long long)m.timing.cck, g_last_intreq_cck, g_nlast ? g_last_cyc_cck[(g_nlast - 1) & 7] : 0ull);
            printf("\n"); } }
        tr.count = 0; tr.dropped = 0;
        { uint16_t iq0 = m.chipset.intreq;
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED\n"); return 4; }
        if (fr >= f0 && !(iq0 & 2u) && (m.chipset.intreq & 2u)) printf("DSKBLK f=%u v=%u pc=%06X dsklen=%04X lencnt=%u pt=%06X\n", m.timing.frame, m.timing.vpos, m.cpu.pc, m.chipset.dsk_len, m.chipset.dsk_lencnt, m.chipset.dsk_pt); }
        if (!tr.records) continue;
        for (k = 0; k < tr.count; k++) {
            const am_bus_trace_record_t *r = &trec[k]; uint32_t a = r->address & 0xFFFFFFu;
            if (r->kind == AM_BUS_TRACE_CYCLE) { g_last_cyc_cck[g_nlast & 7] = r->cck; g_nlast++; }
            if (r->kind == AM_BUS_TRACE_CYCLE && r->is_write && (r->address & 0xFFFFFEu) == 0xDFF09Cu) g_last_intreq_cck = r->cck;
            if (r->kind != AM_BUS_TRACE_CYCLE || !r->is_write) continue;
            { int q; for (q = 0; q < nwatch; q++) if ((a & ~1u) == (watch[q] & ~1u) || (a & ~3u) == (watch[q] & ~3u)) { uint16_t v = 0; (void)am_memory_storage_read16(&m.memory, a & ~1u, &v);
                printf("M f=%u v=%u pc=%06X addr=%06X now=%04X w%u a0=%06X a1=%06X a5=%06X d0=%08X\n", fr, vp, pc, a, v, r->width, m.cpu.a[0], m.cpu.a[1], m.cpu.a[5], m.cpu.d[0]); } }
            if (all >= 0 && a >= 0xDFF000u && a < 0xDFF200u) {
                uint32_t reg = a - 0xDFF000u;
                if (!all && !interesting(reg & ~1u)) continue;
                printf("W f=%u v=%u pc=%06X reg=%03X dsklen=%04X adk=%04X dsksync=%04X cop1=%06X cop2=%06X dmacon=%04X intena=%04X bplcon0=%04X\n", fr, vp, pc, reg, m.chipset.dsk_len, m.chipset.adkcon, m.chipset.dsk_sync, m.chipset.cop1lc, m.chipset.cop2lc, m.chipset.dmacon, m.chipset.intena, m.chipset.bplcon0);
            }
        }
    }
    return 0;
}
