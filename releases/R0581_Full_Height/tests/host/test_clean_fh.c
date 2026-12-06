/*
 * test_clean_fh.c - R0581 Gate 3 (ADR-0058 Amendment A6.D4, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila
 * (Recommended)"; amending ADR-0052 A1.x and ADR-0084 D4.7 "height x pitch"; specs/full_height.txt revision 3, section 3, T-TCLEAN; FH-3.5, MA-2).
 * Model in force: Opus 5.5.
 * THE PER-FIELD CLEAN'S RANGE, on the REAL driver with common_fh.sh's CACHE-MAINTENANCE SEAM (build_driver <dir> clean): every `dc cvac` of the driver
 * calls am_test_clean(p) below, which records the cache line p names in a bitmap over the fake firmware's block. Then:
 *   (1) am_fb_rpi4_fc_publish_closing (flip build) and am_fb_rpi4_flip (both builds) on the TALL frame clean EXACTLY rows 0..567 of the buffer at its
 *       offset k x height x pitch - never the black rows 568..571, never the rows of a taller grant - and on a 512 frame exactly height x pitch;
 *   (2) THE INVARIANT: every store of fb_on_line, and of fb_on_line_panel with the menu open, over a whole field at the tall frame, margins 72 / 16 / 0,
 *       LACE clear and set, pitch 3136 and 3200, lies inside the cleaned set (the uncleaned rest of the buffer poisoned 0xAA and asserted untouched).
 *       The two R-PO replicas of main.c are byte-equal to fb_on_line on the same rows (T-TREPLICA, run_replica_fh.sh), which carries the invariant to them.
 * Gate 3 did NOT take the pad's cache-line skip (gate3_record.txt, the cost section): the clean is whole rows, so there is no init fall-back to assert.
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

#define NLINES (FW_MAP / 64u)
static uint8_t cleaned[NLINES];
static uint32_t n_calls, n_misaligned, n_outside;
void am_test_clean(uintptr_t p);
void am_test_clean(uintptr_t p)
{
    n_calls++;
    if (p & 63u) n_misaligned++;
    if (p < FW_BASE || p >= FW_BASE + FW_MAP) { n_outside++; return; }
    cleaned[(p - FW_BASE) / 64u] = 1u;
}
static void clean_reset(void) { memset(cleaned, 0, sizeof cleaned); n_calls = n_misaligned = n_outside = 0u; }
/* the cleaned set equals [a, a + len) exactly, at cache-line granularity (a and len multiples of 64 here) */
static int cleaned_is(uintptr_t a, uintptr_t len)
{
    uint32_t i, lo = (uint32_t)((a - FW_BASE) / 64u), hi = (uint32_t)((a + len - FW_BASE) / 64u);
    for (i = 0; i < NLINES; i++) if (cleaned[i] != (i >= lo && i < hi)) { printf("         line %u (offset %u) cleaned=%u, expected %u\n", i, i * 64u, cleaned[i], i >= lo && i < hi); return 0; }
    return 1;
}
/* every byte of [base, base + span) that differs from 0xAA lies in a cleaned line */
static uint32_t stores_outside(uintptr_t base, size_t span)
{
    size_t i; uint32_t bad = 0u;
    for (i = 0; i < span; i++) if (((uint8_t *)base)[i] != 0xAA && !cleaned[(base + i - FW_BASE) / 64u]) bad++;
    return bad;
}

static am_fb_panel_t g_p;

int main(void)
{
    am_fb_rpi4_t fb;
    printf("=== R0581 test_clean_fh: the per-field clean covers rows 0..567 on the tall frame (ADR-0058 A6.D4) ===\n");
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
        CHECK(am_fb_rpi4_init(&fb) == 0 && n_calls > 0u && n_misaligned == 0u && n_outside == 0u, "setup: init through the fake firmware (its boot clear went through the seam: %u lines)", n_calls);
    }
    {
        am_fb_rpi4_t f; memset(&f, 0, sizeof f); f.tall = 1u; f.height = 572u;
        CHECK(am_fb_rpi4_clean_rows(&f) == 568u, "clean_rows on the tall frame = 2 x 284 = 568 (rows 568..571 never)");
        f.tall = 1u; f.height = 580u;
        CHECK(am_fb_rpi4_clean_rows(&f) == 568u, "clean_rows on a 580-row tall grant = 568 (never the taller grant's rows)");
        f.tall = 0u; f.height = 512u;
        CHECK(am_fb_rpi4_clean_rows(&f) == 512u, "clean_rows on the 512 frame = height");
    }
    {   /* (1) am_fb_rpi4_flip: both builds */
        static const geo_t gs[4] = { { 72u, 784u, 572u, 3136u, 1u }, { 72u, 784u, 572u, 3200u, 1u }, { 72u, 784u, 580u, 3136u, 1u }, { 72u, 784u, 512u, 3136u, 0u } };
        unsigned gi, par;
        for (gi = 0; gi < 4u; gi++) for (par = 0; par < 2u; par++) {
            const geo_t *g = &gs[gi];
            const uintptr_t base = (uintptr_t)mem();
            const uint32_t rows = g->tall == 1u ? 568u : g->height;
            mkfb(&fb, g, 0u, 0u, 2u * g->height + 4u);
            clean_reset();
            am_fb_rpi4_flip(&fb, par);
            CHECK(n_misaligned == 0u && cleaned_is(base + (uintptr_t)par * g->height * g->pitch, (uintptr_t)rows * g->pitch),
                  "am_fb_rpi4_flip, %s height %u pitch %u, parity %u: cleaned exactly rows 0..%u of buffer %u (offset %u x %u x %u)",
                  g->tall == 1u ? "tall" : "512", g->height, g->pitch, par, rows - 1u, par, par, g->height, g->pitch);
        }
    }
#ifdef AM_CORES_FLIP
    {   /* (1) am_fb_rpi4_fc_publish_closing: one and two closing buffers */
        static const geo_t gs[3] = { { 72u, 784u, 572u, 3136u, 1u }, { 72u, 784u, 572u, 3200u, 1u }, { 72u, 784u, 512u, 3136u, 0u } };
        static fc_pub_t P;
        unsigned gi, k;
        for (gi = 0; gi < 3u; gi++) for (k = 0; k < 5u; k++) {
            const geo_t *g = &gs[gi];
            const uintptr_t base = (uintptr_t)mem();
            const uint32_t rows = g->tall == 1u ? 568u : g->height;
            mkfb(&fb, g, 0u, 0u, 5u * g->height + 4u);
            fb.fc_nbuf = 5u; am_fb_rpi4_fc_start(&fb, 0u);
            fb.fc.nclosing = 1u; fb.fc.closing[0] = k;
            memset(&P, 0, sizeof P);
            clean_reset();
            am_fb_rpi4_fc_publish_closing(&fb, &P);
            CHECK(n_misaligned == 0u && cleaned_is(base + (uintptr_t)k * g->height * g->pitch, (uintptr_t)rows * g->pitch),
                  "publish_closing, %s pitch %u, closing buffer %u: cleaned exactly its rows 0..%u at offset %u x %u x %u",
                  g->tall == 1u ? "tall" : "512", g->pitch, k, rows - 1u, k, g->height, g->pitch);
        }
        {
            const geo_t *g = &gs[0];
            const uintptr_t base = (uintptr_t)mem();
            uint32_t i, ok = 1, r;
            mkfb(&fb, g, 0u, 0u, 5u * 572u + 4u);
            fb.fc_nbuf = 5u; am_fb_rpi4_fc_start(&fb, 0u);
            fb.fc.nclosing = 2u; fb.fc.closing[0] = 3u; fb.fc.closing[1] = 1u;
            memset(&P, 0, sizeof P);
            clean_reset();
            am_fb_rpi4_fc_publish_closing(&fb, &P);
            for (i = 0; i < 5u; i++) for (r = 0; r < 572u; r++) {
                uint32_t want = ((i == 1u || i == 3u) && r < 568u) ? 1u : 0u;
                uintptr_t a = base + ((uintptr_t)i * 572u + r) * 3136u;
                uint32_t l = (uint32_t)((a - FW_BASE) / 64u), e = (uint32_t)((a + 3136u - FW_BASE) / 64u);
                for (; l < e; l++) if (cleaned[l] != want) ok = 0;
            }
            CHECK(ok, "publish_closing with two closing buffers (3, 1): rows 0..567 of each cleaned, rows 568..571 of each and every other buffer not");
        }
    }
#endif
    {   /* (2) THE INVARIANT: every store of the sink (and of the panel, menu open) at every geometry lies in the cleaned set */
        static const geo_t gs[4] = { { 72u, 784u, 572u, 3136u, 1u }, { 72u, 784u, 572u, 3200u, 1u }, { 16u, 672u, 572u, 2752u, 1u }, { 0u, 640u, 572u, 2624u, 1u } };
        unsigned gi, lace, menu;
        for (gi = 0; gi < 4u; gi++) for (lace = 0; lace < 2u; lace++) for (menu = 0; menu < 2u; menu++) {
            const geo_t *g = &gs[gi];
            const uintptr_t base = (uintptr_t)mem();
            am_display_sink_t sink;
            uint32_t w, bad;
            mkfb(&fb, g, lace, lace, g->height + 8u);
            sink = am_fb_rpi4_sink(&fb);
#if defined(AMINDS_DISK_MENU)
            if (menu) {
                uint32_t r, x; char cells[AM_FB_PANEL_COLS];
                memset(&g_p, 0, sizeof g_p);
                am_fb_rpi4_panel_attach(&fb, &g_p, &sink);
                am_fb_panel_show(&g_p);
                for (r = 0; r < AM_FB_PANEL_ROWS; r++) { for (x = 0; x < AM_FB_PANEL_COLS; x++) cells[x] = (char)(0x21u + (r + x) % 90u); am_fb_panel_set_row(&g_p, r, cells, AM_FB_PANEL_ATTR_TEXT); }
                (void)am_fb_panel_render(&g_p);
                am_fb_rpi4_panel_latch(&fb);
            }
#else
            if (menu) continue;
            (void)g_p;
#endif
            for (w = 0; w < 313u; w++) { mkline(w, 908u); sink.on_line(sink.ctx, &line); }
            clean_reset();
            am_fb_rpi4_flip(&fb, 0u);
            bad = stores_outside(base, (size_t)(g->height + 8u) * g->pitch);
            CHECK(bad == 0u && rows_aa(g->pitch, 0, 568u, g->height + 8u), "invariant: margin %u pitch %u lace %u%s: every byte the field wrote lies in the cleaned set (rows 0..567); rows 568.. untouched (%u outside)",
                  g->margin, g->pitch, lace, menu ? ", menu open" : "", bad);
        }
    }
    printf("test_clean_fh: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
