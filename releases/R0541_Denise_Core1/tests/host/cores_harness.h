/*
 * cores_harness.h - R0541's shared test harness (specs/denise_core1_host.md section 3, "Shared harness"; ADR-0080, RATIFIED by
 * Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi.").
 *
 *   - the synthetic ROMs: R0528's synth_rom.h BY INCLUDE PATH (R0522's run B and the parked loop, the recipe of the frozen test), plus
 *     this release's four-channel blit rom_nasty_blit4 (BLTCON0 0x0FCA: A, B, C, D, the pointers and modulos as docs/prototype/p_step.c
 *     writes them) and the two recipes built on it: run S (a delay, then a 128 x 64-word four-channel blit: a field that wraps ONCE with
 *     lines closing after the wrap in the same step) and run F (the 1024 x 64-word four-channel blit: 1,170 lines in one step);
 *   - a recording sink that tags every callback with the index of the step it falls in, P-FA's row chain, and AN EMULATION OF THE
 *     EXPORTER'S F LINE (tools/refexport/refexport.c:142-169 and :519-528): frame_hash and frame_lines accumulate in on_line (the row's
 *     vpos stamped 0 when its flags carry the RESET bit, as the new-machine exporter does), on_frame only sets field_done, and the F line
 *     (frame_hash, audio_hash, audio_samples, frame_lines, the per-row hashes) is emitted AFTER the step, by hx_after_step;
 *   - the drivers: the serial logged schedule, the late-replay driver of T-FA (the test-only deferred schedule with the log attached by
 *     hand), and the title loader (the Kickstart ROM and the diskettes read IN PLACE from /home/francesco/Amiga_ROM and
 *     /home/francesco/Amiga_Floppy; a missing file FAILS, it is never a skip);
 *   - under AM_CORES (the cores libraries define it PUBLIC): the cores schedule's harness (cores_live.h's worker and clocks come from
 *     tools/refexport/rx_cores.c, the one implementation the exporter's cores mode uses too).
 *
 * Static storage only for machines and logs (the ON machine is about 5 MB). No ROM, ADF or firmware byte is written anywhere.
 */
#ifndef R0541_CORES_HARNESS_H
#define R0541_CORES_HARNESS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_disk_medium.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"   /* a test that uses one recipe only: synth_rom.h's helpers are file-static */
#include "synth_rom.h"   /* releases/R0528_Presentation/tests/host/ by include path (R0522's recipes) */
#pragma GCC diagnostic pop

/* ------------------------------------------------------------------ results */
#define HX_FN static __attribute__((unused))
static unsigned hx_pass_n, hx_fail_n;
#define HX_CHECK(cond, ...) do { if (cond) { hx_pass_n++; printf("  [PASS] "); } else { hx_fail_n++; printf("  [FAIL] "); } \
                                 printf(__VA_ARGS__); printf("\n"); fflush(stdout); } while (0)
HX_FN int hx_finish(const char *name)
{
    printf("%s: %u checks, %u failures\n", name, hx_pass_n + hx_fail_n, hx_fail_n);
    return hx_fail_n == 0u ? 0 : 1;
}

/* ------------------------------------------------------------------ the synthetic ROMs */
HX_FN void hx_setw(asm_t *a, uint16_t reg, uint16_t v) { w16(a, 0x3D7C); w16(a, v); w16(a, reg); }      /* move.w #v,reg(a6) */
HX_FN void hx_setl(asm_t *a, uint16_t reg, uint32_t v) { w16(a, 0x2D7C); w32(a, v); w16(a, reg); }      /* move.l #v,reg(a6) */
/* the four-channel nasty blit (docs/prototype/p_step.c): BLTCON0 con0, pointers C 0x50000, B 0x30000, A 0x10000, D 0x20000, all
 * modulos 0, masks 0xFFFF; BLTSIZE starts it; the 68000 then waits for the bus with a write */
HX_FN void rom_nasty_blit4(asm_t *a, uint16_t con0, uint16_t bltsize)
{
    hx_setw(a, 0x0096, 0x8640);                                        /* DMACON: SET BLTPRI DMAEN BLTEN */
    hx_setw(a, 0x0040, con0); hx_setw(a, 0x0042, 0x0000); hx_setw(a, 0x0044, 0xFFFF); hx_setw(a, 0x0046, 0xFFFF);
    hx_setw(a, 0x0060, 0); hx_setw(a, 0x0062, 0); hx_setw(a, 0x0064, 0); hx_setw(a, 0x0066, 0);
    hx_setl(a, 0x0048, 0x00050000u); hx_setl(a, 0x004C, 0x00030000u); hx_setl(a, 0x0050, 0x00010000u); hx_setl(a, 0x0054, 0x00020000u);
    hx_setw(a, 0x0058, bltsize);
    w16(a, 0x33C0); w32(a, 0x00030000u);                                /* move.w d0,$30000 */
}
/* run S (p_fa_rev2.out): F 1 = 390 lines, F 2 = 234 on the serial schedule (the blit's step closes the field and 78 more lines) */
HX_FN void rom_run_s(unsigned char *rom) { asm_t a; rom_init(&a, rom); rom_delay(&a, 14000u); rom_nasty_blit4(&a, 0x0FCA, 0x2000); rom_park(&a); }
/* run F (p_step.out): one step closes 1,170 lines */
HX_FN void rom_run_f(unsigned char *rom) { asm_t a; rom_init(&a, rom); rom_delay(&a, 14000u); rom_nasty_blit4(&a, 0x0FCA, 0x0000); rom_park(&a); }

/* ------------------------------------------------------------------ the recorder and the exporter's F line */
#define HX_FNV 1469598103934665603ull
HX_FN uint64_t hx_fnvb(uint64_t h, const void *p, size_t n) { const unsigned char *b = (const unsigned char *)p; while (n--) { h ^= *b++; h *= 1099511628211ull; } return h; }
HX_FN uint64_t hx_fnv64(uint64_t h, uint64_t v) { h ^= v; h *= 1099511628211ull; return h; }   /* P-FA's chain step */

typedef struct { uint64_t step; uint32_t field; uint64_t frame_hash, audio_hash, rows_hash; uint32_t samples, lines; } hx_fline_t;
enum { HX_EV_LINE = 1, HX_EV_SAMPLE = 2, HX_EV_FRAME = 3 };
typedef struct { uint8_t kind; uint64_t step; uint64_t h; } hx_ev_t;
typedef struct hx_rec {
    uint64_t step;                                   /* the step in progress, set by the driver */
    uint64_t n_line, n_frame, n_sample, chain;       /* P-FA's counters and its row chain (fa_unit.c) */
    uint64_t frame_hash, audio_hash; uint32_t frame_lines, audio_samples; uint64_t row_hash[320]; int field_done;
    uint32_t field;
    hx_fline_t *fl; size_t nfl, capfl;
    hx_ev_t *ev; size_t nev, capev; int keep_events;
    uint64_t fd_step[64]; unsigned nfd;
    uint64_t g2_total;                               /* fa_g2.c's total over (frame_hash, frame_lines) */
    am_machine_t *m;
} hx_rec_t;

HX_FN void hx_rec_init(hx_rec_t *r, int keep_events)
{
    free(r->fl); free(r->ev);
    memset(r, 0, sizeof *r);
    r->chain = 0u; r->frame_hash = HX_FNV;   /* P-FA's chain starts at 0 (fa_unit.c's static rec_t) */ r->audio_hash = HX_FNV; r->g2_total = HX_FNV; r->keep_events = keep_events;
}
HX_FN void hx_ev_push(hx_rec_t *r, uint8_t kind, uint64_t h)
{
    if (!r->keep_events) return;
    if (r->nev == r->capev) { r->capev = r->capev ? r->capev * 2u : 65536u; r->ev = (hx_ev_t *)realloc(r->ev, r->capev * sizeof *r->ev); if (!r->ev) { puts("out of memory"); exit(2); } }
    r->ev[r->nev].kind = kind; r->ev[r->nev].step = r->step; r->ev[r->nev].h = h; r->nev++;
}
HX_FN void hx_on_line(void *ctx, const am_display_line_t *l)
{
    hx_rec_t *r = (hx_rec_t *)ctx;
    uint16_t vpos = l->vpos, units = l->units; uint64_t rh; unsigned i;
    uint64_t c = r->chain;
    c = hx_fnv64(c, l->vpos); c = hx_fnv64(c, l->units); c = hx_fnv64(c, l->frame); c = hx_fnv64(c, l->flags);
    for (i = 0; i < l->units; i++) c = hx_fnv64(c, l->colour[i]);
    r->chain = c; r->n_line++;
    if (l->flags & 1u) vpos = 0u;                    /* refexport.c:146 (R0528, ADR-0072 D7) */
    rh = HX_FNV; rh = hx_fnvb(rh, &vpos, 2); rh = hx_fnvb(rh, &units, 2); rh = hx_fnvb(rh, l->colour, (size_t)units * 2u);
    r->frame_hash = hx_fnvb(r->frame_hash, &vpos, 2); r->frame_hash = hx_fnvb(r->frame_hash, &units, 2);
    r->frame_hash = hx_fnvb(r->frame_hash, l->colour, (size_t)units * 2u);
    if (r->frame_lines < 320u) r->row_hash[r->frame_lines] = rh;
    r->frame_lines++;
    hx_ev_push(r, HX_EV_LINE, hx_fnv64(rh, ((uint64_t)l->serial << 1) ^ l->frame));
}
HX_FN void hx_on_frame(void *ctx)
{
    hx_rec_t *r = (hx_rec_t *)ctx;
    r->field_done = 1; r->n_frame++;
    if (r->nfd < 64u) r->fd_step[r->nfd++] = r->step;
    hx_ev_push(r, HX_EV_FRAME, 0u);
}
HX_FN void hx_on_sample(void *ctx, int16_t left, int16_t right)
{
    hx_rec_t *r = (hx_rec_t *)ctx; int16_t v[2]; v[0] = left; v[1] = right;
    r->audio_hash = hx_fnvb(r->audio_hash, v, sizeof v); r->audio_samples++; r->n_sample++;
    hx_ev_push(r, HX_EV_SAMPLE, ((uint64_t)(uint16_t)left << 16) | (uint16_t)right);
}
/* refexport.c:519-528: the F line is closed after the step in which on_frame fired, over every row delivered by the step's end */
HX_FN void hx_after_step(hx_rec_t *r)
{
    hx_fline_t *f; uint32_t n, i; uint64_t rows = HX_FNV;
    if (!r->field_done) return;
    r->field_done = 0;
    if (r->nfl == r->capfl) { r->capfl = r->capfl ? r->capfl * 2u : 1024u; r->fl = (hx_fline_t *)realloc(r->fl, r->capfl * sizeof *r->fl); if (!r->fl) { puts("out of memory"); exit(2); } }
    n = r->frame_lines > 320u ? 320u : r->frame_lines;
    for (i = 0; i < n; i++) rows = hx_fnv64(rows, r->row_hash[i]);
    f = &r->fl[r->nfl++];
    f->step = r->step; f->field = r->field; f->frame_hash = r->frame_hash; f->audio_hash = r->audio_hash; f->rows_hash = rows;
    f->samples = r->audio_samples; f->lines = r->frame_lines;
    r->g2_total = hx_fnvb(r->g2_total, &r->frame_hash, 8); r->g2_total = hx_fnvb(r->g2_total, &r->frame_lines, 4);
    r->frame_hash = HX_FNV; r->audio_hash = HX_FNV; r->audio_samples = 0; r->frame_lines = 0; r->field++;
}
/* the F lines of two runs, line by line: returns the index of the first difference, or -1 when equal */
HX_FN long hx_fl_diff(const hx_rec_t *a, const hx_rec_t *b, int with_steps)
{
    size_t i, n = a->nfl < b->nfl ? a->nfl : b->nfl;
    for (i = 0; i < n; i++) {
        const hx_fline_t *x = &a->fl[i], *y = &b->fl[i];
        if (x->frame_hash != y->frame_hash || x->audio_hash != y->audio_hash || x->rows_hash != y->rows_hash ||
            x->samples != y->samples || x->lines != y->lines || (with_steps && x->step != y->step)) return (long)i;
    }
    return a->nfl == b->nfl ? -1L : (long)n;
}
/* [R0555 / ADR-0085 D1.3 (c), D4.9, D10.2 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): on the cores schedule an item reaches its
 * sink at a later step, in the same order, and the F partition is the serial one; so a cores run's F lines are compared with a serial
 * run's WITHOUT the step index, over the serial run's lines less the last (the lag at the stop: the final detach delivers the rest, which
 * the rows' chain and the counts still compare). Added where the harness lives; hx_fl_diff is unchanged for the comparisons that stay
 * valid (two runs of one schedule). Returns the index of the first difference, or -1.] */
HX_FN long hx_fl_prefix(const hx_rec_t *a, const hx_rec_t *b)
{
    size_t i, n = a->nfl > 0u ? a->nfl - 1u : 0u;
    if (b->nfl < n) return (long)b->nfl;
    for (i = 0; i < n; i++) {
        const hx_fline_t *x = &a->fl[i], *y = &b->fl[i];
        if (x->frame_hash != y->frame_hash || x->audio_hash != y->audio_hash || x->rows_hash != y->rows_hash || x->samples != y->samples || x->lines != y->lines) return (long)i;
    }
    return -1L;
}
HX_FN void hx_fl_print(const char *tag, const hx_rec_t *r, size_t max)
{
    size_t i;
    for (i = 0; i < r->nfl && i < max; i++)
        printf("    %s F %u step=%llu hash=%016llx lines=%u samples=%u rows=%016llx\n", tag, (unsigned)r->fl[i].field, (unsigned long long)r->fl[i].step,
               (unsigned long long)r->fl[i].frame_hash, (unsigned)r->fl[i].lines, (unsigned)r->fl[i].samples, (unsigned long long)r->fl[i].rows_hash);
}

/* ------------------------------------------------------------------ machines and drivers */
#define HX_STEP_CAP 2000000000ull   /* Workbench 1.3's boot takes about 48,000 steps a field: 40,000,000 was a test-authoring bug */
static am_display_sink_t hx_ds;
static am_audio_sink_t hx_as;
static unsigned char hx_rom[524288];
static uint32_t hx_rom_len;

HX_FN int hx_boot(am_machine_t *m, const unsigned char *rom, uint32_t rom_len, am_disk_medium_t *med)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK) { puts("  setup: am_machine_init failed"); return 0; }
    if (am_memory_load_rom(&m->memory, rom, rom_len) != AM_OK) { puts("  setup: am_memory_load_rom failed"); return 0; }
    if (am_machine_reset(m) != AM_OK) { puts("  setup: am_machine_reset failed"); return 0; }
    if (med != NULL && am_machine_disk_insert(m, med) != AM_OK) { puts("  setup: am_machine_disk_insert failed"); return 0; }
    return 1;
}
/* the sinks, then (log != NULL) the presentation log, as the exporter does (refexport.c:433-437) */
HX_FN int hx_attach(am_machine_t *m, hx_rec_t *r, am_present_log_t *log)
{
    static am_display_sink_t ds; static am_audio_sink_t as;   /* one machine at a time */
    r->m = m;
    ds.on_line = hx_on_line; ds.on_frame = hx_on_frame; ds.ctx = r;
    as.on_sample = hx_on_sample; as.ctx = r;
    hx_ds = ds; hx_as = as;
    if (am_machine_attach_display_sink(m, &hx_ds) != AM_OK || am_machine_attach_audio_sink(m, &hx_as) != AM_OK) { puts("  setup: sinks refused"); return 0; }
    if (log != NULL && am_machine_present_start(m, log) != AM_OK) { puts("  setup: am_machine_present_start refused"); return 0; }
    return 1;
}
/* steps until `fields` fields have closed; late != 0: T-FA's late-replay driver (at the end of every step the wait for every closed
 * record and the drain, the replay done by the caller's thread). Returns the number of steps, or 0 on a failed step. */
HX_FN uint64_t hx_run_fields(am_machine_t *m, hx_rec_t *r, uint64_t fields, int late)
{
    uint64_t steps = 0;
    while (m->bus.fields_closed < fields && steps < HX_STEP_CAP) {
        am_status_t st;
        r->step = steps;
        st = am_machine_step(m);
        if (st != AM_OK) { printf("  step %llu returned %d\n", (unsigned long long)steps, (int)st); return 0; }
        if (late) { am_bus_den_wait(&m->bus, m->bus.den_serial - 1u); am_bus_present(&m->bus); }
        hx_after_step(r);
        steps++;
    }
    if (m->bus.fields_closed < fields) { printf("  the step cap (%llu) was reached at field %llu of %llu - refusing to pass on a shorter run\n",
                                                (unsigned long long)HX_STEP_CAP, (unsigned long long)m->bus.fields_closed, (unsigned long long)fields); return 0; }
    return steps;
}

/* the end of a run: both sinks detached (each detach delivers what is pending to the current sink first: on the cores schedule the
 * display detach is the drain-sink, D8.4 site 5), so two runs are compared over every row and sample they produced */
HX_FN int hx_detach(am_machine_t *m)
{
    return am_machine_detach_display_sink(m) == AM_OK && am_machine_detach_audio_sink(m) == AM_OK;
}

#ifdef HX_WITH_RX
/* ------------------------------------------------------------------ the cores schedule (tools/refexport/rx_cores.c; the test links it) */
#include "rx_cores.h"
/* start the worker and the cores schedule on a logged machine; fewer than two CPUs is INVALID (exit 2), never a pass */
HX_FN int hx_cores_begin(am_machine_t *m, const rx_cores_cfg_t *cfg)
{
    int st = rx_cores_start(m, cfg, stdout);
    if (st == 2) { puts("INVALID: fewer than two CPUs - the host cores schedule needs two distinct CPUs (SPEC 3)"); exit(2); }
    return st == 0;
}
/* the end: detach both sinks (the display detach is the drain-sink), the quiesce, then the worker joined */
HX_FN int hx_cores_end(am_machine_t *m)
{
    int ok = hx_detach(m);
    am_status_t st = am_machine_cores_stop(m);
    if (st != AM_OK) printf("  am_machine_cores_stop returned %d\n", (int)st);
    rx_cores_stop(stdout);
    return ok && st == AM_OK;
}
HX_FN void hx_cfg(rx_cores_cfg_t *cfg, int delay_mode, uint64_t seed)
{
    rx_cores_cfg_default(cfg);
    cfg->delay_mode = delay_mode; cfg->seed = seed; cfg->deadline = RX_DEADLINE_NONE; cfg->watchdog_s = 60u;
}
#endif

/* ------------------------------------------------------------------ the titles (read in place, never copied) */
#define HX_ROM_PATH "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom"
#define HX_ADF_DIR  "/home/francesco/Amiga_Floppy/"
HX_FN const char *hx_title_adf(int t)
{
    return t == 0 ? HX_ADF_DIR "State of the Art (Spaceballs).adf" : t == 1 ? HX_ADF_DIR "Capricorn One (Cydonia).adf" : HX_ADF_DIR "Wb13_1.adf";
}
HX_FN const char *hx_title_name(int t) { return t == 0 ? "state_of_the_art" : t == 1 ? "capricorn_one" : "workbench_13"; }
HX_FN int hx_read_file(const char *path, unsigned char *buf, size_t cap, size_t *got)
{
    FILE *f = fopen(path, "rb"); size_t n;
    if (!f) return 0;
    n = fread(buf, 1, cap, f);
    fclose(f);
    *got = n;
    return 1;
}
HX_FN int hx_load_rom(void)
{
    size_t n = 0;
    if (!hx_read_file(HX_ROM_PATH, hx_rom, sizeof hx_rom, &n) || n == 0) { printf("  [FAIL] the Kickstart ROM is required and not readable: %s\n", HX_ROM_PATH); return 0; }
    hx_rom_len = (uint32_t)n;
    return 1;
}
HX_FN int hx_load_adf(int t, am_disk_medium_t *med)
{
    size_t n = 0;
    memset(med, 0, sizeof *med);
    if (!hx_read_file(hx_title_adf(t), med->bytes, sizeof med->bytes, &n) || n != AM_DISK_MEDIUM_BYTES) { printf("  [FAIL] the diskette is required and not readable: %s\n", hx_title_adf(t)); return 0; }
    return 1;
}

#endif
