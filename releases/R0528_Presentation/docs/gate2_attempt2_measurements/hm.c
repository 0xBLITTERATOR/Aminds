/* R0528 revision 2 (Gate 2 attempt 1, B1), scratch: the board's presentation, hosted, THREE wirings of the field work.
 * The REAL fb_on_line / am_fb_rpi4_set_field over a host framebuffer; the flip rule of main.c's gov_present_gated spelled
 * literally (as R0488's test and Gate 0's pict.c do: `present_gated` is pict.c's, unchanged). One source, three builds:
 *   -DMODE_H   HEAD: sink in the bus's clock (library of the HEAD tree); field work at the boundary after the step whose FIELD
 *              fired, lace/lof read from timing (main.c:1252-1253).
 *   -DMODE_D8  ADR-0072 D8 as drafted: the log drained after every step; the field work runs INSIDE on_frame, in log order,
 *              with the marker's parity (the prototype's last_frame_lace/lof, set immediately before on_frame).
 *   -DMODE_A   the alternative: the log drained after every step; the field work runs ONCE per step, after the drain, when
 *              the drain consumed at least one marker, with the LAST marker's parity.
 *   -DMODE_AF  the board's realisation of the alternative: the log drained after every step; the field work runs where it runs today
 *              (the HAL's FIELD hook, ks_field), once per FIELD, with the parity of the LAST marker the drain consumed (the log's).
 * Output (stdout): fields, flips, the chain of the per-flip hashes; (argv[4], optional): per flip, 512 row hashes (u64 each),
 * so two runs can be compared row by row. MODE_H also counts the flips whose step delivered window rows after the wrap. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
#if defined(MODE_D8) || defined(MODE_A) || defined(MODE_AF)
#include "aminds/am_present.h"
#endif
#include "am_fb_rpi4.c"
#define W 640u
#define H 512u
static uint32_t g_buf[2u * H * W];
static am_fb_rpi4_t g_fb;
static am_machine_t m;
static am_disk_medium_t med;
static unsigned char rom[262144];
static uint64_t chain = 1469598103934665603ull; static unsigned flips; static FILE *flog;
#ifdef CLOCKCHECK   /* C2: the clock the governor reads (HEAD: m.timing.cck at the boundary) against the clock the drain carries (plog.clock) */
static uint64_t clk_chain = 1469598103934665603ull, clk_n, clk_mismatch;
static void clk_note(uint64_t v) { clk_chain ^= v; clk_chain *= 1099511628211ull; clk_n++; }
#endif
static uint64_t hash_half(unsigned p)
{
    const uint64_t *w = (const uint64_t *)(g_buf + (size_t)p * H * W); size_t i, n = (size_t)H * W / 2u; uint64_t h = 1469598103934665603ull;
    for (i = 0; i < n; i++) { h ^= w[i]; h *= 1099511628211ull; }
    return h;
}
static void dump_rows(unsigned p)
{
    unsigned r; uint64_t rh[H];
    for (r = 0; r < H; r++) {
        const uint64_t *w = (const uint64_t *)(g_buf + ((size_t)p * H + r) * W); size_t i; uint64_t h = 1469598103934665603ull;
        for (i = 0; i < W / 2u; i++) { h ^= w[i]; h *= 1099511628211ull; }
        rh[r] = h;
    }
    fwrite(rh, sizeof rh, 1, flog);
}
static void flip_now(unsigned p) { uint64_t h = hash_half(p); chain ^= h; chain *= 1099511628211ull; flips++; if (flog) dump_rows(p); }
static void present_gated(unsigned lace, unsigned lof)   /* main.c gov_present_gated, without the vsync branch */
{
    unsigned p = g_fb.back_parity & 1u;
    am_fb_rpi4_set_field(&g_fb, lace & 1u, lof & 1u);
    if (!(lace & 1u) || (lof & 1u)) { flip_now(p); g_fb.back_parity = p ^ 1u; }
}
#if defined(MODE_D8) || defined(MODE_A) || defined(MODE_AF)
static am_present_log_t plog;
#if defined(MODE_D8) || defined(MODE_A)
static uint32_t frames_seen;
#endif
#endif
#ifdef MODE_D8
static void on_frame_x(void *ctx) { (void)ctx; frames_seen++;
#ifdef CLOCKCHECK
    if (plog.clock != m.timing.cck) { clk_mismatch++; }
    clk_note(plog.clock);
#endif
    present_gated(plog.last_frame_lace, plog.last_frame_lof); }
#endif
#if defined(MODE_A)
static void on_frame_x(void *ctx) { (void)ctx; frames_seen++; }
#endif
#ifdef MODE_H
/* counts, for HEAD's wiring only: steps in which a marker is followed, in the same step, by window rows */
static am_display_sink_t real_sink; static unsigned fr_in_step, win_after; static uint64_t mixed_flips, mixed_rows, mixed_max;
static void ol_h(void *c, const am_display_line_t *l) { if (fr_in_step && l->vpos >= 44u && l->vpos < 300u && l->units) win_after++; real_sink.on_line(c, l); }
static void of_h(void *c) { (void)c; fr_in_step++; }
#endif
int main(int argc, char **argv)
{
    FILE *f; am_display_sink_t sink; am_line_watch_t watch; uint32_t nfields, fieldsdone = 0; uint32_t c;
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    nfields = (uint32_t)atol(argv[3]); if (argc > 4) flog = fopen(argv[4], "wb");
    memset(&g_fb, 0, sizeof g_fb); g_fb.base = (volatile uint32_t *)g_buf; g_fb.pitch = W * 4u; g_fb.width = W; g_fb.height = H;
    g_fb.virt_height = 2u * H; g_fb.double_buffered = 1; g_fb.ready = 1; g_fb.back_parity = 0u;
    for (c = 0u; c < 4096u; c++) g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    sink = am_fb_rpi4_sink(&g_fb);
#if defined(MODE_D8) || defined(MODE_A)
    sink.on_frame = on_frame_x;
#endif
#ifdef MODE_H
    real_sink = sink; sink.on_line = ol_h; sink.on_frame = of_h;   /* of_h replaces fb's on_frame, which is a no-op (am_fb_rpi4.c, "single-buffered ... no-op") */
#endif
    if (am_machine_attach_display_sink(&m, &sink) != AM_OK) return 3;
#if defined(MODE_D8) || defined(MODE_A) || defined(MODE_AF)
    if (am_machine_present_start(&m, &plog) != AM_OK) return 3;
#endif
    am_line_watch_init(&watch, &m);
    while (fieldsdone < nfields) {
        unsigned b;
        if (am_machine_step(&m) != AM_OK) { fprintf(stderr, "step failed\n"); return 4; }
#ifdef MODE_H
        b = am_line_watch_step(&watch, &m);
        if (b & AM_LINE_WATCH_FIELD) {
            if (win_after) { fprintf(stderr, "M %u %u\n", flips + 1u, win_after); mixed_flips++; mixed_rows += win_after; if (win_after > mixed_max) mixed_max = win_after; }
#ifdef CLOCKCHECK
            clk_note(m.timing.cck);
#endif
            present_gated((unsigned)m.timing.lace, (unsigned)m.timing.lof); fieldsdone++;
        }
        fr_in_step = 0; win_after = 0;
#endif
#ifdef MODE_D8
        am_machine_present(&m);
        b = am_line_watch_step(&watch, &m); (void)b;
        fieldsdone = frames_seen;
#endif
#ifdef MODE_AF
        am_machine_present(&m);
        b = am_line_watch_step(&watch, &m);
        if (b & AM_LINE_WATCH_FIELD) { present_gated(plog.last_frame_lace, plog.last_frame_lof); fieldsdone++; }
#endif
#ifdef MODE_A
        frames_seen = 0; am_machine_present(&m);
        b = am_line_watch_step(&watch, &m); (void)b;
        if (frames_seen) { present_gated(plog.last_frame_lace, plog.last_frame_lof); fieldsdone++; }
#endif
    }
#ifdef MODE_H
    printf("fields=%u flips=%u chain=%016llx mixed_flips=%llu mixed_rows=%llu mixed_rows_max=%llu\n", fieldsdone, flips, (unsigned long long)chain,
        (unsigned long long)mixed_flips, (unsigned long long)mixed_rows, (unsigned long long)mixed_max);
#else
    printf("fields=%u flips=%u chain=%016llx\n", fieldsdone, flips, (unsigned long long)chain);
#endif
#ifdef CLOCKCHECK
    printf("clocks=%llu clockchain=%016llx clock_mismatch_in_on_frame=%llu\n", (unsigned long long)clk_n, (unsigned long long)clk_chain, (unsigned long long)clk_mismatch);
#endif
    if (flog) fclose(flog);
    return 0;
}
