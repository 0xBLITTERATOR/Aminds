/*
 * test_replicas_va.c - R0579 Gate 3 (ADR-0058 D4 / A5; specs/visible_area.txt 3, T-REPLICA; VA-8.1): THE VOID RULE AS A TEST. Model in force: Opus 5.5.
 * The two measurement replicas of main.c (efficient_on_line, lut_on_line - extracted by run_replica_va.sh from the real file, the extraction asserted)
 * and the shipped sink (the real fb_on_line through am_fb_rpi4_sink) draw the SAME full field - vpos 0..311 in order, units cycling 908, 700, 242,
 * 100, 10 and 912 (912 added at Gate 3: MV27b survived without it), row 150 never delivered, pseudo-random colours (fixed seed) - into three buffers pre-filled 0xAA, at the WIDE margin (784 wide), 16 (672) and 0 (640), LACE clear.
 * The three buffers must be BYTE-EQUAL (the head, the tail written by the next row, the pad untouched): a replica presenting another rectangle than
 * the shipped sink fails here, not in a board reading (ADR-0058 D4: such a reading is VOID).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include R0579_REPLICAS_INC

void uart0_puts(const char *s) { (void)s; }
static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

#define BUF_BYTES (514u * 3136u)
static uint8_t *region(unsigned k) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20) + k * (2u << 20)); }
static uint16_t colour[4096];
static uint32_t seed = 12345u;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }

static void setfb(am_fb_rpi4_t *fb, unsigned k, uint32_t margin, uint32_t width)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)region(k); fb->pitch = width * 4u; fb->width = width; fb->height = 512u; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = margin; fb->double_buffered = 1; fb->virt_height = 1024u;
    memset(region(k), 0xAA, BUF_BYTES);
}

int main(void)
{
    static const uint32_t unitsv[6] = { 908u, 700u, 242u, 100u, 10u, 912u };
    static const uint32_t margins[3] = { 72u, 16u, 0u }, widths[3] = { 784u, 672u, 640u };
    am_fb_rpi4_t init_fb, f[3];
    unsigned pass;
    printf("=== R0579 test_replicas_va: the shipped sink and the two replicas present the same rectangle (ADR-0058 A5, VA-8.1) ===\n");
    if (fw_map() != 0) return 1;
    /* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-5.2, specs/full_height.txt section 4): a flip build asks the
     * tall rung first; the fake refuses it, the 784 x 512 request comes second (init-built; the structs below stay hand-built 512 frames; the tall frame's
     * replicas are R0581's T-TREPLICA). Was: the one GRANT step alone. */
#ifdef AM_CORES_FLIP
    { fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 512u, AM_FB_RPI4_WIDE_ROWS }};
      fw_reset(st, 2); CHECK(am_fb_rpi4_init(&init_fb) == 0, "setup: init through the fake firmware fills the driver's colour table"); }
#else
    { fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, 1024u }};
      fw_reset(st, 1); CHECK(am_fb_rpi4_init(&init_fb) == 0, "setup: init through the fake firmware fills the driver's colour table"); }
#endif
    fill_rpo_lut();
    for (pass = 0; pass < 3u; pass++) {
        uint32_t margin = margins[pass], width = widths[pass], vpos, u, differ = 0u, tailcol = 0u;
        am_display_sink_t s;
        am_display_line_t line;
        setfb(&f[0], 0, margin, width); setfb(&f[1], 1, margin, width); setfb(&f[2], 2, margin, width);
        s = am_fb_rpi4_sink(&f[0]);
        for (vpos = 0; vpos < 312u; vpos++) {
            uint32_t units = unitsv[vpos % 6u];
            for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(rnd() & 0x0FFFu);
            if (vpos == 150u) continue;   /* row 150 never arrives: line 149 (units 912) keeps its head's end and 0xAA in its tail (MV27b) */
            memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)vpos; line.units = (uint16_t)units;
            s.on_line(s.ctx, &line);
            efficient_on_line(&f[1], &line);
            lut_on_line(&f[2], &line);
        }
        for (u = 0; u < BUF_BYTES; u++) if (region(0)[u] != 0xAA) { differ = 1u; break; }
        if (margin != 0u) { uint32_t hc = margin == 72u ? 722u : 666u; tailcol = (region(0)[(size_t)hc * 4u] != 0xAA) ? 1u : 0u; }
        CHECK(differ && (margin == 0u || tailcol), "margin %u: the field drew something%s (the comparison is not vacuous)", margin, margin ? ", the tail of line 44 included" : "");
        CHECK(memcmp(region(0), region(1), BUF_BYTES) == 0, "margin %u, width %u: efficient_on_line is byte-equal to the shipped sink", margin, width);
        CHECK(memcmp(region(0), region(2), BUF_BYTES) == 0, "margin %u, width %u: lut_on_line is byte-equal to the shipped sink", margin, width);
    }
    printf("test_replicas_va: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
