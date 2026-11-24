/*
 * kickstart_r0570.c - R0570 12.7 (specs/external_drives_machine.txt; ADR-0091 D1.3 (b)): Kickstart 1.3 on the XD machine with a profile,
 * the ROM and the diskettes read IN PLACE (never written, never copied; nothing but counts, fields and free-byte totals printed - no ROM
 * byte, no ADF byte, no pixel). The 2026-11-16 probe's method (docs/research/osd_drives/scratch/x_df_probe.c, read, not modified), on the
 * tree's own machine: the lines are read LIVE after every step (am_chipset_disk_drive_pins, PBON included), so the selects of UNATTACHED
 * lines are seen too; exec's free memory is read through ExecBase->MemList (exec/execbase.i MemList at 322; MemHeader mh_Attributes @14,
 * mh_Free @28; MEMF_CHIP = 2), as the probe did.
 *
 * Evidence class: Kickstart 1.3's code on the project's model [MODEL], not original-hardware evidence (GATE0_RESEARCH_PROTOCOL).
 *
 * usage: kickstart_r0570 <a500_pal|a500_pal_df1|a500_pal_df1_df2|a500_pal_df1_df3> <rom> <df0.adf> <fields> [<df1.adf>]
 * prints, per line DF0..DF3: the select falls (first and last field), the identification bursts (fields with >= 30 select falls), the falls
 * outside the bursts, motor on/off (attached units), steps while selected, the track reads (read-DMA starts with that line alone selected),
 * the change latch at the end and the field it cleared; the free memory every 1,000 fields; twosel and pbon_sel3; and PASS/FAIL rows for
 * D1.3 (b)'s facts.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"

#ifndef AM_EXT_DRIVES
#error "link aminds_machine_xd"
#endif

static am_machine_t m;
static am_disk_medium_t med0, med1;
static uint8_t rom[262144];

static int rd8(uint32_t a, uint8_t *v)
{
    if (a < AM_MEMORY_CHIP_SIZE) { *v = m.memory.chip[a]; return 1; }
    if (a >= AM_MEMORY_SLOW_BASE && a < AM_MEMORY_SLOW_BASE + AM_MEMORY_SLOW_SIZE) { *v = m.memory.slow[a - AM_MEMORY_SLOW_BASE]; return 1; }
    return 0;
}
static int rd32(uint32_t a, uint32_t *v)
{
    uint8_t b[4]; unsigned i;
    for (i = 0u; i < 4u; i++) if (!rd8(a + i, &b[i])) return 0;
    *v = ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
    return 1;
}
static int rd16(uint32_t a, uint16_t *v)
{
    uint8_t b0, b1;
    if (!rd8(a, &b0) || !rd8(a + 1u, &b1)) return 0;
    *v = (uint16_t)((b0 << 8) | b1);
    return 1;
}
static void memfree(const char *tag)
{
    uint32_t eb, node, fr, chip = 0u, other = 0u; uint16_t attr; unsigned n = 0u;
    if (!rd32(4u, &eb) || eb == 0u || !rd32(eb + 322u, &node)) { printf("  [mem %s] ExecBase not readable\n", tag); return; }
    while (node != 0u && n < 16u) {
        uint32_t succ;
        if (!rd32(node, &succ) || succ == 0u) break;
        if (!rd16(node + 14u, &attr) || !rd32(node + 28u, &fr)) break;
        if (attr & 0x0002u) chip += fr; else other += fr;
        node = succ; n++;
    }
    printf("  [mem %s] field %u: free chip %u, free other %u, total %u\n", tag, (unsigned)m.timing.frame, chip, other, chip + other);
}

static int load(const char *p, uint8_t *b, size_t n) { FILE *f = fopen(p, "rb"); size_t g; if (!f) return 0; g = fread(b, 1, n, f); fclose(f); return g == n; }

#define MAXB 16
int main(int argc, char **argv)
{
    const am_machine_profile_t *pr;
    uint32_t fields, cur = 0xFFFFFFFFu, f;
    unsigned sel[4] = {0}, fsel[4] = {0}, mon[4] = {0}, moff[4] = {0}, steps[4] = {0}, reads[4] = {0}, nb[4] = {0}, outside[4] = {0};
    uint32_t first[4] = {0}, last[4] = {0}, burst[4][MAXB], chng_clear = 0xFFFFFFFFu;
    uint8_t prev = 0xFFu, prev_motor[4] = {0}, prev_active = 0u;
    unsigned u, k, n_ext, fails = 0u;
    uint32_t next_mem = 1000u;
    static uint32_t field_of_fall[4][4096];
    unsigned nfall[4] = {0};

    if (argc < 5) { fprintf(stderr, "usage: %s profile rom df0.adf fields [df1.adf]\n", argv[0]); return 2; }
    if (!strcmp(argv[1], "a500_pal")) pr = &am_machine_profile_a500_pal;
    else if (!strcmp(argv[1], "a500_pal_df1")) pr = &am_machine_profile_a500_pal_df1;
    else if (!strcmp(argv[1], "a500_pal_df1_df2")) pr = &am_machine_profile_a500_pal_df1_df2;
    else if (!strcmp(argv[1], "a500_pal_df1_df3")) pr = &am_machine_profile_a500_pal_df1_df3;
    else { fprintf(stderr, "unknown profile %s\n", argv[1]); return 2; }
    n_ext = pr->ext_drives;
    fields = (uint32_t)strtoul(argv[4], 0, 10);
    if (!load(argv[2], rom, sizeof rom) || !load(argv[3], med0.bytes, sizeof med0.bytes)) { fprintf(stderr, "cannot read the ROM or DF0's ADF\n"); return 2; }
    if (argc > 5 && !load(argv[5], med1.bytes, sizeof med1.bytes)) { fprintf(stderr, "cannot read DF1's ADF\n"); return 2; }
    memset(&m, 0, sizeof m);
    if (am_machine_init_with_profile(&m, pr) != AM_OK || am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK
            || am_machine_reset(&m) != AM_OK || am_machine_disk_insert(&m, &med0) != AM_OK) { puts("compose failed"); return 3; }
    if (argc > 5) {
        if (n_ext < 1u || am_machine_disk_insert_unit(&m, 1u, &med1) != AM_OK) { puts("DF1 insert failed"); return 3; }
    }
    printf("kickstart_r0570: profile %s (ext_drives %u), %u fields, DF0 diskette %s, DF1 diskette %s\n", argv[1], n_ext, (unsigned)fields,
           "in", argc > 5 ? "in" : "none");
    while (m.timing.frame < fields) {
        uint8_t p;
        if (am_machine_step(&m) != AM_OK) { printf("step failed at field %u\n", (unsigned)m.timing.frame); return 4; }
        f = m.timing.frame;
        if (f != cur) {
            for (u = 0u; u < 4u; u++) {
                if (fsel[u] >= 30u && nb[u] < MAXB) burst[u][nb[u]++] = cur;
                fsel[u] = 0u;
            }
            cur = f;
        }
        p = am_chipset_disk_drive_pins(&m.chipset);
        for (u = 0u; u < 4u; u++) {
            uint8_t s = (uint8_t)(0x08u << u);
            const am_drive_t *d = (u == 0u) ? &m.drive : (u <= n_ext ? &m.ext[u - 1u] : NULL);
            if ((p & s) == 0u && (prev & s) != 0u) {
                if (!sel[u]) first[u] = f;
                sel[u]++; last[u] = f; fsel[u]++;
                if (nfall[u] < 4096u) field_of_fall[u][nfall[u]++] = f;
            }
            if ((p & s) == 0u && (p & 0x01u) == 0u && (prev & 0x01u) != 0u) steps[u]++;
            if (d) {
                if (d->motor && !prev_motor[u]) mon[u]++;
                if (!d->motor && prev_motor[u]) moff[u]++;
                prev_motor[u] = d->motor;
            }
        }
        if (m.chipset.dsk_active && !prev_active && (m.chipset.dsk_len & AM_CHIPSET_DSKLEN_WRITE) == 0u) {
            unsigned only = 4u, nsel = 0u;
            for (u = 0u; u < 4u; u++) if ((p & (0x08u << u)) == 0u) { only = u; nsel++; }
            if (nsel == 1u) reads[only]++;
        }
        prev_active = m.chipset.dsk_active;
        prev = p;
        if (n_ext >= 1u && m.ext[0].medium && m.ext[0].chng == 0u && chng_clear == 0xFFFFFFFFu) chng_clear = f;
        if (f >= next_mem) { memfree("t"); next_mem += 1000u; }
    }
    for (u = 0u; u < 4u; u++) if (fsel[u] >= 30u && nb[u] < MAXB) burst[u][nb[u]++] = cur;
    for (u = 0u; u < 4u; u++) {
        unsigned j;
        for (j = 0u; j < nfall[u]; j++) {
            int in = 0;
            for (k = 0u; k < nb[u]; k++) if (field_of_fall[u][j] == burst[u][k]) in = 1;
            if (!in) outside[u]++;
        }
        printf("DF%u (%s): select falls %u (fields %u..%u), identification bursts at fields:", u,
               u == 0u ? "internal" : (u <= n_ext ? "attached" : "not attached"), sel[u], sel[u] ? first[u] : 0u, sel[u] ? last[u] : 0u);
        for (k = 0u; k < nb[u]; k++) printf(" %u", burst[u][k]);
        printf("; falls outside a burst %u; steps while selected %u; track reads %u", outside[u], steps[u], reads[u]);
        if (u == 0u || u <= n_ext) printf("; motor on %u off %u", mon[u], moff[u]);
        printf("\n");
    }
    if (n_ext >= 1u) printf("DF1 detail: medium %s, chng %u at the end, cleared at field %d, trk_valid %u, cylinder %u\n",
                            m.ext[0].medium ? "in" : "none", m.ext[0].chng, chng_clear == 0xFFFFFFFFu ? -1 : (int)chng_clear, m.ext[0].trk_valid, m.ext[0].cyl);
    memfree("end");
    printf("xd counters: twosel %u pbon_sel3 %u\n", (unsigned)m.bus.twosel, (unsigned)m.bus.pbon_sel3);
    /* D1.3 (b)'s facts, each with its pass condition */
    for (u = 1u; u <= 3u; u++) {
        if (nb[u] == 1u) printf("  [PASS] DF%u: exactly one identification burst, at field %u\n", u, burst[u][0]);
        else { printf("  [FAIL] DF%u: %u identification bursts (want exactly one per external line)\n", u, nb[u]); fails++; }
        if (u > n_ext) {
            if (outside[u] == 0u) printf("  [PASS] DF%u (not attached) is selected only in its identification burst\n", u);
            else { printf("  [FAIL] DF%u (not attached) is selected %u time(s) outside its burst\n", u, outside[u]); fails++; }
        } else {
            if (outside[u] > 0u) printf("  [PASS] DF%u (attached, answering) is polled after the identification: %u select falls outside the burst\n", u, outside[u]);
            else { printf("  [FAIL] DF%u (attached) is never selected after its identification\n", u); fails++; }
        }
    }
    if (argc > 5) {
        if (m.ext[0].chng == 0u) printf("  [PASS] DF1 with a diskette: its change latch is cleared (at field %u)\n", (unsigned)chng_clear);
        else { printf("  [FAIL] DF1 with a diskette: its change latch is still set\n"); fails++; }
        if (reads[1] > 0u) printf("  [PASS] DF1 with a diskette: %u track reads (read-DMA starts with DF1 alone selected) above zero\n", reads[1]);
        else { printf("  [FAIL] DF1 with a diskette: no track read\n"); fails++; }
    }
    printf("kickstart_r0570 %s: %s\n", argv[1], fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
