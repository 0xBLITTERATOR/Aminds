/*
 * x_df_probe.c - OSD drives research (Roadmap §6 Research; scratch, NOT a test, NOT tree code).
 *
 * Links the SCRATCH-PATCHED machine library (osd_drives_scratch.patch applied to a
 * copy of src/machine and include/ outside the repository; src/ is untouched).
 * The patch is driven by environment variables read in am_machine_init:
 *   AM_OSD_EXT=n        attach n external drives DF1..DFn on SEL1*..SEL3* (PB4..PB6)
 *   AM_OSD_NOID=1       the attached externals do NOT answer the standard ID
 *   AM_OSD_DF1_ADF=path a diskette in DF1 (read in place, never written)
 *
 * WHAT IT PRINTS (counts, fields, addresses' free-byte totals only - no ROM or ADF byte):
 *   - per unit, the fields at which its select line falls, motor latch events, steps;
 *   - exec's free memory per MemHeader (MEMF_CHIP / other), read from the emulated RAM
 *     through ExecBase->MemList (exec/execbase.i MemList at offset 322; MemHeader
 *     mh_Attributes @14, mh_Free @28) at fixed fields;
 *   - for DF1: motor-on count, highest cylinder reached, whether a track was synthesised.
 *
 * EVIDENCE CLASS: Kickstart 1.3's code running on the project's model with a scratch
 * extension. It is NOT original-hardware evidence (GATE0_RESEARCH_PROTOCOL); it tells
 * what the ROM does when the model's lines say what the AHRM says they say.
 *
 * USE: x_df_probe <kickstart.rom> <df0.adf> <fields>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"

static am_machine_t m;
static am_disk_medium_t med;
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
        if (!rd32(node, &succ)) break;
        if (succ == 0u) break;                        /* the list's tail node */
        if (!rd16(node + 14u, &attr) || !rd32(node + 28u, &fr)) break;
        if (attr & 0x0002u) chip += fr; else other += fr;   /* MEMF_CHIP = 2 */
        node = succ; n++;
    }
    printf("  [mem %s] field %u: free chip %u, free other %u, total %u (%u headers)\n",
           tag, (unsigned)m.timing.frame, chip, other, chip + other, n);
}

typedef struct { uint8_t sel, motor, step; } u_snap_t;
static u_snap_t prev[4];
static unsigned sel_cnt[4], mon[4], moff[4], steps[4];
static uint32_t sel_first[4], sel_last[4];
static uint32_t win_sel[4];         /* selects in the current reporting window */
static uint32_t ids_seq[4][8];      /* fields with >= 30 selects (an ID sequence) */
static unsigned n_ids[4];
static uint32_t cur_field = 0xFFFFFFFFu, field_sel[4];
static uint8_t maxcyl1;

static const am_drive_t *unit(unsigned u) { return u == 0u ? &m.drive : (u - 1u < m.n_ext ? &m.ext[u - 1u] : NULL); }

static uint8_t pb_pins(void)
{
    /* PB pins as the drives last sampled them: DF0's prev_pins carries PB0-3 and PB7;
     * each external's carries its own select bit too. */
    uint8_t p = m.drive.prev_pins | 0x70u; unsigned u;
    for (u = 0u; u < m.n_ext; u++) { p = (uint8_t)((p & (uint8_t)~m.ext[u].sel_pin) | (m.ext[u].prev_pins & m.ext[u].sel_pin)); }
    return p;
}

static void watch(void)
{
    unsigned u; uint8_t p = pb_pins();
    uint32_t f = m.timing.frame;
    if (f != cur_field) {
        for (u = 0u; u < 4u; u++) {
            if (field_sel[u] >= 30u && n_ids[u] < 8u) ids_seq[u][n_ids[u]++] = cur_field;
            field_sel[u] = 0u;
        }
        cur_field = f;
    }
    for (u = 0u; u < 4u; u++) {
        u_snap_t s; const am_drive_t *d = unit(u);
        s.sel = (uint8_t)((p & (0x08u << u)) == 0u);
        s.motor = d ? d->motor : 0u;
        s.step = (uint8_t)((p & 0x01u) == 0u);
        if (s.sel && !prev[u].sel) { if (!sel_cnt[u]) sel_first[u] = f; sel_cnt[u]++; sel_last[u] = f; win_sel[u]++; field_sel[u]++; }
        if (d && s.motor && !prev[u].motor) mon[u]++;
        if (d && !s.motor && prev[u].motor) moff[u]++;
        if (s.sel && s.step && !prev[u].step) steps[u]++;
        prev[u] = s;
    }
    if (m.n_ext >= 1u && m.ext[0].cyl > maxcyl1) maxcyl1 = m.ext[0].cyl;
}

int main(int argc, char **argv)
{
    FILE *f; size_t got; uint32_t fields, next_rep = 0u; unsigned u;
    if (argc < 4) { fprintf(stderr, "usage: %s rom df0.adf fields\n", argv[0]); return 2; }
    fields = (uint32_t)strtoul(argv[3], 0, 10);
    f = fopen(argv[1], "rb"); if (!f) return 3; got = fread(rom, 1, sizeof rom, f); fclose(f); if (got != sizeof rom) return 3;
    f = fopen(argv[2], "rb"); if (!f) return 3; got = fread(med.bytes, 1, sizeof med.bytes, f); fclose(f); if (got != sizeof med.bytes) return 3;
    memset(&m, 0, sizeof m);
    if (am_machine_init(&m) != AM_OK) { puts("init failed"); return 4; }
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 4;
    if (am_machine_reset(&m) != AM_OK) return 4;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 4;
    printf("x_df_probe: AM_OSD_EXT=%s AM_OSD_NOID=%s DF1 diskette=%s; n_ext=%u\n",
           getenv("AM_OSD_EXT") ? getenv("AM_OSD_EXT") : "-", getenv("AM_OSD_NOID") ? "1" : "-",
           (m.n_ext >= 1u && m.ext[0].medium) ? "yes" : "no", m.n_ext);
    while (m.timing.frame < fields) {
        if (am_machine_step(&m) != AM_OK) { printf("step failed at field %u\n", (unsigned)m.timing.frame); return 5; }
        watch();
        if (m.timing.frame >= next_rep) {
            if (next_rep > 0u) {
                printf("  [win] fields %u..%u selects DF0 %u DF1 %u DF2 %u DF3 %u\n", next_rep - 500u, next_rep - 1u,
                       win_sel[0], win_sel[1], win_sel[2], win_sel[3]);
                memset(win_sel, 0, sizeof win_sel);
            }
            if (next_rep % 1000u == 0u && next_rep > 0u) memfree("t");
            next_rep += 500u;
        }
    }
    for (u = 0u; u < 4u; u++) {
        unsigned k;
        printf("DF%u: selects %u (first field %u, last %u), motor on %u off %u, steps while selected %u, ID-like bursts (>=30 selects in a field) at fields:",
               u, sel_cnt[u], sel_cnt[u] ? sel_first[u] : 0u, sel_cnt[u] ? sel_last[u] : 0u, mon[u], moff[u], steps[u]);
        for (k = 0u; k < n_ids[u]; k++) printf(" %u", ids_seq[u][k]);
        printf("\n");
    }
    if (m.n_ext >= 1u) printf("DF1 detail: highest cylinder %u, track synthesised (trk_valid) %u, chng %u\n", maxcyl1, m.ext[0].trk_valid, m.ext[0].chng);
    memfree("end");
    return 0;
}
