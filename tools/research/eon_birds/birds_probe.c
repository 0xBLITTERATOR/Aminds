/* birds_probe.c - RESEARCH ONLY (Eon birds). Logs every custom-register write
 * (CPU / Copper / sprite DMA / audio DMA) in a field window, with field, line,
 * hpos and the CPU PC. ROM and ADF read in place; no content printed except
 * register values and addresses. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

extern void (*am_rs_hook)(am_chipset_t *, uint8_t, uint16_t);
extern int am_rs_src;
static am_machine_t m;
static am_disk_medium_t medA;
static uint8_t rom[262144];
static uint16_t off_of[256];
static uint32_t f0, f1;
static unsigned mask_src = 0xF; /* which sources to print */
static int only_spr = 0; static uint32_t pk_f = 0xFFFFFFFFu, pk_a = 0; static long pk_d = 0; static unsigned rlo = 0, rhi = 0x200;
static unsigned long long cnt[4][256];

static int load(const char *p, void *buf, size_t n)
{ FILE *f = fopen(p, "rb"); size_t got; if (!f) { perror(p); return -1; } got = fread(buf, 1, n, f); fclose(f); return got == n ? 0 : -1; }

static void hook(am_chipset_t *c, uint8_t reg, uint16_t v)
{
    uint32_t fr = m.timing.frame; unsigned src = (unsigned)am_rs_src; uint16_t off = off_of[reg];
    (void)c;
    if (fr < f0 || fr >= f1) return;
    cnt[src][reg]++;
    if (!((mask_src >> src) & 1u)) return;
    if (only_spr && !(off >= 0x120 && off < 0x180)) return;
    if (off < rlo || off >= rhi) return;
    printf("W f=%u v=%u h=%u %c $%03X=%04X pc=%06X\n", fr, m.timing.vpos, m.timing.hpos, "CPSA"[src], off, v, m.cpu.pc);
}

int main(int argc, char **argv)
{
    unsigned o, k; int i; const char *dump = NULL; uint32_t dumpf = 0;
    if (argc < 5) { fprintf(stderr, "usage: rom adf f0 f1 [--src mask] [--spr] [--dump file]\n"); return 2; }
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10);
    for (i = 5; i < argc; i++) {
        if (!strcmp(argv[i], "--src")) mask_src = strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--spr")) only_spr = 1;
        else if (!strcmp(argv[i], "--poke")) { pk_f = strtoul(argv[++i],0,0); pk_a = strtoul(argv[++i],0,0); pk_d = strtol(argv[++i],0,0); }
        else if (!strcmp(argv[i], "--regs")) { rlo = strtoul(argv[++i], 0, 0); rhi = strtoul(argv[++i], 0, 0); }
        else if (!strcmp(argv[i], "--dump")) { dump = argv[++i]; }
    }
    for (o = 0; o < 0x200; o += 2) { uint8_t sel = 0, cls = 0; am_chipset_custom_decode((uint16_t)o, &sel, &cls); if (cls) off_of[sel] = (uint16_t)o; }
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    am_rs_hook = hook;
    dumpf = f0;
    while (m.timing.frame < f1) {
        if (dump && m.timing.frame >= dumpf && m.timing.vpos >= 1) {
            /* chip RAM + slow RAM to a local scratch file (never committed) */
            FILE *out = fopen(dump, "wb"); uint32_t a;
            for (a = 0; a < 0x80000u; a += 2) { uint16_t w = 0; am_memory_storage_read16(&m.memory, a, &w); fputc(w >> 8, out); fputc(w & 0xFF, out); }
            for (a = 0xC00000u; a < 0xC80000u; a += 2) { uint16_t w = 0; am_memory_storage_read16(&m.memory, a, &w); fputc(w >> 8, out); fputc(w & 0xFF, out); }
            fclose(out); printf("DUMP f=%u v=%u\n", m.timing.frame, m.timing.vpos); dump = NULL;
        }
        if (m.timing.frame > pk_f) { uint32_t v = 0; am_memory_storage_read32(&m.memory, pk_a, &v); am_memory_storage_write32(&m.memory, pk_a, (uint32_t)((long)v + pk_d)); printf("POKE f=%u v=%u %08X\n", m.timing.frame, m.timing.vpos, v); pk_f = 0xFFFFFFFFu; }
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED\n"); return 4; }
    }
    printf("# counts per source (C=CPU P=Copper S=sprite DMA A=audio DMA) for fields [%u,%u)\n", f0, f1);
    for (k = 0; k < 256; k++) { unsigned s; for (s = 0; s < 4; s++) if (cnt[s][k]) printf("N %c $%03X %llu\n", "CPSA"[s], off_of[k], cnt[s][k]); }
    return 0;
}
