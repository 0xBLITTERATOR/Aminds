/*
 * eon_wolf_frames.c - RESEARCH ONLY (Roadmap §6, branch research-eon-wolf).
 * NOT wired into CMake. Boots Kickstart + disk A on the host machine model
 * (am_machine_step, display sink attached) and writes PPM frames (912 wide,
 * local scratch only, never committed) every N fields in [F0, F1). Optional
 * guest pokes (--poke F addr32 value32, a DIAGNOSTIC change to the guest's
 * own data through the untimed storage path, applied once at the first step
 * of field F) let a hypothesis about the demo's script be tested.
 * BUILD: gcc -O2 -I include -o eon_wolf_frames tools/research/eon_wolf_frames.c <build>/libaminds_machine.a
 * USE:   eon_wolf_frames <rom> <adf> <f0> <f1> <every> <dir> [--poke F addr val]...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"

static am_machine_t m;
static am_disk_medium_t medA;
static uint8_t rom[262144];
static uint16_t rows[314][912]; static uint16_t runits[314]; static unsigned nlines; static int fdone;
static void on_line(void *ctx, const am_display_line_t *l)
{
    (void)ctx; nlines++;
    if (l->vpos < 314u) { unsigned n = l->units > 912u ? 912u : l->units; memcpy(rows[l->vpos], l->colour, n * 2u); runits[l->vpos] = (uint16_t)n; }
}
static void on_frame(void *ctx) { (void)ctx; fdone = 1; }
static int load(const char *p, void *buf, size_t n)
{
    FILE *f = fopen(p, "rb"); size_t got;
    if (!f) { perror(p); return -1; }
    got = fread(buf, 1, n, f); fclose(f);
    return got == n ? 0 : -1;
}
static struct { uint32_t f, a, v; int done; } pk[16]; static int npk;
int main(int argc, char **argv)
{
    uint32_t f0, f1, every, field = 0; const char *dir; int i; am_display_sink_t ds;
    if (argc < 7) return 2;
    if (load(argv[1], rom, sizeof rom) || load(argv[2], medA.bytes, sizeof medA.bytes)) return 2;
    f0 = strtoul(argv[3], 0, 10); f1 = strtoul(argv[4], 0, 10); every = strtoul(argv[5], 0, 10); dir = argv[6];
    for (i = 7; i + 3 < argc + 0 && !strcmp(argv[i], "--poke"); i += 4) { pk[npk].f = strtoul(argv[i+1], 0, 10); pk[npk].a = strtoul(argv[i+2], 0, 16); pk[npk].v = strtoul(argv[i+3], 0, 16); npk++; }
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &medA) != AM_OK) return 3;
    ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = NULL; (void)am_machine_attach_display_sink(&m, &ds);
    while (field < f1) {
        int q;
        for (q = 0; q < npk; q++) if (!pk[q].done && m.timing.frame >= pk[q].f) {
            int b; for (b = 0; b < 4; b++) (void)am_memory_storage_write8(&m.memory, pk[q].a + (uint32_t)b, (uint8_t)(pk[q].v >> (24 - 8 * b)));
            pk[q].done = 1; printf("POKE f=%u v=%u [%06X]=%08X\n", m.timing.frame, m.timing.vpos, pk[q].a, pk[q].v);
        }
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED\n"); return 4; }
        if (fdone) {
            fdone = 0;
            if (field >= f0 && ((field - f0) % every) == 0u) {
                char path[1024]; FILE *f; unsigned y, x;
                snprintf(path, sizeof path, "%s/f%06u.ppm", dir, (unsigned)field);
                f = fopen(path, "wb");
                if (f) { fprintf(f, "P6\n912 %u\n255\n", nlines > 314u ? 314u : nlines);
                    for (y = 0; y < nlines && y < 314u; y++) for (x = 0; x < 912u; x++) { uint16_t c = x < runits[y] ? rows[y][x] : 0u; unsigned char rgb[3];
                        rgb[0] = (unsigned char)(((c >> 8) & 15u) * 17u); rgb[1] = (unsigned char)(((c >> 4) & 15u) * 17u); rgb[2] = (unsigned char)((c & 15u) * 17u); fwrite(rgb, 1, 3, f); }
                    fclose(f); }
            }
            nlines = 0; field++;
        }
    }
    return 0;
}
