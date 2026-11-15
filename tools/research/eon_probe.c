/*
 * eon_probe.c - RESEARCH ONLY (Roadmap §6, branch research-eon): no Gates, no
 * Freeze, may be discarded. NOT wired into CMake and not part of any build.
 *
 * WHAT IT IS FOR. It boots the real Kickstart on the HOST machine model
 * (libaminds_machine, am_machine_step - the bus process's step) with a
 * diskette in DF0 and logs, between steps, what the guest does to the floppy
 * interface:
 *   - every change of CIA-B port B's PIN levels (PB0 STEP*, PB1 DIR, PB2 SIDE,
 *     PB3-PB6 SEL0*-SEL3*, PB7 MTR*), with the field, the line and the PC;
 *   - every CPU read of CIA-A PRA ($BFE001), with the selects in force and the
 *     sense bits PA2-PA5 the read returned (CHNG*, WPRO*, TK0*, RDY*);
 *     consecutive identical reads (same PC, selects and value) are coalesced
 *     into one line with a count, so a polling loop is one line;
 *   - every CPU write of DSKLEN ($DFF024) with the value, DSKPT and the head's
 *     cylinder and side at that moment;
 *   - every change of the drive's own cylinder and change latch.
 * It can eject the diskette at a given field and insert another at a later one
 * (the model's own am_machine_disk_eject / _insert, between two steps), so the
 * guest's answer to a swap can be read.
 *
 * HANDLING. The ROM and the ADFs are read IN PLACE from paths on the command
 * line; nothing of their content is printed (addresses, register values and
 * counts only).
 *
 * BUILD (from the worktree root):
 *   gcc -O2 -I include -o eon_probe tools/research/eon_probe.c <build>/libaminds_machine.a
 * USE:
 *   eon_probe <rom> <adfA> <fields> [--eject F] [--insert F <adf>] [--quiet-pra]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"
#include "aminds/am_bus.h"

static am_machine_t m;
static am_disk_medium_t medA, medB;
static uint8_t rom[262144];
static am_bus_trace_record_t trec[256];
static am_bus_trace_t tr;

static int load(const char *p, void *buf, size_t n)
{
    FILE *f = fopen(p, "rb"); size_t got;
    if (!f) { perror(p); return -1; }
    got = fread(buf, 1, n, f); fclose(f);
    if (got != n) { fprintf(stderr, "%s: %zu bytes, expected %zu\n", p, got, n); return -1; }
    return 0;
}

static uint8_t pb_pins(void)
{
    const am_cia_t *c = &m.chipset.cia_b;
    return (uint8_t)((c->prb & c->ddrb) | (uint8_t)~c->ddrb);
}
static void pins_str(uint8_t p, char *o)
{
    sprintf(o, "MTR%c SEL%c%c%c%c SIDE%u DIR%s STEP%c",
            (p & 0x80) ? '-' : 'L',
            (p & 0x08) ? '-' : '0', (p & 0x10) ? '-' : '1', (p & 0x20) ? '-' : '2', (p & 0x40) ? '-' : '3',
            (p & 0x04) ? 0u : 1u, (p & 0x02) ? "out" : "in ", (p & 0x01) ? '-' : 'L');
}

/* coalesced PRA reads */
static struct { uint32_t pc, field; uint16_t vpos; uint8_t sel, val; uint64_t n; int live; } pr;
static void flush_pra(void)
{
    if (!pr.live) return;
    printf("PRA  f=%u v=%u pc=$%06X sel=%c%c%c%c sense=%02X [CHNG*=%u WPRO*=%u TK0*=%u RDY*=%u] x%llu\n",
           pr.field, pr.vpos, pr.pc,
           (pr.sel & 0x08) ? '-' : '0', (pr.sel & 0x10) ? '-' : '1', (pr.sel & 0x20) ? '-' : '2', (pr.sel & 0x40) ? '-' : '3',
           pr.val, (pr.val >> 2) & 1u, (pr.val >> 3) & 1u, (pr.val >> 4) & 1u, (pr.val >> 5) & 1u, (unsigned long long)pr.n);
    pr.live = 0;
}

/* PC histogram per window */
#define NB 4096
static struct { uint32_t pc; uint64_t n; } h[NB];
static void note(uint32_t pc)
{
    unsigned i = (pc >> 1) & (NB - 1), k;
    for (k = 0; k < NB; k++) { unsigned j = (i + k) & (NB - 1);
        if (h[j].n == 0) { h[j].pc = pc; h[j].n = 1; return; }
        if (h[j].pc == pc) { h[j].n++; return; } }
}
static int cmp(const void *a, const void *b) { const typeof(h[0]) *x = a, *y = b; return (y->n > x->n) - (y->n < x->n); }

int main(int argc, char **argv)
{
    uint32_t fields, eject_f = 0xFFFFFFFFu, insert_f = 0xFFFFFFFFu, win = 250, last_win = 0;
    const char *insert_path = NULL; int quiet_pra = 0, i; uint32_t dump_f = 0xFFFFFFFFu, dump_a = 0, dump_n = 0; const char *dump_path = NULL;
    uint8_t pins, ocyl, ochng; uint64_t pra_reads_win = 0, dsklen_win = 0, steps_win = 0;
    uint64_t bpu7 = 0, ham = 0, dpf = 0; uint64_t rg[6] = {0, 0, 0, 0, 0, 0}; uint32_t slow_lo = 0xFFFFFFu, slow_hi = 0u;   /* CPU cycles: chip, $08-$1F, fast $20-$9F, slow $C0-$C7, $C8-$D7, ROM */
    if (argc < 4) { fprintf(stderr, "usage: %s <rom> <adf> <fields> [--eject F] [--insert F adf] [--window N] [--quiet-pra]\n", argv[0]); return 2; }
    for (i = 4; i < argc; i++) {
        if (!strcmp(argv[i], "--eject") && i + 1 < argc) eject_f = (uint32_t)strtoul(argv[++i], 0, 10);
        else if (!strcmp(argv[i], "--insert") && i + 2 < argc) { insert_f = (uint32_t)strtoul(argv[++i], 0, 10); insert_path = argv[++i]; }
        else if (!strcmp(argv[i], "--window") && i + 1 < argc) win = (uint32_t)strtoul(argv[++i], 0, 10);
        else if (!strcmp(argv[i], "--quiet-pra")) quiet_pra = 1;
        else if (!strcmp(argv[i], "--dump") && i + 4 < argc) { dump_f = (uint32_t)strtoul(argv[++i], 0, 10); dump_a = (uint32_t)strtoul(argv[++i], 0, 0); dump_n = (uint32_t)strtoul(argv[++i], 0, 0); dump_path = argv[++i]; }
        else { fprintf(stderr, "bad arg %s\n", argv[i]); return 2; }
    }
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    if (insert_path && load(insert_path, medB.bytes, sizeof medB.bytes)) return 2;
    fields = (uint32_t)strtoul(argv[3], 0, 10);

    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) { puts("init failed"); return 3; }
    if (am_machine_disk_insert(&m, &medA) != AM_OK) { puts("insert failed"); return 3; }
    if (am_bus_trace_attach(&m.bus, &tr, trec, 256) != AM_OK) { puts("trace attach failed"); return 3; }
    printf("# eon_probe: rom and adf read in place; fields=%u eject=%d insert=%d\n", fields, (int)eject_f, (int)insert_f);
    pins = pb_pins(); ocyl = m.drive.cyl; ochng = m.drive.chng;

    while (m.timing.frame < fields) {
        uint32_t k; uint8_t np;
        if (m.timing.frame >= eject_f) {
            flush_pra(); eject_f = 0xFFFFFFFFu;
            printf("EJECT f=%u v=%u -> %d\n", m.timing.frame, m.timing.vpos, (int)am_machine_disk_eject(&m));
        }
        if (m.timing.frame >= insert_f && insert_path) {
            flush_pra(); insert_f = 0xFFFFFFFFu;
            printf("INSERT f=%u v=%u (second adf) -> %d\n", m.timing.frame, m.timing.vpos, (int)am_machine_disk_insert(&m, &medB));
        }
        if (dump_path && m.timing.frame >= dump_f) {   /* guest RAM to a local file for disassembly; never committed */
            FILE *o = fopen(dump_path, "wb"); uint32_t a2;
            for (a2 = dump_a; o && a2 < dump_a + dump_n; a2 += 2) { uint16_t w = 0; (void)am_memory_read16(&m.memory, a2, &w); fputc(w >> 8, o); fputc(w & 0xFF, o); }
            if (o) { fclose(o); }
            printf("DUMP f=%u $%06X+%u -> local file\n", m.timing.frame, dump_a, dump_n); dump_path = NULL;
        }
        tr.count = 0; tr.dropped = 0;
        note(m.cpu.pc); steps_win++;
        { uint16_t b0 = m.chipset.bplcon0; if (((b0 >> 12) & 7u) == 7u) bpu7++; if (b0 & 0x0800u) ham++; if (b0 & 0x0400u) dpf++; }
        if (am_machine_step(&m) != AM_OK) { flush_pra(); printf("STEP FAILED f=%u pc=$%06X\n", m.timing.frame, m.cpu.pc); return 4; }
        if (tr.dropped) printf("TRACE DROPPED %u\n", tr.dropped);
        for (k = 0; k < tr.count; k++) {
            const am_bus_trace_record_t *r = &trec[k];
            uint32_t a = r->address & 0xFFFFFFu;
            if (r->kind != AM_BUS_TRACE_CYCLE) continue;
            if (a < 0x080000u) rg[0]++; else if (a < 0x200000u) rg[1]++; else if (a < 0xA00000u) rg[2]++;
            else if (a >= 0xC00000u && a < 0xC80000u) { rg[3]++; if (a < slow_lo) slow_lo = a; if (a > slow_hi) slow_hi = a; }
            else if (a >= 0xC80000u && a < 0xD80000u) rg[4]++; else if (a >= 0xF80000u) rg[5]++;
            if (!r->is_write && (a == 0xBFE001u || (a == 0xBFE000u && r->width != 0))) {
                uint8_t sel = (uint8_t)(pb_pins() & 0x78u), val = (uint8_t)(m.chipset.cia_a.port_a_input & 0x3Cu);
                pra_reads_win++;
                if (quiet_pra) continue;
                if (pr.live && pr.pc == m.cpu.pc && pr.sel == sel && pr.val == val) { pr.n++; continue; }
                flush_pra();
                pr.live = 1; pr.pc = m.cpu.pc; pr.sel = sel; pr.val = val; pr.n = 1; pr.field = m.timing.frame; pr.vpos = m.timing.vpos;
            }
            if (r->is_write && (a == 0xDFF024u)) {
                flush_pra(); dsklen_win++;
                printf("DSKLEN f=%u v=%u pc=$%06X len=$%04X pt=$%06X cyl=%u side=%u mtr=%u\n", m.timing.frame, m.timing.vpos, m.cpu.pc,
                       m.chipset.dsk_len, m.chipset.dsk_pt & 0xFFFFFFu, m.drive.cyl, m.drive.side, m.drive.motor);
            }
        }
        np = pb_pins();
        if (np != pins) {
            char s[64]; flush_pra(); pins_str(np, s);
            printf("PRB  f=%u v=%u pc=$%06X %s\n", m.timing.frame, m.timing.vpos, m.cpu.pc, s);
            pins = np;
        }
        if (m.drive.cyl != ocyl || m.drive.chng != ochng) {
            flush_pra();
            printf("DRV  f=%u v=%u cyl=%u side=%u chng=%u motor=%u medium=%s\n", m.timing.frame, m.timing.vpos, m.drive.cyl, m.drive.side, m.drive.chng, m.drive.motor, m.drive.medium ? "in" : "none");
            ocyl = m.drive.cyl; ochng = m.drive.chng;
        }
        if (m.timing.frame / win != last_win) {
            unsigned j; flush_pra();
            qsort(h, NB, sizeof h[0], cmp);
            printf("WIN  f=%u..%u steps=%llu pra=%llu dsklen=%llu dmacon=$%04X intena=$%04X top:", last_win * win, m.timing.frame - 1,
                   (unsigned long long)steps_win, (unsigned long long)pra_reads_win, (unsigned long long)dsklen_win, m.chipset.dmacon, m.chipset.intena);
            for (j = 0; j < 4 && h[j].n; j++) printf(" $%06X:%llu", h[j].pc, (unsigned long long)h[j].n);
            printf(" | cpu-cycles chip=%llu c08-1F=%llu fast=%llu slow=%llu c80-D7=%llu rom=%llu slow-range=$%06X-$%06X\n",
                   (unsigned long long)rg[0], (unsigned long long)rg[1], (unsigned long long)rg[2], (unsigned long long)rg[3], (unsigned long long)rg[4], (unsigned long long)rg[5],
                   rg[3] ? slow_lo : 0u, rg[3] ? slow_hi : 0u);
            printf("     steps with BPLCON0 BPU=7: %llu, HOMOD: %llu, DBLPF: %llu (bplcon0 now $%04X)\n", (unsigned long long)bpu7, (unsigned long long)ham, (unsigned long long)dpf, m.chipset.bplcon0);
            bpu7 = ham = dpf = 0;
            memset(rg, 0, sizeof rg); slow_lo = 0xFFFFFFu; slow_hi = 0u;
            memset(h, 0, sizeof h); pra_reads_win = dsklen_win = steps_win = 0; last_win = m.timing.frame / win;
            fflush(stdout);
        }
    }
    flush_pra();
    printf("END f=%u pc=$%06X cyl=%u chng=%u\n", m.timing.frame, m.cpu.pc, m.drive.cyl, m.drive.chng);
    return 0;
}
