/* field_cost_r3.c - R0581 Gate 3 ROUND 3 instrument (his "c: tutt'e due in parallelo", 2026-12-07; docs/gate3/round3_design.txt section 1). Model in force: Opus 5.5.
 * HOST ONLY, RELATIVE. The host machine (aminds_machine, the shipped machine) runs a title from power-on; its display sink feeds every delivered line,
 * IN SITU, to the REAL driver's sink (am_fb_rpi4.c of the tree, or R0580's base copy, built by run_field_cost_r3.sh with common_fh.sh's substitutions) in
 * the flip core's started mode (five buffers, the draw index D rotating at every presentation unit: LACE clear every field, LACE set at the long field of
 * a pair, as main.c's ks_cut), and at every presentation unit cleans the closed buffer exactly as fb_clean_lines_nohook does (dsb sy; dc cvac per 64-byte
 * line over clean_rows x pitch; dsb sy). It prints ONE LINE PER FIELD:
 *   F field mach_ns draw_ns clean_ns lines inwin units_min units_max short lace lof l311 l312 resets
 * mach_ns = the field's host time outside the draw and the clean (the machine's own work, the proxy of the bus process's load); draw_ns = the summed time
 * of the driver's on_line calls of the field; clean_ns = the clean at the field's end (0 when no presentation unit closes); lines = lines delivered;
 * inwin = lines whose vpos is in the frame's window (29..312 tall, 44..300 512); short = lines with units < 908; l311/l312 = whether vpos 311 / 312 arrived;
 * resets = lines flagged as carrying a RESET (flags bit 0). Nothing about a pixel is printed. The ROM and the ADF are read in place, never copied.
 * Usage: field_cost_r3 ROM ADF FIELDS */
#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_present.h"
#include "am_fb_rpi4.h"
#include "fake_fw.h"
void uart0_puts(const char *s) { (void)s; }

#ifndef R3_TALL
#error "R3_TALL must be 1 (the tree's tall frame) or 0 (R0580's 512 frame)"
#endif
#if R3_TALL
#define R3_GRANT_H 572u
#define R3_VIRT_H 3000u
#define R3_CLEAN_ROWS(fb) am_fb_rpi4_clean_rows(fb)
#define R3_W0 29u
#define R3_W1 312u
#else
#define R3_GRANT_H 512u
#define R3_VIRT_H 2560u
#define R3_CLEAN_ROWS(fb) ((fb)->height)
#define R3_W0 44u
#define R3_W1 300u
#endif

static am_machine_t g_m;
static am_present_log_t g_plog;
static am_disk_medium_t g_medium;
static unsigned char g_rom[1u << 20];
static am_fb_rpi4_t g_fb;
static am_display_sink_t g_drv;

static inline uint64_t ns_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec; }

typedef struct {
    uint64_t draw_ns, clean_ns;
    uint32_t lines, inwin, umin, umax, nshort, l311, l312, resets;
    int done;
} fstat_t;
static fstat_t g_f;

static void clean_buf(uint32_t idx)
{
    uintptr_t p = (uintptr_t)g_fb.base + (uintptr_t)idx * g_fb.height * g_fb.pitch;
    uintptr_t e = p + (uintptr_t)R3_CLEAN_ROWS(&g_fb) * g_fb.pitch;
    __asm__ volatile("dsb sy" ::: "memory");
    for (p &= ~(uintptr_t)63u; p < e; p += 64u) __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
    __asm__ volatile("dsb sy" ::: "memory");
}

static void on_line(void *ctx, const am_display_line_t *l)
{
    uint64_t a;
    (void)ctx;
    g_f.lines++;
    if (l->vpos >= R3_W0 && l->vpos <= R3_W1) g_f.inwin++;
    if (l->units < g_f.umin) g_f.umin = l->units;
    if (l->units > g_f.umax) g_f.umax = l->units;
    if (l->units < 908u) g_f.nshort++;
    if (l->vpos == 311u) g_f.l311 = 1u;
    if (l->vpos == 312u) g_f.l312 = 1u;
    if (l->flags & 1u) g_f.resets++;
    a = ns_now();
    g_drv.on_line(g_drv.ctx, l);
    g_f.draw_ns += ns_now() - a;
}

static void on_frame(void *ctx)
{
    unsigned lace = g_plog.field_lace & 1u, lof = g_plog.field_lof & 1u;
    (void)ctx;
    am_fb_rpi4_set_field(&g_fb, lace, lof);   /* main.c's ks_cut: the marker's parity, before the next field's window lines */
    if (!lace || lof) {                        /* a presentation unit closes: D is cleaned and the next buffer drawn (ks_cut + publish) */
        uint32_t closed = g_fb.fc.d;
        uint64_t a = ns_now();
        clean_buf(closed);
        g_f.clean_ns = ns_now() - a;
        g_fb.fc.d = (closed + 1u) % g_fb.fc_nbuf;
    }
    g_f.done = 1;
}
static void on_sample(void *ctx, int16_t l, int16_t r) { (void)ctx; (void)l; (void)r; }

static int load(const char *p, unsigned char *b, size_t cap, size_t *got)
{
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    *got = fread(b, 1, cap, f);
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    am_display_sink_t ds; am_audio_sink_t as; am_line_t ln; am_line_watch_t w;
    size_t rl = 0, al = 0; uint32_t field = 0, nf; uint64_t t0;
    if (argc < 4) { fprintf(stderr, "usage: field_cost_r3 ROM ADF FIELDS\n"); return 2; }
    nf = (uint32_t)strtoul(argv[3], 0, 10);
    if (fw_map()) return 1;
    { fw_step_t st[1] = {{FW_GRANT, 784u, R3_GRANT_H, R3_VIRT_H}}; fw_reset(st, 1); if (am_fb_rpi4_init(&g_fb)) { fprintf(stderr, "init refused\n"); return 1; } }
    if (g_fb.height != R3_GRANT_H || g_fb.fc_nbuf != 5u) { fprintf(stderr, "grant: height %u nbuf %u\n", (unsigned)g_fb.height, (unsigned)g_fb.fc_nbuf); return 1; }
    am_fb_rpi4_fc_start(&g_fb, 0u);
    g_drv = am_fb_rpi4_sink(&g_fb);
    if (am_machine_init(&g_m) != AM_OK) return 3;
    if (load(argv[1], g_rom, sizeof g_rom, &rl) || am_memory_load_rom(&g_m.memory, g_rom, (uint32_t)rl) != AM_OK) { fprintf(stderr, "rom\n"); return 2; }
    memset(&ln, 0, sizeof ln);
    if (am_line_attach(&g_m, &ln) != AM_OK) return 3;
    if (am_machine_reset(&g_m) != AM_OK) return 3;
    if (load(argv[2], g_medium.bytes, sizeof g_medium.bytes, &al) || al != AM_DISK_MEDIUM_BYTES || am_machine_disk_insert(&g_m, &g_medium) != AM_OK) { fprintf(stderr, "adf\n"); return 2; }
    ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = 0; (void)am_machine_attach_display_sink(&g_m, &ds);
    as.on_sample = on_sample; as.ctx = 0; (void)am_machine_attach_audio_sink(&g_m, &as);
    (void)am_machine_present_start(&g_m, &g_plog);
    am_line_watch_init(&w, &g_m);
    printf("# field_cost_r3 tall=%d grant 784x%u pitch %u nbuf %u clean_rows %u; columns: F field mach_ns draw_ns clean_ns lines inwin units_min units_max short lace lof l311 l312 resets\n",
           R3_TALL, (unsigned)g_fb.height, (unsigned)g_fb.pitch, (unsigned)g_fb.fc_nbuf, (unsigned)R3_CLEAN_ROWS(&g_fb));
    memset(&g_f, 0, sizeof g_f); g_f.umin = 0xFFFFu;
    t0 = ns_now();
    while (field < nf) {
        if (am_machine_line_advance(&g_m, &ln) != AM_OK) { printf("ERROR advance at field %u\n", (unsigned)field); return 3; }
        (void)am_line_watch_step(&w, &g_m);
        if (am_machine_line_barriers(&g_m, &ln) != AM_OK) { printf("ERROR barriers at field %u\n", (unsigned)field); return 3; }
        if (g_f.done) {
            uint64_t t1 = ns_now(), tot = t1 - t0;
            uint64_t mach = tot > g_f.draw_ns + g_f.clean_ns ? tot - g_f.draw_ns - g_f.clean_ns : 0u;
            printf("F %u %llu %llu %llu %u %u %u %u %u %u %u %u %u %u\n", (unsigned)field, (unsigned long long)mach, (unsigned long long)g_f.draw_ns,
                   (unsigned long long)g_f.clean_ns, (unsigned)g_f.lines, (unsigned)g_f.inwin, (unsigned)g_f.umin, (unsigned)g_f.umax, (unsigned)g_f.nshort,
                   (unsigned)(g_plog.field_lace & 1u), (unsigned)(g_plog.field_lof & 1u), (unsigned)g_f.l311, (unsigned)g_f.l312, (unsigned)g_f.resets);
            memset(&g_f, 0, sizeof g_f); g_f.umin = 0xFFFFu;
            field++;
            t0 = ns_now();
        }
    }
    return 0;
}
