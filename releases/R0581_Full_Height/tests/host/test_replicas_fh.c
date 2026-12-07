/*
 * test_replicas_fh.c - R0581 Gate 3 (ADR-0058 A6 and D4, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * specs/full_height.txt revision 3, section 3, T-TREPLICA; FH-9.1; and T-TCLEAN's invariant carried to the replicas). Model in force: Opus 5.5.
 * The two measurement replicas of main.c (efficient_on_line, lut_on_line - extracted by run_replica_fh.sh from the real file, the extraction asserted)
 * and the shipped sink (the real fb_on_line through am_fb_rpi4_sink) draw the SAME full field into three buffers pre-filled 0xAA, at the TALL frame
 * (784 x 572 / 672 x 572 / 640 x 572) and the 512 frames, margins 72, 16, 0, LACE clear (the replicas' stages never call set_field): a long field
 * (vpos 0..312) and then a short one (vpos 0..311) into the same buffers, units cycling 908, 700, 242, 100, 10 and 912 (R0579's set), row 150 of the
 * first field never delivered, pseudo-random colours (fixed seed). The three buffers must be BYTE-EQUAL after each field, and on the tall frame rows
 * 568..571 untouched (the replicas' stores lie inside the per-field clean, T-TCLEAN). ADR-0058 D4: a replica presenting another rectangle is VOID.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include R0581_REPLICAS_INC

void uart0_puts(const char *s) { (void)s; }
static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

#define BUF_ROWS 580u
static uint8_t *region(unsigned k) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20) + k * (2u << 20)); }
static uint16_t colour[4096];
static uint32_t seed = 12345u;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }

static void setfb(am_fb_rpi4_t *fb, unsigned k, uint32_t margin, uint32_t width, uint32_t height, uint32_t tall)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)region(k); fb->pitch = width * 4u; fb->width = width; fb->height = height; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = margin; fb->double_buffered = 1; fb->virt_height = 2u * height; fb->tall = tall;
    memset(region(k), 0xAA, BUF_ROWS * width * 4u);
}

int main(void)
{
    static const uint32_t unitsv[6] = { 908u, 700u, 242u, 100u, 10u, 912u };
    static const uint32_t margins[3] = { 72u, 16u, 0u }, widths[3] = { 784u, 672u, 640u };
    am_fb_rpi4_t init_fb, f[3];
    unsigned pass, tall;
    printf("=== R0581 test_replicas_fh: the shipped sink and the two replicas present the same frame, tall and 512 (ADR-0058 A6, FH-9.1) ===\n");
    if (fw_map() != 0) return 1;
    { fw_step_t st[1] = {{ FW_GRANT, 784u, 572u,
#ifdef AM_CORES_FLIP
        3000u
#else
        1024u
#endif
      }}; fw_reset(st, 1); CHECK(am_fb_rpi4_init(&init_fb) == 0, "setup: init through the fake firmware fills the driver's colour table"); }
    fill_rpo_lut();
    for (tall = 0; tall < 2u; tall++) for (pass = 0; pass < 3u; pass++) {
        const uint32_t margin = margins[pass], width = widths[pass], height = tall ? 572u : 512u, bytes = BUF_ROWS * width * 4u;
        uint32_t vpos, u, differ = 0u, fld;
        am_display_sink_t s;
        am_display_line_t line;
        setfb(&f[0], 0, margin, width, height, tall); setfb(&f[1], 1, margin, width, height, tall); setfb(&f[2], 2, margin, width, height, tall);
        s = am_fb_rpi4_sink(&f[0]);
        for (fld = 0; fld < 2u; fld++) {
            const uint32_t nrows = fld ? 312u : 313u;
            for (vpos = 0; vpos < nrows; vpos++) {
                uint32_t units = unitsv[vpos % 6u];
                for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(rnd() & 0x0FFFu);
                if (fld == 0u && vpos == 150u) continue;
                memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)vpos; line.units = (uint16_t)units;
                s.on_line(s.ctx, &line);
                efficient_on_line(&f[1], &line);
                lut_on_line(&f[2], &line);
            }
            if (fld == 0u) { for (u = 0; u < bytes; u++) if (region(0)[u] != 0xAA) { differ = 1u; break; } }
            CHECK(fld != 0u || differ, "%s margin %u: the field drew something (the comparison is not vacuous)", tall ? "tall" : "512", margin);
            CHECK(memcmp(region(0), region(1), bytes) == 0, "%s margin %u, width %u, %s field: efficient_on_line is byte-equal to the shipped sink", tall ? "tall" : "512", margin, width, fld ? "short" : "long");
            CHECK(memcmp(region(0), region(2), bytes) == 0, "%s margin %u, width %u, %s field: lut_on_line is byte-equal to the shipped sink", tall ? "tall" : "512", margin, width, fld ? "short" : "long");
        }
        if (tall) {
            uint32_t ok = 1, k;
            for (k = 0; k < 3u; k++) for (u = 568u * width * 4u; u < bytes; u++) if (region(k)[u] != 0xAA) ok = 0;
            CHECK(ok, "tall margin %u: rows 568..579 untouched by the three sinks (inside the per-field clean)", margin);
            {   /* whole pixels, never single bytes: a LUT byte can be 0xAA (a nibble of 0xA) or 0 by chance; a pixel's fourth byte is always 0, so no pixel is 0xAAAAAAAA */
                const uint32_t head = margin == 72u ? 722u : margin == 16u ? 666u : 640u, tl = margin == 72u ? 30u : margin == 16u ? 6u : 0u;
                uint32_t x, v, blk = 1, wrote = 1;
                for (x = 0; x < head; x++) { memcpy(&v, region(0) + ((size_t)566u * width + x) * 4u, 4); if (v != 0u) blk = 0; memcpy(&v, region(0) + ((size_t)567u * width + x) * 4u, 4); if (v != 0u) blk = 0; }
                for (x = head; x < head + tl; x++) { memcpy(&v, region(0) + ((size_t)564u * width + x) * 4u, 4); if (v != 0u) blk = 0; }
                for (x = 0; x < head; x++) { memcpy(&v, region(0) + ((size_t)564u * width + x) * 4u, 4); if (v == 0xAAAAAAAAu) wrote = 0; }
                CHECK(blk && wrote, "tall margin %u: after the short field line 312's head and line 311's tail are black, line 311's head written (FH-2.3b), in all three (byte-equal above)", margin);
            }
        }
    }
    printf("test_replicas_fh: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
