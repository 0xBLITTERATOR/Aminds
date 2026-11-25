/*
 * xd_life_r0571.c - R0571 T-LIFE (spec 13.3a; ADR-0092 Alternatives, reviews C-6, C2-4) and K-DF1ONLY (spec 13.5a; ADR-0092 D5.4, review
 * C2-3; [MODEL]), on aminds_machine_xd, the Kickstart ROM and the ADF read in place; only counts and hashes are printed.
 *
 *   xd_life_r0571 life ROM FIELDS     T-LIFE. The board's sequence (main.c's boot self-test, then guest.c's composition):
 *     (i)  FORWARD: am_machine_init (a500_pal), a synthetic boot ROM, am_machine_reset, am_machine_shutdown, then for each of the four PAL
 *          objects am_machine_init_with_profile, the Kickstart ROM, am_machine_reset, FIELDS fields stepped by the line API (every barrier
 *          hashed), each compared barrier by barrier with the same run from a fresh composition in zeroed storage;
 *     (ii) REVERSE: init_with_profile a500_pal_df1_df3, Kickstart, reset, FIELDS fields, shutdown, am_machine_init (a500_pal), Kickstart,
 *          reset, FIELDS fields: every barrier hash equal to a fresh a500_pal run's. am_machine_shutdown unwires nothing, so only
 *          am_bus_init's whole-bus zeroing and the units' re-initialisation stand between the two lifetimes.
 *   xd_life_r0571 df1only ROM ADF FIELDS   K-DF1ONLY, recorded, not asserted: profile a500_pal_df1, DF0 EMPTY, ADF in DF1 at power-on;
 *     DF1's select falls and identification bursts, its polls outside the burst, its steps, its CHNG* clear, its track reads, the field at
 *     which the frame hash last changed (the picture's stability, no pixel), the free memory.
 * Exit 0 iff (life) every compared barrier is equal; (df1only) the run completes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"
#include "aminds/am_display_sink.h"

#ifndef AM_EXT_DRIVES
#error "link aminds_machine_xd"
#endif

static am_machine_t m;
static am_line_t line;
static am_disk_medium_t med1;
static uint8_t rom[262144], synth[262144];
#define MAXH (2400000u)
static uint64_t ha[MAXH], hb[MAXH];
static uint64_t *cur_h;
static uint32_t cur_n;

static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    (void)ctx; (void)frame; (void)vpos; (void)line_index;
    if (cur_n < MAXH) cur_h[cur_n] = hash;
    cur_n++;
}

static int load(const char *p, uint8_t *b, size_t n) { FILE *f = fopen(p, "rb"); size_t g; if (!f) return 0; g = fread(b, 1, n, f); fclose(f); return g == n; }

/* the composed machine, its Kickstart ROM and reset, then FIELDS fields by the line API; the barriers into out */
static int run(const am_machine_profile_t *p, int compose_with_init, uint32_t fields, uint64_t *out, uint32_t *n)
{
    am_status_t s = compose_with_init ? am_machine_init(&m) : am_machine_init_with_profile(&m, p);
    int pending = 0;

    if (s != AM_OK || am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 0;
    memset(&line, 0, sizeof line);
    line.on_barrier = on_barrier; line.on_barrier_ctx = NULL;
    cur_h = out; cur_n = 0u;
    if (am_line_attach(&m, &line) != AM_OK) return 0;
    if (am_machine_reset(&m) != AM_OK) return 0;
    while (m.bus.fields_closed < fields) {
        if (pending && am_machine_line_barriers(&m, &line) != AM_OK) return 0;
        if (am_machine_line_advance(&m, &line) != AM_OK) return 0;
        pending = 1;
    }
    if (am_machine_line_barriers(&m, &line) != AM_OK) return 0;
    (void)am_line_detach(&m, &line);
    *n = cur_n;
    return 1;
}

static int compare(const char *what, uint32_t na, uint32_t nb)
{
    uint32_t i, k = na < nb ? na : nb;
    for (i = 0u; i < k && i < MAXH; i++) {
        if (ha[i] != hb[i]) { printf("  [FAIL] %s: barrier %u differs (%016llx, fresh %016llx)\n", what, (unsigned)i, (unsigned long long)ha[i], (unsigned long long)hb[i]); return 0; }
    }
    if (na != nb) { printf("  [FAIL] %s: %u barriers, the fresh run %u\n", what, (unsigned)na, (unsigned)nb); return 0; }
    printf("  [PASS] %s: %u barriers, every one equal to the fresh composition's\n", what, (unsigned)na);
    return 1;
}

/* the synthetic boot ROM the board's self-test loads before Kickstart's: a reset vector and a self-loop (BRA.S *), the rest zero */
static void make_synth(void)
{
    memset(synth, 0, sizeof synth);
    synth[0] = 0x00; synth[1] = 0x00; synth[2] = 0x04; synth[3] = 0x00;     /* SSP $00000400 */
    synth[4] = 0x00; synth[5] = 0xFC; synth[6] = 0x00; synth[7] = 0x08;     /* PC  $00FC0008 */
    synth[8] = 0x60; synth[9] = 0xFE;                                       /* BRA.S * */
}

static int rd8(uint32_t a, uint8_t *v)
{
    if (a < AM_MEMORY_CHIP_SIZE) { *v = m.memory.chip[a]; return 1; }
    if (a >= AM_MEMORY_SLOW_BASE && a < AM_MEMORY_SLOW_BASE + AM_MEMORY_SLOW_SIZE) { *v = m.memory.slow[a - AM_MEMORY_SLOW_BASE]; return 1; }
    return 0;
}
static int rd32(uint32_t a, uint32_t *v) { uint8_t b[4]; unsigned i; for (i = 0u; i < 4u; i++) if (!rd8(a + i, &b[i])) return 0; *v = ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3]; return 1; }
static int rd16(uint32_t a, uint16_t *v) { uint8_t b0, b1; if (!rd8(a, &b0) || !rd8(a + 1u, &b1)) return 0; *v = (uint16_t)((b0 << 8) | b1); return 1; }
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

/* K-DF1ONLY's frame hash: FNV-1a 64 over each line's colour words, per field */
static uint64_t g_fh, g_last_fh;
static uint32_t g_last_change, g_fields_seen;
static void on_line(void *ctx, const am_display_line_t *l)
{
    unsigned i;
    (void)ctx;
    for (i = 0u; i < l->units; i++) { g_fh ^= (uint64_t)l->colour[i]; g_fh *= 0x100000001b3ull; }
}
static void on_frame(void *ctx)
{
    (void)ctx;
    if (g_fh != g_last_fh) g_last_change = g_fields_seen;
    g_last_fh = g_fh; g_fh = 0xcbf29ce484222325ull; g_fields_seen++;
}

int main(int argc, char **argv)
{
    static const am_machine_profile_t *const P[4] = { &am_machine_profile_a500_pal, &am_machine_profile_a500_pal_df1,
                                                      &am_machine_profile_a500_pal_df1_df2, &am_machine_profile_a500_pal_df1_df3 };
    static const char *const PN[4] = { "a500_pal", "a500_pal_df1", "a500_pal_df1_df2", "a500_pal_df1_df3" };
    uint32_t fields, na = 0u, nb = 0u;
    unsigned k, fails = 0u;

    if (argc >= 4 && !strcmp(argv[1], "life")) {
        fields = (uint32_t)strtoul(argv[3], 0, 10);
        if (!load(argv[2], rom, sizeof rom)) { fprintf(stderr, "cannot read the ROM\n"); return 2; }
        make_synth();
        printf("=== R0571 T-LIFE: the board's sequence of machine lifetimes (spec 13.3a), %u fields each ===\n", (unsigned)fields);
        for (k = 0u; k < 4u; k++) {
            memset(&m, 0, sizeof m);
            if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, synth, (uint32_t)sizeof synth) != AM_OK || am_machine_reset(&m) != AM_OK
                || am_machine_shutdown(&m) != AM_OK) { printf("  [FAIL] the self-test lifetime\n"); return 3; }
            if (!run(P[k], 0, fields, ha, &na)) { printf("  [FAIL] forward %s: the run failed\n", PN[k]); fails++; continue; }
            memset(&m, 0, sizeof m);
            if (!run(P[k], 0, fields, hb, &nb)) { printf("  [FAIL] fresh %s: the run failed\n", PN[k]); fails++; continue; }
            { char w[96]; snprintf(w, sizeof w, "(i) forward: self-test, shutdown, then %s", PN[k]); if (!compare(w, na, nb)) fails++; }
        }
        memset(&m, 0, sizeof m);
        if (!run(P[3], 0, fields, ha, &na) || am_machine_shutdown(&m) != AM_OK) { printf("  [FAIL] reverse: the df1_df3 lifetime\n"); return 3; }
        printf("  [INFO] reverse: the a500_pal_df1_df3 lifetime ran %u fields (%u barriers) and was shut down\n", (unsigned)fields, (unsigned)na);
        if (!run(P[0], 1, fields, ha, &na)) { printf("  [FAIL] reverse: the a500_pal lifetime failed\n"); return 3; }
        memset(&m, 0, sizeof m);
        if (!run(P[0], 1, fields, hb, &nb)) { printf("  [FAIL] reverse: the fresh a500_pal run failed\n"); return 3; }
        if (!compare("(ii) reverse: a500_pal_df1_df3, shutdown, then am_machine_init (a500_pal)", na, nb)) fails++;
        printf("T-LIFE: %s\n", fails ? "FAIL" : "PASS");
        return fails ? 1 : 0;
    }
    if (argc >= 5 && !strcmp(argv[1], "df1only")) {
        am_display_sink_t ds;
        uint8_t prev = 0xFFu, p;
        unsigned sel = 0u, steps = 0u, reads = 0u, outside = 0u, nb1 = 0u, fsel = 0u, mon = 0u, pm = 0u;
        uint32_t f, curf = 0xFFFFFFFFu, chng_clear = 0xFFFFFFFFu, burst = 0xFFFFFFFFu, next_mem = 1000u;
        static uint32_t fall[8192]; unsigned nfall = 0u;
        uint8_t prev_active = 0u;

        fields = (uint32_t)strtoul(argv[4], 0, 10);
        if (!load(argv[2], rom, sizeof rom) || !load(argv[3], med1.bytes, sizeof med1.bytes)) { fprintf(stderr, "cannot read the ROM or the ADF\n"); return 2; }
        memset(&m, 0, sizeof m);
        if (am_machine_init_with_profile(&m, &am_machine_profile_a500_pal_df1) != AM_OK || am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK
            || am_machine_reset(&m) != AM_OK || am_machine_disk_insert_unit(&m, 1u, &med1) != AM_OK) { puts("compose failed"); return 3; }
        memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = NULL;
        g_fh = 0xcbf29ce484222325ull;
        (void)am_machine_attach_display_sink(&m, &ds);
        printf("=== R0571 K-DF1ONLY (spec 13.5a; recorded, not asserted): a500_pal_df1, DF0 empty, a diskette in DF1, %u fields ===\n", (unsigned)fields);
        while (m.timing.frame < fields) {
            if (am_machine_step(&m) != AM_OK) { printf("step failed at field %u\n", (unsigned)m.timing.frame); return 4; }
            f = m.timing.frame;
            if (f != curf) { if (fsel >= 30u && burst == 0xFFFFFFFFu) burst = curf; if (fsel >= 30u) nb1++; fsel = 0u; curf = f; }
            p = am_chipset_disk_drive_pins(&m.chipset);
            if ((p & 0x10u) == 0u && (prev & 0x10u) != 0u) { sel++; fsel++; if (nfall < 8192u) fall[nfall++] = f; }
            if ((p & 0x10u) == 0u && (p & 0x01u) == 0u && (prev & 0x01u) != 0u) steps++;
            if (m.ext[0].motor && !pm) mon++;
            pm = m.ext[0].motor;
            if (m.chipset.dsk_active && !prev_active && (m.chipset.dsk_len & AM_CHIPSET_DSKLEN_WRITE) == 0u && (p & 0x78u) == 0x68u) reads++;
            prev_active = m.chipset.dsk_active;
            prev = p;
            if (m.ext[0].medium && m.ext[0].chng == 0u && chng_clear == 0xFFFFFFFFu) chng_clear = f;
            if (f >= next_mem) { memfree("t"); next_mem += 1000u; }
        }
        for (k = 0u; k < nfall; k++) if (fall[k] != burst) outside++;
        (void)am_machine_detach_display_sink(&m);
        printf("  DF1: select falls %u; identification burst at field %d (%u field(s) with 30+ falls); falls outside it %u; steps while selected %u; "
               "motor on %u; track reads with DF1 alone selected %u\n", sel, burst == 0xFFFFFFFFu ? -1 : (int)burst, nb1, outside, steps, mon, reads);
        printf("  DF1: CHNG* cleared at field %d; medium %s; cylinder %u\n", chng_clear == 0xFFFFFFFFu ? -1 : (int)chng_clear,
               m.ext[0].medium ? "in" : "none", (unsigned)m.ext[0].cyl);
        printf("  DF0: medium %s, select falls not counted; the frame hash last changed at field %u of %u (%s)\n", m.drive.medium ? "in" : "none",
               (unsigned)g_last_change, (unsigned)g_fields_seen, (g_fields_seen > 0u && g_last_change + 300u < g_fields_seen) ? "stable for its last 300+ fields" : "still changing");
        memfree("end");
        printf("K-DF1ONLY: recorded\n");
        return 0;
    }
    fprintf(stderr, "usage: %s life ROM FIELDS | df1only ROM ADF FIELDS\n", argv[0]);
    return 2;
}
