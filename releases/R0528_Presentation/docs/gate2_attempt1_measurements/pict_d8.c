/* R0528 Gate 0 scratch: the board's presentation, hosted. The REAL fb_on_line/am_fb_rpi4_set_field over a host
 * framebuffer; the flip rule of main.c's gov_present_gated spelled literally (as R0488's test does). Two wirings:
 *   MODE_H: sink in the bus's clock (HEAD); field work at the boundary after the step whose FIELD fired,
 *           lace/lof read from timing (main.c:1252-1253).
 *   MODE_N: the detached presentation: the sink is called by the drain after every step; field work when the drain
 *           consumed a FRAME marker, lace/lof taken from the marker.
 * Output: one hash per presented (flipped) half, chained. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
#ifdef MODE_N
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
static unsigned frames_seen;
static uint64_t hash_half(unsigned p)
{
    const uint64_t *w = (const uint64_t *)(g_buf + (size_t)p * H * W); size_t i, n = (size_t)H * W / 2u; uint64_t h = 1469598103934665603ull;
    for (i = 0; i < n; i++) { h ^= w[i]; h *= 1099511628211ull; }
    return h;
}
static void flip_now(unsigned p) { uint64_t h = hash_half(p); chain ^= h; chain *= 1099511628211ull; flips++; if (flog) fprintf(flog, "%u %016llx\n", flips, (unsigned long long)h); }
static void present_gated(unsigned lace, unsigned lof)   /* main.c gov_present_gated, without the vsync branch */
{
    unsigned p = g_fb.back_parity & 1u;
    am_fb_rpi4_set_field(&g_fb, lace & 1u, lof & 1u);
    if (!(lace & 1u) || (lof & 1u)) { flip_now(p); g_fb.back_parity = p ^ 1u; }
}
#ifdef MODE_N
static am_present_log_t plog; static uint32_t fieldsdone_g;
static void on_frame_n(void *ctx) { (void)ctx; frames_seen++; present_gated(plog.last_frame_lace, plog.last_frame_lof); fieldsdone_g++; }
#endif
int main(int argc, char **argv)
{
    FILE *f; am_display_sink_t sink; am_line_watch_t watch; uint32_t nfields, fieldsdone = 0; uint32_t c;
#ifdef MODE_N
#endif
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    nfields = (uint32_t)atol(argv[3]); if (argc > 4) flog = fopen(argv[4], "w");
    memset(&g_fb, 0, sizeof g_fb); g_fb.base = (volatile uint32_t *)g_buf; g_fb.pitch = W * 4u; g_fb.width = W; g_fb.height = H;
    g_fb.virt_height = 2u * H; g_fb.double_buffered = 1; g_fb.ready = 1; g_fb.back_parity = 0u;
    for (c = 0u; c < 4096u; c++) g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    sink = am_fb_rpi4_sink(&g_fb);
#ifdef MODE_N
    sink.on_frame = on_frame_n;
#endif
    if (am_machine_attach_display_sink(&m, &sink) != AM_OK) return 3;
#ifdef MODE_N
    am_machine_present_start(&m, &plog);
#endif
    am_line_watch_init(&watch, &m);
    while (fieldsdone < nfields) {
        unsigned b;
        if (am_machine_step(&m) != AM_OK) { fprintf(stderr, "step failed\n"); return 4; }
#ifdef MODE_N
        frames_seen = 0; am_machine_present(&m);
        b = am_line_watch_step(&watch, &m); (void)b;
        fieldsdone = fieldsdone_g;   /* D8: the field work ran inside on_frame, in log order */
#else
        b = am_line_watch_step(&watch, &m);
        if (b & AM_LINE_WATCH_FIELD) { present_gated((unsigned)m.timing.lace, (unsigned)m.timing.lof); fieldsdone++; }
#endif
    }
    printf("fields=%u flips=%u chain=%016llx\n", fieldsdone, flips, (unsigned long long)chain);
    return 0;
}
