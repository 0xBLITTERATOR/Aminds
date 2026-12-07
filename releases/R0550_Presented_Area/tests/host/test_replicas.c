/*
 * test_replicas.c - R0550 Gate 3 (ADR-0058 A3.D4; specs/presented_area.md 2, T-REPLICA): THE VOID RULE AS A TEST. Model in force: Sonnet 5.5.
 * The two measurement replicas of main.c (efficient_on_line, lut_on_line - extracted by run_replica_test.sh from the real file, the extraction
 * asserted, Gate 2 C9) and the shipped sink (the real fb_on_line through am_fb_rpi4_sink) draw the same 20 pseudo-random lines (fixed seed; vpos
 * 40..303; units 908, 700, 242, 100) into three buffers, at margin 16 (672 wide) and at margin 0 (640 wide). The three buffers must be BYTE-EQUAL: a
 * replica presenting another rectangle than the shipped sink fails here, not in the board reading (ADR-0058 D4: such a reading is VOID).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include R0550_REPLICAS_INC

void uart0_puts(const char *s) { (void)s; }
static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

#define BUF_BYTES (512u * 2752u)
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
    static const uint32_t unitsv[4] = { 908u, 700u, 242u, 100u };
    am_fb_rpi4_t init_fb, f[3];
    unsigned pass;
    printf("=== R0550 test_replicas: the shipped sink and the two replicas present the same rectangle (ADR-0058 A3.D4) ===\n");
    if (fw_map() != 0) return 1;
    /* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-5.2, specs/full_height.txt section 4): a flip build asks
     * the tall rung (784 x 572) first; the fake refuses it so that the 784 x 512 request this setup answered comes second (init-built; the structs below
     * stay the hand-built 512 frames). Was: the one GRANT step alone. */
#ifdef AM_CORES_FLIP
    { fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, AM_FB_RPI4_WIDE_ROWS }};
      fw_reset(st, 2); CHECK(am_fb_rpi4_init(&init_fb) == 0, "setup: init through the fake firmware fills the driver's colour table"); }
#else
    { fw_step_t st[1] = {{ FW_GRANT, 672u, 512u, 1024u }};
      fw_reset(st, 1); CHECK(am_fb_rpi4_init(&init_fb) == 0, "setup: init through the fake firmware fills the driver's colour table"); }
#endif
    fill_rpo_lut();
    for (pass = 0; pass < 2u; pass++) {
        uint32_t margin = pass == 0u ? 16u : 0u, width = pass == 0u ? 672u : 640u, ln, u, differ = 0u;
        am_display_sink_t s;
        am_display_line_t line;
        setfb(&f[0], 0, margin, width); setfb(&f[1], 1, margin, width); setfb(&f[2], 2, margin, width);
        s = am_fb_rpi4_sink(&f[0]);
        for (ln = 0; ln < 20u; ln++) {
            uint32_t vpos = 40u + rnd() % 264u, units = unitsv[rnd() & 3u];
            for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(rnd() & 0x0FFFu);
            memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)vpos; line.units = (uint16_t)units;
            s.on_line(s.ctx, &line);
            efficient_on_line(&f[1], &line);
            lut_on_line(&f[2], &line);
        }
        for (u = 0; u < BUF_BYTES; u++) if (region(0)[u] != 0xAA) { differ = 1u; break; }
        CHECK(differ, "margin %u: the lines drew something (the comparison is not vacuous)", margin);
        CHECK(memcmp(region(0), region(1), BUF_BYTES) == 0, "margin %u, width %u: efficient_on_line is byte-equal to the shipped sink", margin, width);
        CHECK(memcmp(region(0), region(2), BUF_BYTES) == 0, "margin %u, width %u: lut_on_line is byte-equal to the shipped sink", margin, width);
    }
    printf("test_replicas: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
