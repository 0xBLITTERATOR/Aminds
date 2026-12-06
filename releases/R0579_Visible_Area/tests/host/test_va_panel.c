/*
 * test_va_panel.c - R0579 Gate 3 (ADR-0058 A5.D9, ADR-0086 A5 annotated; specs/visible_area.txt 3, T-PANEL; VA-7.1 .. VA-7.3). Model in force: Opus 5.5.
 * The F12 panel open at each rung, on the REAL driver (scratch copy, common.sh) and the real font, built with AMINDS_DISK_MENU and AM_EXT_DRIVES, without
 * and with AM_CORES_FLIP: after a show, a render and a latch the sink's on_line is the panel's function; a whole field is delivered; the buffer must equal
 * va_oracle.h's oracle (the head, the tail written by the next row, the pad untouched) with the panel's palette values over columns px0..px0+639 of rows
 * TOP..TOP+271 (px0 = the left margin on every rung, VA-7.2). The asserts of VA-7.2 / 7.3 are compile-time in am_fb_rpi4.h; their host twin is below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
#include "va_oracle.h"

static am_fb_panel_t g_p;

int main(void)
{
    static const geo_t geos[3] = { { 72u, 784u, 512u, 3136u }, { 16u, 672u, 512u, 2752u }, { 0u, 640u, 512u, 2624u } };
    am_fb_rpi4_t fb;
    unsigned gi, lace;
    printf("=== R0579 test_va_panel: the F12 panel at each rung (ADR-0086 A5 annotated by A5.7) ===\n");
    if (fw_map() != 0) return 1;
    {
        /* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-5.2, specs/full_height.txt section 4): a flip build asks
         * the tall rung first; the fake refuses it, the 784 x 512 request comes second (init-built; the structs below stay hand-built 512 frames with the
         * panel at 120). Was: the one GRANT step alone. */
#ifdef AM_CORES_FLIP
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 512u, AM_FB_RPI4_WIDE_ROWS }};
        fw_reset(st, 2);
#else
        fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, 1024u }};
        fw_reset(st, 1);
#endif
        CHECK(am_fb_rpi4_init(&fb) == 0, "setup: init through the fake firmware fills the colour table");
    }
    CHECK(AM_FB_PANEL_W == 640u && AM_FB_PANEL_H == 272u && AM_FB_PANEL_TOP == 120u && AM_FB_PANEL_IDX_H == 136u && AM_FB_PANEL_BYTES == 87040u && AM_FB_PANEL_COLS == 78u,
          "VA-7.1: the panel's numbers unchanged (640, 272, TOP 120, 136 index rows, 87,040 B, 78 columns)");
    CHECK((784u - 640u) / 2u == 72u && 72u + 640u <= 722u && (672u - 640u) / 2u == 16u && 16u + 640u <= 666u && 640u <= 640u,
          "VA-7.2 / 7.3 (host twin of the header's asserts): px0 = 72 / 16 / 0 = the margin; px0 + 640 = 712 <= 722, 656 <= 666, 640 <= 640");
    for (gi = 0; gi < 3u; gi++) for (lace = 0; lace < 2u; lace++) {
        const geo_t *g = &geos[gi];
        am_display_sink_t sink;
        uint32_t w, r, x, px0;
        char cells[AM_FB_PANEL_COLS];
        mkfb(&fb, g, lace, lace, 514u);
        sink = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &sink);
        CHECK(g_p.fits == 1u, "margin %u lace %u: the panel fits", g->margin, lace);
        am_fb_panel_show(&g_p);
        for (r = 0; r < AM_FB_PANEL_ROWS; r++) {
            for (x = 0; x < AM_FB_PANEL_COLS; x++) cells[x] = (char)(0x21u + (r * 7u + x) % 90u);
            am_fb_panel_set_row(&g_p, r, cells, (r == 3u) ? AM_FB_PANEL_ATTR_BAR : AM_FB_PANEL_ATTR_TEXT);
        }
        (void)am_fb_panel_render(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(sink.on_line == fb.panel_line_open, "margin %u lace %u: the latch switched on_line to the panel's function", g->margin, lace);
        for (w = 0; w < 312u; w++) { mkline(w, 908u); sink.on_line(sink.ctx, &line); o_arrive(g, 0, w, 908u, lace, lace); }
        px0 = (am_fb_rpi4_pres_cols(&fb) - AM_FB_PANEL_W) / 2u;
        CHECK(px0 == g->margin, "margin %u: px0 = %u = the left margin (the standard window's columns)", g->margin, px0);
        /* the panel overlay of the oracle: rows TOP..TOP+271 that the line's rule writes (both with LACE clear, the parity rows under LACE) */
        for (r = AM_FB_PANEL_TOP; r < AM_FB_PANEL_TOP + AM_FB_PANEL_H; r++) {
            const uint8_t *src;
            if (lace && (r & 1u) != lace) continue;
            src = g_p.buf[fb.panel_buf & 1u] + (size_t)(((r & ~1u) - AM_FB_PANEL_TOP) >> 1) * AM_FB_PANEL_W;
            for (x = 0; x < AM_FB_PANEL_W; x++) o_put(0, g->pitch, r, g->margin + x, g_p.pal[src[x] & 15u]);
        }
        CHECK(cmp_all("panel"), "margin %u lace %u: the whole buffer = the oracle with the panel over columns %u..%u of rows 120..391; the tail columns [head, head+tail) and the pad as without the panel",
              g->margin, lace, g->margin, g->margin + 639u);
    }
    printf("test_va_panel: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
