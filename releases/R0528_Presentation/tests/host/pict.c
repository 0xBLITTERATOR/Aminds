/* R0528 T-PICT (and T-CASEA's dependency assertions) - the board's presented picture, hosted, flip by flip.
 *
 * The REAL fb_on_line, fb_on_frame and am_fb_rpi4_set_field over a host framebuffer (src/hal/rpi4/am_fb_rpi4.c, included as
 * R0488's test does, test_interlace_presentation.c:1-30), with the rule of main.c's gov_present_gated spelled literally (as
 * R0488's test and Gate 0's pict.c do; the vsync deferral and the governor's wait are not run: specification section 10). One
 * source, two builds:
 *
 *   -DMODE_HEAD   HEAD's wiring, built against the tree BEFORE the change (build_tree.sh's base): the sinks run in the bus's
 *                 clock; the field work runs after the step whose FIELD fired (am_line_watch_step), with lace/lof read
 *                 from the timing (main.c:1252-1253 as it was).
 *   -DMODE_FORMH  ADR-0072 D8, Form H, built against the CHANGED tree: the machine has a presentation log; every step drains
 *                 it; the field work runs at the same FIELD hook, with the log's parity (field_lace, field_lof: the last
 *                 marker's, published by the drain before on_frame) - what ks_field passes to gov_field_at.
 *
 * usage: pict <rom> <adf|-> <fields> [flips-file]
 *   adf "-" runs the ROM alone (T-CASEA's RESET-loop ROMs: no picture chain to compare; the dependency assertions only).
 * Output (stdout): fields, flips, the chain of the per-flip hashes; with a flips-file, per flip the 512 row hashes (u64 each),
 * so two runs can be compared row by row (compare_flips.py).
 * MODE_FORMH also prints: markers (on_frame calls counted by the harness's wrapper), fields_closed, field hooks, hooks whose
 * step drained no marker, wraps and case (a) fields (wraps minus fields_closed: a RESET ending a field's last clock), the
 * log's instrument words, and EXITS 5 on a broken dependency:
 *   C1: am_fb_rpi4_sink()'s returned on_frame is NULL (asserted before wrapping it for the count);
 *   C5/C2: a FIELD hook with no marker drained since the previous hook (the FIELD predicate and the marker predicate must
 *          coincide, or the governor would reuse a stale parity with no error), or markers != fields_closed at the end. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
#ifdef MODE_FORMH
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
#ifdef MODE_FORMH
static am_present_log_t plog;
static am_display_sink_t real_sink;
static uint64_t markers_total, markers_since_hook;
static void count_on_frame(void *c) { markers_total++; markers_since_hook++; real_sink.on_frame(c); }
#endif
int main(int argc, char **argv)
{
    FILE *f; am_display_sink_t sink; am_line_watch_t watch; uint32_t nfields, fieldsdone = 0; uint32_t c;
#ifdef MODE_FORMH
    uint64_t hooks = 0, hooks_without_marker = 0;
#endif
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    if (strcmp(argv[2], "-") != 0) { f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f); }
    nfields = (uint32_t)atol(argv[3]); if (argc > 4) flog = fopen(argv[4], "wb");
    memset(&g_fb, 0, sizeof g_fb); g_fb.base = (volatile uint32_t *)g_buf; g_fb.pitch = W * 4u; g_fb.width = W; g_fb.height = H;
    g_fb.virt_height = 2u * H; g_fb.double_buffered = 1; g_fb.ready = 1; g_fb.back_parity = 0u;
    for (c = 0u; c < 4096u; c++) g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (strcmp(argv[2], "-") != 0 && am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    sink = am_fb_rpi4_sink(&g_fb);
#ifdef MODE_FORMH
    /* C1: the Kickstart image's sink is exactly this function's return value (main.c: g_fb_sink = am_fb_rpi4_sink(&g_fb)); a NULL
     * on_frame would mean the marker is never set and the governor takes a stale parity with no error (ADR-0072 D8) */
    if (sink.on_frame == NULL) { fprintf(stderr, "ASSERT C1 FAILED: am_fb_rpi4_sink() returned a NULL on_frame\n"); return 5; }
    real_sink = sink; sink.on_frame = count_on_frame;
#endif
    if (am_machine_attach_display_sink(&m, &sink) != AM_OK) return 3;
#ifdef MODE_FORMH
    if (am_machine_present_start(&m, &plog) != AM_OK) return 3;
#endif
    am_line_watch_init(&watch, &m);
    while (fieldsdone < nfields) {
        unsigned b;
        if (am_machine_step(&m) != AM_OK) { fprintf(stderr, "step failed\n"); return 4; }
        b = am_line_watch_step(&watch, &m);
        if (b & AM_LINE_WATCH_FIELD) {
#ifdef MODE_FORMH
            hooks++;
            if (markers_since_hook == 0u) hooks_without_marker++;
            markers_since_hook = 0u;
            present_gated(plog.field_lace, plog.field_lof);
#else
            present_gated((unsigned)m.timing.lace, (unsigned)m.timing.lof);
#endif
            fieldsdone++;
        }
    }
    printf("fields=%u flips=%u chain=%016llx\n", fieldsdone, flips, (unsigned long long)chain);
#ifdef MODE_FORMH
    printf("markers=%llu fields_closed=%llu hooks=%llu hooks_without_marker=%llu wraps=%llu case_a=%llu inline_drains=%llu row_peak=%u smp_peak=%u\n",
           (unsigned long long)markers_total, (unsigned long long)m.bus.fields_closed, (unsigned long long)hooks, (unsigned long long)hooks_without_marker,
           (unsigned long long)m.timing.frame, (unsigned long long)(m.timing.frame - m.bus.fields_closed),
           (unsigned long long)plog.inline_drains, plog.row_peak, plog.smp_peak);
    if (hooks_without_marker != 0u) { fprintf(stderr, "ASSERT C5 FAILED: %llu FIELD hooks without a marker drained since the previous hook\n", (unsigned long long)hooks_without_marker); return 5; }
    if (markers_total != m.bus.fields_closed) { fprintf(stderr, "ASSERT C5 FAILED: markers %llu != fields_closed %llu\n", (unsigned long long)markers_total, (unsigned long long)m.bus.fields_closed); return 5; }
#endif
    if (flog) fclose(flog);
    return 0;
}
