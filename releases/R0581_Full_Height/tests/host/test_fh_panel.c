/*
 * test_fh_panel.c - R0581 Gate 3 (ADR-0058 Amendment A6.D9, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila
 * (Recommended)"; ADR-0086 annotated; specs/full_height.txt revision 3, section 3, T-TPANEL; FH-8.1 .. FH-8.4). Model in force: Opus 5.5.
 * The F12 panel open on the TALL frame and on the 512 frame, on the REAL driver (scratch copy, common_fh.sh) and the real font, built with
 * AMINDS_DISK_MENU and AM_EXT_DRIVES, without and with AM_CORES_FLIP: after a show, a render and a latch the sink's on_line is the panel's function; a
 * whole field is delivered; the buffer must equal fh_oracle.h's oracle (head, tail, pad, the black of FH-2.3b, rows 568..571 untouched) with the
 * panel's palette values over columns px0..px0+639 of rows TOP..TOP+271, TOP = 150 on the tall frame (machine lines 104..239, the SAME lines as the
 * 512 frame's rows 120..391) and 120 on the 512 frame. The latch's word is TOP ^ SHOWN_X. FH-8.4's asserts are compile-time; their host twin is below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
#include "fh_oracle.h"

static am_fb_panel_t g_p;

int main(void)
{
    static const geo_t geos[6] = { { 72u, 784u, 572u, 3136u, 1u }, { 16u, 672u, 572u, 2752u, 1u }, { 0u, 640u, 572u, 2624u, 1u },
                                   { 72u, 784u, 512u, 3136u, 0u }, { 16u, 672u, 512u, 2752u, 0u }, { 0u, 640u, 512u, 2624u, 0u } };
    am_fb_rpi4_t fb;
    unsigned gi, lace;
    printf("=== R0581 test_fh_panel: the F12 panel on the tall frame (ADR-0058 A6.D9) ===\n");
    if (fw_map() != 0) return 1;
    {
        fw_step_t st[1] = {{ FW_GRANT, 784u, 572u,
#ifdef AM_CORES_FLIP
            3000u
#else
            1024u
#endif
        }};
        fw_reset(st, 1);
        CHECK(am_fb_rpi4_init(&fb) == 0, "setup: init through the fake firmware fills the colour table");
    }
    CHECK(AM_FB_PANEL_W == 640u && AM_FB_PANEL_H == 272u && AM_FB_PANEL_TOP == 120u && AM_FB_PANEL_TOP_TALL == 150u, "FH-8.1: the panel 640 x 272; TOP 120 (512), 150 (tall)");
    CHECK((572u - 272u) / 2u == 150u && 150u + 272u <= 568u && 150u % 2u == 0u && 150u / 2u + 29u == 104u && (150u + 271u) / 2u + 29u == 239u
          && 120u / 2u + 44u == 104u && (120u + 271u) / 2u + 44u == 239u,
          "FH-8.4 (host twin of the header's asserts): 150 centred in 572, inside the lines' 568 rows, even; tall rows 150..421 = machine lines 104..239 = the 512 frame's rows 120..391");
    for (gi = 0; gi < 6u; gi++) for (lace = 0; lace < 2u; lace++) {
        const geo_t *g = &geos[gi];
        const uint32_t TOP = g->tall == 1u ? 150u : 120u;
        am_display_sink_t sink;
        uint32_t w, r, x, px0;
        char cells[AM_FB_PANEL_COLS];
        mkfb(&fb, g, lace, lace, g->height + 8u);
        sink = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &sink);
        CHECK(g_p.fits == 1u, "%s margin %u lace %u: the panel fits", g->tall ? "tall" : "512", g->margin, lace);
        am_fb_panel_show(&g_p);
        for (r = 0; r < AM_FB_PANEL_ROWS; r++) {
            for (x = 0; x < AM_FB_PANEL_COLS; x++) cells[x] = (char)(0x21u + (r * 7u + x) % 90u);
            am_fb_panel_set_row(&g_p, r, cells, (r == 3u) ? AM_FB_PANEL_ATTR_BAR : AM_FB_PANEL_ATTR_TEXT);
        }
        (void)am_fb_panel_render(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(sink.on_line == fb.panel_line_open && fb.panel_top_x == (TOP ^ AM_FB_PANEL_SHOWN_X),
              "%s margin %u lace %u: the latch switched on_line to the panel's function; its word is %u ^ SHOWN_X", g->tall ? "tall" : "512", g->margin, lace, TOP);
        /* the tall frame's long field ends at row 312 (parity 0); its short (parity 1) at 311 */
        for (w = 0; w < ((g->tall == 1u && lace) ? 312u : 313u); w++) { mkline(w, 908u); sink.on_line(sink.ctx, &line); o_arrive(g, 0, w, 908u, lace, lace); }
        px0 = (am_fb_rpi4_pres_cols(&fb) - AM_FB_PANEL_W) / 2u;
        CHECK(px0 == g->margin, "margin %u: px0 = %u = the left margin", g->margin, px0);
        for (r = TOP; r < TOP + AM_FB_PANEL_H; r++) {
            const uint8_t *src;
            if (lace && (r & 1u) != lace) continue;
            src = g_p.buf[fb.panel_buf & 1u] + (size_t)(((r & ~1u) - TOP) >> 1) * AM_FB_PANEL_W;
            for (x = 0; x < AM_FB_PANEL_W; x++) o_put(0, g->pitch, r, g->margin + x, g_p.pal[src[x] & 15u]);
        }
        CHECK(cmp_all("panel"), "%s margin %u lace %u: the whole buffer = the oracle with the panel over columns %u..%u of rows %u..%u (source row (r - %u) / 2); head, tail, pad, black rows as without it",
              g->tall ? "tall" : "512", g->margin, lace, g->margin, g->margin + 639u, TOP, TOP + 271u, TOP);
        if (g->tall == 1u) CHECK(rows_aa(g->pitch, 0, 568u, 580u), "tall margin %u lace %u: rows 568..571 (and the canary rows) untouched by the panel", g->margin, lace);
    }
    {   /* a frame too short for the tall top: the panel does not fit (the frame's own top, FH-8.3) */
        const geo_t g = { 72u, 784u, 421u, 3136u, 1u };
        am_display_sink_t sink;
        mkfb(&fb, &g, 0u, 0u, 430u);
        sink = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &sink);
        CHECK(g_p.fits == 0u, "a hand-built tall struct of height 421 (< 150 + 272): fits = 0 (the tall top is used for the test)");
    }
    {
        am_fb_rpi4_t f; memset(&f, 0, sizeof f);
        CHECK(am_fb_rpi4_panel_top(&f) == 120u, "a zero struct: panel top 120 (the 512 frame)");
    }
    printf("test_fh_panel: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
