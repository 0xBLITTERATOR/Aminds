/*
 * test_dm_hash.c - R0564 T-HASH (ADR-0086 A1.8, Acceptance 9; spec revision 3, 10.2): the frame-hash tap stays ahead of every panel
 * pixel. The REAL am_fb_rpi4.c (scratch copy, run_hash_dm.sh) built with -DAM_CORES_FRAME_HASH -DAMINDS_DISK_MENU, and a STUB of the hash
 * that records the arguments of every bh_frame_row call: the stream over a field of lines is IDENTICAL with the menu open (the sink switched
 * to fb_on_line_panel) and closed, because the panel function calls the base first and the tap is the base's first statement.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "board_hash.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }

typedef struct { uint16_t vpos, units; uint8_t flags; uint64_t colour_hash; } rec_t;
static rec_t g_rec[1024];
static unsigned g_n, g_ends;
void bh_frame_row(uint16_t vpos, uint16_t units, uint8_t flags, const uint16_t *colour)
{
    uint64_t h = 1469598103934665603ull; unsigned i;
    for (i = 0; i < units && i < 912u; i++) { h ^= colour[i]; h *= 1099511628211ull; }
    if (g_n < 1024u) { g_rec[g_n].vpos = vpos; g_rec[g_n].units = units; g_rec[g_n].flags = flags; g_rec[g_n].colour_hash = h; g_n++; }
}
void bh_frame_end(void) { g_ends++; }

static uint16_t colour[4096];
static am_fb_panel_t g_p;

static unsigned run(int open, rec_t *out)
{
    am_fb_rpi4_t fb; am_display_sink_t s; am_display_line_t line; uint32_t v, u;
    memset(&fb, 0, sizeof fb);
    fb.base = (volatile uint32_t *)(uintptr_t)(FW_BASE + (1u << 20)); fb.pitch = 672u * 4u; fb.width = 672u; fb.height = 512u; fb.ready = 1;
    fb.margin_periods = 16u; fb.double_buffered = 1; fb.virt_height = 1024u;
    s = am_fb_rpi4_sink(&fb);
    memset(&g_p, 0, sizeof g_p);
    am_fb_rpi4_panel_attach(&fb, &g_p, &s);
    if (open) { char cells[AM_FB_PANEL_COLS]; unsigned r; memset(cells, 'M', AM_FB_PANEL_COLS);   /* R0575 (ADR-0086 A5.4): was cells[80], memset 80 */ am_fb_panel_show(&g_p); for (r = 0; r < 16u; r++) am_fb_panel_set_row(&g_p, r, cells, 0u); (void)am_fb_panel_render(&g_p); }
    am_fb_rpi4_panel_latch(&fb);
    if (open && s.on_line != fb.panel_line_open) { printf("  [FAIL] the sink was not switched to the panel's function\n"); return 0; }
    g_n = 0;
    for (v = 0; v < 313u; v++) {
        for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)((u * 31u + v * 7u) & 0x0FFFu);
        memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)v; line.units = (uint16_t)((v % 5u == 0u) ? 300u : 908u);
        line.flags = (uint8_t)(v & 1u);
        s.on_line(s.ctx, &line);
    }
    memcpy(out, g_rec, g_n * sizeof *out);
    return g_n;
}

int main(void)
{
    static rec_t closed[1024], opened[1024];
    unsigned nc, no;
    int fails = 0;
    if (fw_map() != 0) return 1;
    {
        am_fb_rpi4_t fb;
        /* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-5.2, specs/full_height.txt section 4): a flip build of a
         * driver with the tall rung (AM_FB_RPI4_TALL_HEIGHT defined) asks 784 x 572 first; the fake refuses it, the request this setup answered comes second.
         * Was: the one GRANT step alone. */
#if defined(AM_CORES_FLIP) && defined(AM_FB_RPI4_TALL_HEIGHT)
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, AM_FB_RPI4_WIDE_ROWS }};
        fw_reset(st, 2);
#else
        fw_step_t st[1] = {{ FW_GRANT, 672u, 512u,
#ifdef AM_CORES_FLIP
            AM_FB_RPI4_WIDE_ROWS
#else
            1024u
#endif
        }};
        fw_reset(st, 1);
#endif
        if (am_fb_rpi4_init(&fb) != 0) { printf("[FAIL] setup\n"); return 1; }
    }
    nc = run(0, closed);
    no = run(1, opened);
    if (nc != 313u) { printf("  [FAIL] the closed field folded %u rows, want 313 (every delivered row)\n", nc); fails++; }
    if (no != nc || memcmp(closed, opened, nc * sizeof *closed) != 0) { printf("  [FAIL] the bh_frame_row stream differs with the menu open (%u against %u rows)\n", no, nc); fails++; }
    else printf("  [PASS] the bh_frame_row stream of %u rows is identical with the menu open and closed\n", nc);
    printf("T-HASH: %s\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
