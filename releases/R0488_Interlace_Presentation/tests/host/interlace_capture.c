/*
 * interlace_capture.c - R0488, ADR-0058 Amendment A2.D5 clause (ii): the
 * instrument run. Needs the Kickstart 1.3 ROM and the demo ADF (argv, on
 * R0462's ks_disk_run.c precedent); not part of ctest; its output is
 * committed to the release's docs/ as evidence.
 *
 * It drives the REAL sink (am_fb_rpi4.c hosted, as the release's ctest
 * does) with the real machine's lines, hands it the field's parity at each
 * field boundary exactly as main.c's gov_present_gated does (timing.lace
 * and timing.lof read AFTER the wrap), draws into one host buffer (the
 * single-buffer path: under option (b) a pair is composed in one half
 * anyway), and reports per field: a hash of the MAPPED 512 x 640 window
 * buffer, whether it changed from the previous field, and the vertical
 * weave energy over the mapped rows (0,1) ... (509,510) and the window's
 * 640 columns - in raw XRGB8888 channel units and divided by 17 back to
 * the 12-bit units run_frames.c prints (the LUT expands x17 per channel).
 * A2.D5's criterion: on frames 2236-2247 the mapped energy equals F-IP1's
 * weave, 76,644 in 12-bit units over the window (1,302,948 raw), and not
 * the inverse's 116,952 (1,988,184 raw); and the picture is unchanged from
 * field to field where the reference machine alternates.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.c"
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

#define W 640u
#define H 512u
static uint32_t g_buf[H * W];
static am_fb_rpi4_t g_fb;
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];

static void fb_host_init(void)
{
    uint32_t c;
    memset(&g_fb, 0, sizeof g_fb); memset(g_buf, 0, sizeof g_buf);
    g_fb.base = (volatile uint32_t *)g_buf; g_fb.pitch = W * 4u; g_fb.width = W; g_fb.height = H;
    g_fb.virt_height = H; g_fb.double_buffered = 0; g_fb.ready = 1; g_fb.back_parity = 0u;
    g_fb.lace = 0u; g_fb.field_parity = 0u;
    for (c = 0u; c < 4096u; c++) { g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c); }
}
static uint64_t buf_hash(void)
{
    uint64_t h = 1469598103934665603ull; uint32_t i;
    for (i = 0u; i < H * W; i++) { h ^= g_buf[i]; h *= 1099511628211ull; }
    return h;
}
static unsigned long long weave_energy_raw(void)
{
    unsigned long long e = 0; uint32_t r, x;
    for (r = 0u; r + 1u < H - 1u; r++) {            /* pairs (0,1) ... (509,510) */
        for (x = 0u; x < W; x++) {
            uint32_t a = g_buf[r * W + x], b = g_buf[(r + 1u) * W + x];
            e += (unsigned long long)abs((int)((a >> 16) & 255u) - (int)((b >> 16) & 255u))
               + (unsigned long long)abs((int)((a >> 8) & 255u) - (int)((b >> 8) & 255u))
               + (unsigned long long)abs((int)(a & 255u) - (int)(b & 255u));
        }
    }
    return e;
}
int main(int argc, char **argv)
{
    FILE *f; uint32_t frames, from, last = 0; int in = 0; uint64_t prev_hash = 0; int have_prev = 0;
    am_display_sink_t sink;
    if (argc < 5) { fprintf(stderr, "usage: interlace_capture <rom> <adf> <end_frame> <from_frame>\n"); return 2; }
    f = fopen(argv[1], "rb"); if (!f) return 2; if (fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f) return 2; if (fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    frames = (uint32_t)atol(argv[3]); from = (uint32_t)atol(argv[4]);
    fb_host_init();
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    sink = am_fb_rpi4_sink(&g_fb);
    if (am_machine_attach_display_sink(&m, &sink) != AM_OK) return 3;
    printf("interlace_capture: the real fb_on_line, set_field at each field boundary as gov_present_gated does, one host buffer\n");
    while (m.timing.frame < frames) {
        if (am_machine_step(&m) != AM_OK) return 4;
        if (m.timing.frame != last) {
            /* the field boundary, after the wrap: the flop names the NEW field (A2.D2) */
            unsigned lace = m.timing.lace & 1u, lof = m.timing.lof & 1u;
            if (in) {
                uint64_t h = buf_hash(); unsigned long long e = weave_energy_raw();
                printf("after field %u (lace=%u lof=%u parity=%u): mapped-buffer hash %016llx %s; weave energy raw=%llu 12-bit=%llu\n",
                       last, g_fb.lace, (unsigned)(g_fb.field_parity == 0u), g_fb.field_parity, (unsigned long long)h,
                       have_prev ? (h == prev_hash ? "UNCHANGED from the previous field" : "changed") : "(first)", e, e / 17ull);
                prev_hash = h; have_prev = 1;
            }
            am_fb_rpi4_set_field(&g_fb, lace, lof);
            last = m.timing.frame;
            if (last == from) { in = 1; }
        }
    }
    return 0;
}
