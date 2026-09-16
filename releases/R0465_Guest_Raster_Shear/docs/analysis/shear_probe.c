/* R0465 Gate 0 scratch probe - ks_disk_run.c's run, plus per-line register
 * snapshots and a Copper list decode. Writes NO medium copy and NO RAM dump. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"

static am_machine_t g_m;
static am_disk_medium_t g_medium;
static unsigned char g_rom[262144];
static uint16_t g_frame[312][912];
static uint8_t  g_codes[312][912];
static uint16_t g_units[312];
static unsigned long g_frames;
static int g_snap_on;
static FILE *g_snap;

typedef struct { uint32_t pt0, pt1; uint16_t con0, con1, dstrt, dstop, wstrt, wstop; int16_t m1, m2; uint32_t coppc; } snap_t;
static snap_t g_prev;

static void on_line(void *ctx, const am_display_line_t *l)
{
    am_machine_t *m = (am_machine_t *)ctx; unsigned i;
    if (l->vpos < 312) {
        g_units[l->vpos] = l->units;
        for (i = 0; i < l->units && i < 912; i++) { g_frame[l->vpos][i] = l->colour[i]; g_codes[l->vpos][i] = l->code[i]; }
    }
    if (g_snap_on && g_snap) {
        snap_t s;
        s.pt0 = m->chipset.bpl_pt[0]; s.pt1 = m->chipset.bpl_pt[1];
        s.con0 = m->chipset.bplcon0; s.con1 = m->chipset.bplcon1;
        s.dstrt = m->chipset.ddfstrt; s.dstop = m->chipset.ddfstop;
        s.wstrt = m->chipset.diwstrt; s.wstop = m->chipset.diwstop;
        s.m1 = m->chipset.bpl1mod; s.m2 = m->chipset.bpl2mod; s.coppc = m->chipset.cop_pc;
        fprintf(g_snap, "v=%3u units=%u pt0=%06X(+%ld) pt1=%06X(+%ld) con0=%04X con1=%04X ddf=%04X/%04X diw=%04X/%04X mod=%d/%d coppc=%06X\n",
                l->vpos, l->units, s.pt0, (long)s.pt0 - (long)g_prev.pt0, s.pt1, (long)s.pt1 - (long)g_prev.pt1,
                s.con0, s.con1, s.dstrt, s.dstop, s.wstrt, s.wstop, s.m1, s.m2, s.coppc);
        g_prev = s;
    }
}
static void on_frame(void *ctx) { (void)ctx; g_frames++; }

static void dump_ppm(const char *path)
{
    FILE *f = fopen(path, "wb"); unsigned y, x;
    if (!f) return;
    fprintf(f, "P6\n912 312\n255\n");
    for (y = 0; y < 312; y++) for (x = 0; x < 912; x++) {
        uint16_t c = g_frame[y][x];
        unsigned char rgb[3] = { (unsigned char)(((c >> 8) & 15) * 17), (unsigned char)(((c >> 4) & 15) * 17), (unsigned char)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}
static void dump_codes(const char *path)
{
    FILE *f = fopen(path, "wb"); unsigned y;
    if (!f) return;
    for (y = 0; y < 312; y++) fwrite(g_codes[y], 1, 912, f);
    fclose(f);
}

static void copper_dump(am_machine_t *m, FILE *out)
{
    uint32_t a = m->chipset.cop1lc; unsigned n;
    fprintf(out, "# copper list at COP1LC=%06X (cop_pc now %06X)\n", (unsigned)a, (unsigned)m->chipset.cop_pc);
    for (n = 0; n < 400; n++) {
        uint16_t w1 = 0, w2 = 0;
        (void)am_memory_storage_read16(&m->memory, a, &w1);
        (void)am_memory_storage_read16(&m->memory, a + 2, &w2);
        if ((w1 & 1u) == 0u) {
            fprintf(out, "%06X: MOVE  $%03X <- $%04X\n", (unsigned)a, (unsigned)(w1 & 0x1FEu), (unsigned)w2);
        } else if ((w2 & 1u) == 0u) {
            fprintf(out, "%06X: WAIT  v=%02X h=%02X  mask v=%02X h=%02X %s\n", (unsigned)a, (unsigned)(w1 >> 8), (unsigned)(w1 & 0xFE), (unsigned)((w2 >> 8) & 0x7F), (unsigned)(w2 & 0xFE), (w2 & 0x8000) ? "" : "BFD=0");
            if (w1 == 0xFFFFu && w2 == 0xFFFEu) { fprintf(out, "# end\n"); break; }
        } else {
            fprintf(out, "%06X: SKIP  v=%02X h=%02X  mask v=%02X h=%02X\n", (unsigned)a, (unsigned)(w1 >> 8), (unsigned)(w1 & 0xFE), (unsigned)((w2 >> 8) & 0x7F), (unsigned)(w2 & 0xFE));
        }
        a += 4;
    }
}

int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr; am_display_sink_t sink;
    unsigned long long limit; char path[512]; const char *prefix; unsigned snapA, snapB;
    if (argc < 7) { fprintf(stderr, "usage: %s rom frames adf|- prefix snapA snapB\n", argv[0]); return 1; }
    frames = (unsigned)atoi(argv[2]); prefix = argv[4]; snapA = (unsigned)atoi(argv[5]); snapB = (unsigned)atoi(argv[6]);
    f = fopen(argv[1], "rb"); if (!f) return 1; n = fread(g_rom, 1, sizeof g_rom, f); fclose(f);
    if (strcmp(argv[3], "-") != 0) {
        f = fopen(argv[3], "rb"); if (!f) return 1;
        if (fread(g_medium.bytes, 1, sizeof g_medium.bytes, f) != AM_DISK_MEDIUM_BYTES) { fclose(f); return 1; }
        fclose(f);
    }
    if (am_machine_init(m) != AM_OK) return 1;
    if (am_memory_load_rom(&m->memory, g_rom, (uint32_t)n) != AM_OK) return 2;
    if (am_machine_reset(m) != AM_OK) return 1;
    if (strcmp(argv[3], "-") != 0 && am_machine_disk_insert(m, &g_medium) != AM_OK) return 3;
    sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = m;
    (void)am_machine_attach_display_sink(m, &sink);
    for (fr = 1; fr <= frames; fr++) {
        limit = (unsigned long long)fr * AM_TIMING_CCK_PER_FRAME_PAL;
        if (fr == snapA || fr == snapB) {
            snprintf(path, sizeof path, "%s_lines_f%05u.txt", prefix, fr); g_snap = fopen(path, "w"); g_snap_on = 1;
            memset(&g_prev, 0, sizeof g_prev);
        }
        while (m->timing.cck < limit) {
            if (am_machine_step(m) != AM_OK) { printf("step failed\n"); return 4; }
        }
        if (fr == snapA || fr == snapB) {
            g_snap_on = 0; if (g_snap) { fclose(g_snap); g_snap = NULL; }
            snprintf(path, sizeof path, "%s_f%05u.ppm", prefix, fr); dump_ppm(path);
            snprintf(path, sizeof path, "%s_codes_f%05u.bin", prefix, fr); dump_codes(path);
            snprintf(path, sizeof path, "%s_copper_f%05u.txt", prefix, fr); f = fopen(path, "w");
            if (f) {
                fprintf(f, "# frame %u cck=%llu bplcon0=%04X bplcon1=%04X bplcon2=%04X diw=%04X/%04X ddf=%04X/%04X mod=%d/%d dmacon=%04X\n", fr,
                        (unsigned long long)m->timing.cck, m->chipset.bplcon0, m->chipset.bplcon1, m->chipset.bplcon2,
                        m->chipset.diwstrt, m->chipset.diwstop, m->chipset.ddfstrt, m->chipset.ddfstop, m->chipset.bpl1mod, m->chipset.bpl2mod, m->chipset.dmacon);
                copper_dump(m, f); { uint32_t save = m->chipset.cop1lc; m->chipset.cop1lc = m->chipset.cop2lc; fprintf(f, "# ---- COP2LC list\n"); copper_dump(m, f); m->chipset.cop1lc = save; } fclose(f);
            }
            printf("frame %u snapshot written\n", fr); fflush(stdout);
        }
    }
    printf("done: frames=%lu pc=%06X bplcon0=%04X\n", g_frames, (unsigned)m->cpu.pc, m->chipset.bplcon0);
    (void)am_machine_shutdown(m);
    return 0;
}
