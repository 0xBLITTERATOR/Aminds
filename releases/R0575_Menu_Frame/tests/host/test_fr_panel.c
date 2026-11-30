/*
 * test_fr_panel.c - R0575 T-FR-GEOM, T-FR-PIX, T-FR-OWN (ADR-0086 Amendment A5; specs/menu_frame.txt 1, 2, 3, 12.2, 14.1-14.3), on the REAL driver (a scratch copy of
 * src/hal/rpi4/am_fb_rpi4.c, R0550's common.sh build_driver) and the real font, built with AM_EXT_DRIVES and AMINDS_DISK_MENU. Two builds of this one file, run by run_fr_tests.sh:
 *   - the NEW build: argv[1] = the pixel-hash file of the text region (12.2); the checks below run;
 *   - the BASE build (-DR0575_BASE_DRIVER): the pinned driver of main 77355793 (ref/base/am_fb_rpi4.{c,h}.txt) with its own constants: it only writes the same hash lines for
 *     the same scenarios; the runner compares the two files (T-FR-PIX (c)).
 * T-FR-GEOM: the constants, the host twin of main.c's static asserts, the covered lines and the grants (spec 14.1).
 * T-FR-PIX:  the panel's index buffers (both, after a show, a render, a latch swap and a second render) against an INDEPENDENT oracle written from spec 2.1 (not from the code and
 *            not from tests/host/preview_frame.py): the frame rows and columns, the margin, the text region from the font (spec 14.2 (a), (b)).
 * T-FR-OWN:  fb_panel_draw_row writes exactly the index rows a text row owns, no byte outside them (canaries), and over pseudo-random sequences a render changes bytes only inside
 *            the rows it was asked to draw (a write-shadow) (spec 14.3).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include "am_menu_font.h"

void uart0_puts(const char *s) { (void)s; }
static int fails, checks __attribute__((unused));
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); fails++; } } while (0)

#ifdef R0575_BASE_DRIVER
#define T_COLS 78u               /* the cells compared; the base panel has 80, the two last blank */
#define T_PANEL_COLS 80u
#else
#define T_COLS AM_FB_PANEL_COLS
#define T_PANEL_COLS AM_FB_PANEL_COLS
#endif

static am_fb_panel_t g_p;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; size_t i; for (i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; } return h; }

/* a deterministic scenario k: 16 rows of T_COLS cells, an attribute and a span each */
static uint32_t g_seed;
static uint32_t rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return g_seed >> 8; }
typedef struct { char cell[16][80]; uint8_t attr[16]; uint8_t c0[16], c1[16]; } scn_t;
static void make_scn(scn_t *s, unsigned k)
{
    unsigned r, c;
    g_seed = 0x5eed0000u + k * 7919u;
    memset(s, ' ', sizeof s->cell);
    for (r = 0; r < 16u; r++) {
        s->attr[r] = (uint8_t)((r == 2u || r == 13u) ? AM_FB_PANEL_ATTR_RULE : (((r + k) % 5u == 0u) ? AM_FB_PANEL_ATTR_BAR : AM_FB_PANEL_ATTR_TEXT));
        for (c = 0; c < T_COLS; c++) {
            uint32_t v = rnd();
            s->cell[r][c] = (char)((k % 4u == 0u) ? (v % 256u) : ((v % 9u == 0u) ? (1u + v % 6u) : (0x20u + v % 95u)));   /* k % 4 == 0: every byte, the write glyphs included */
        }
        if (r != 0u || k % 2u) { s->c0[r] = s->c1[r] = 0; }
        else { s->c0[r] = (uint8_t)(rnd() % 40u); s->c1[r] = (uint8_t)(s->c0[r] + rnd() % (T_COLS - s->c0[r] + 1u)); }
        if (r == 5u && (k % 3u == 0u)) { s->c0[r] = 10; s->c1[r] = 30; }
    }
}
static void load_scn(const scn_t *s)
{
    unsigned r;
    memset(&g_p, 0, sizeof g_p);
    am_fb_panel_show(&g_p);
    for (r = 0; r < 16u; r++) am_fb_panel_set_row_span(&g_p, r, s->cell[r], s->attr[r], s->c0[r], s->c1[r]);
}

/* ---- the 12.2 hash lines: the text region of every index row ---- */
static void dump_hashes(FILE *o)
{
    unsigned k, r, ir;
    for (k = 0; k < 40u; k++) {
        scn_t s; make_scn(&s, k); load_scn(&s);
        (void)am_fb_panel_render(&g_p);
        for (r = 0; r < 16u; r++) for (ir = 0; ir < AM_FB_PANEL_ROWPX; ir++) {
#ifdef R0575_BASE_DRIVER
            const uint8_t *row = g_p.buf[g_p.back & 1u] + (size_t)(r * AM_FB_PANEL_ROWPX + ir) * AM_FB_PANEL_W;
            fprintf(o, "scn %u row %u ir %u %016llx\n", k, r, ir, (unsigned long long)fnv(row + 0, 78u * 8u));
#else
            const uint8_t *row = g_p.buf[g_p.back & 1u] + (size_t)(AM_FB_PANEL_TEXT_IDX0 + r * AM_FB_PANEL_ROWPX + ir) * AM_FB_PANEL_W;
            fprintf(o, "scn %u row %u ir %u %016llx\n", k, r, ir, (unsigned long long)fnv(row + AM_FB_PANEL_PAD, 78u * 8u));
#endif
        }
    }
}

#ifndef R0575_BASE_DRIVER
/* ---- the ORACLE, from spec 2.1 (every number below is the spec's, not a macro of the code) ---- */
#define O_W 640u
#define O_IDX_H 136u
static unsigned o_owner(unsigned y)           /* the text row that owns index row y */
{
    if (y < 12u) return 0u;
    if (y >= 124u) return 15u;
    return (y - 4u) / 8u;
}
static uint8_t oracle(const scn_t *s, unsigned y, unsigned x)
{
    unsigned r, ir, cx, cell, k, ink;
    uint8_t bits;
    if (y == 0u || y == O_IDX_H - 1u) return 1u;                        /* the top and bottom border rows: all index 1 */
    if (x < 2u || x >= O_W - 2u) return 1u;                             /* the border columns */
    if (y <= 3u || (y >= 132u && y <= 134u)) return 0u;                 /* the margin rows */
    if (x < 8u || x >= O_W - 8u) return 0u;                             /* the margin columns */
    r = (y - 4u) / 8u; ir = (y - 4u) % 8u; cx = x - 8u; cell = cx / 8u; k = cx % 8u;
    if (s->attr[r] == AM_FB_PANEL_ATTR_RULE) return (ir == 3u || ir == 4u) ? 2u : 0u;
    bits = am_menu_font_glyph((uint8_t)s->cell[r][cell])[ir];
    ink = (bits >> (7u - k)) & 1u;
    if (s->attr[r] == AM_FB_PANEL_ATTR_BAR || (cell >= s->c0[r] && cell < s->c1[r])) return ink ? 0u : 3u;
    {
        unsigned code = (unsigned char)s->cell[r][cell];
        return ink ? ((code == 5u || code == 6u) ? 3u : 1u) : 0u;
    }
}
static unsigned check_buffer(const scn_t *s, unsigned b, const char *what)
{
    unsigned y, x, bad = 0, first_y = 0, first_x = 0;
    for (y = 0; y < O_IDX_H; y++) for (x = 0; x < O_W; x++)
        if (g_p.buf[b][(size_t)y * O_W + x] != oracle(s, y, x)) { if (!bad) { first_y = y; first_x = x; } bad++; }
    CHECK(bad == 0u, "%s: buffer %u equals the oracle (%u bytes differ; first at index row %u column %u)", what, b, bad, first_y, first_x);
    return bad;
}

static void t_geom(void)
{
    unsigned top, covered = 0, lo = 999, hi = 0, g;
    printf("--- T-FR-GEOM\n");
    CHECK(AM_FB_PANEL_BORDER == 2u && AM_FB_PANEL_MARGIN == 6u && AM_FB_PANEL_PAD == 8u && AM_FB_PANEL_COLS == 78u && AM_FB_PANEL_ROWS == 16u, "border 2, margin 6, pad 8, 78 x 16 cells");
    CHECK(AM_FB_PANEL_TEXT_W == 624u && AM_FB_PANEL_TEXT_H == 256u && AM_FB_PANEL_W == 640u && AM_FB_PANEL_H == 272u, "the text grid 624 x 256, the panel 640 x 272");
    CHECK(AM_FB_PANEL_TOP == 120u && AM_FB_PANEL_IDX_H == 136u && AM_FB_PANEL_BYTES == 87040u && AM_FB_PANEL_TEXT_IDX0 == 4u && AM_FB_PANEL_FRAME == AM_FB_PANEL_FG, "P_TOP 120, 136 index rows, 87,040 B, the grid's first index row 4, the frame in index 1");
    CHECK(sizeof g_p.buf[0] == 87040u && sizeof g_p.cell == 16u * 78u, "buf is 87,040 B a buffer, cell is 16 x 78");
    for (top = 0; top < 512u; top++) {
        if ((top - AM_FB_PANEL_TOP) < AM_FB_PANEL_H) {   /* the predicate of fb_on_line_panel, am_fb_rpi4.c:1078 */
            unsigned line = top / 2u + 44u;
            covered++; if (line < lo) lo = line; if (line > hi) hi = line;
        }
    }
    CHECK(covered == 272u && lo == 104u && hi == 239u, "272 framebuffer rows covered, machine lines %u..%u (136 lines)", lo, hi);
    for (g = 0; g < 5u; g++) {   /* (cols, width, height): the grants and the boundary of the third term of fits */
        static const struct { uint32_t margin, width, height; int fits; } c[5] = { { 16u, 672u, 512u, 1 }, { 0u, 640u, 512u, 1 }, { 16u, 672u, 392u, 1 }, { 16u, 672u, 391u, 0 }, { 0u, 639u, 512u, 0 } };
        am_fb_rpi4_t fb; am_display_sink_t sink; am_fb_panel_t *q = &g_p;
        memset(&fb, 0, sizeof fb); fb.margin_periods = c[g].margin; fb.width = c[g].width; fb.height = c[g].height;
        memset(&sink, 0, sizeof sink);
        memset(q, 0, sizeof *q);
        am_fb_rpi4_panel_attach(&fb, q, &sink);
        CHECK(q->fits == (uint8_t)c[g].fits, "fits for margin %u, width %u, height %u is %d (px0 %u)", c[g].margin, c[g].width, c[g].height, c[g].fits, (am_fb_rpi4_pres_cols(&fb) - AM_FB_PANEL_W) / 2u);
    }
    {   /* px0 at the two grants */
        am_fb_rpi4_t fb; memset(&fb, 0, sizeof fb);
        fb.margin_periods = 16u; CHECK((am_fb_rpi4_pres_cols(&fb) - AM_FB_PANEL_W) / 2u == 16u, "px0 16 at the wide grant");
        fb.margin_periods = 0u;  CHECK((am_fb_rpi4_pres_cols(&fb) - AM_FB_PANEL_W) / 2u == 0u, "px0 0 at the fallback");
    }
}

static void t_pix(void)
{
    unsigned k, b;
    char what[48];
    printf("--- T-FR-PIX\n");
    for (k = 0; k < 40u; k++) {
        scn_t s; make_scn(&s, k); load_scn(&s);
        snprintf(what, sizeof what, "scenario %u", k);
        (void)am_fb_panel_render(&g_p);                         /* the back buffer */
        b = g_p.back & 1u;
        check_buffer(&s, b, what);
        g_p.back ^= 1u;                                         /* the latch swap */
        (void)am_fb_panel_render(&g_p);                         /* the other buffer, at the first render after the swap (stale masks full at the show) */
        check_buffer(&s, g_p.back & 1u, what);
        check_buffer(&s, b, what);                              /* the first one is still whole */
    }
    {   /* the frame is exact in both buffers after a show and one render each, for the blank panel the composer starts from */
        scn_t s; memset(&s, ' ', sizeof s.cell); memset(s.attr, 0, sizeof s.attr); memset(s.c0, 0, sizeof s.c0); memset(s.c1, 0, sizeof s.c1);
        load_scn(&s); (void)am_fb_panel_render(&g_p); g_p.back ^= 1u; (void)am_fb_panel_render(&g_p);
        check_buffer(&s, 0u, "blank"); check_buffer(&s, 1u, "blank");
    }
}

static void t_own(void)
{
    unsigned r, b, y;
    static uint8_t before[AM_FB_PANEL_BYTES];
    printf("--- T-FR-OWN\n");
    for (b = 0; b < 2u; b++) for (r = 0; r < 16u; r++) {
        scn_t s; unsigned first, last, bad_in = 0, bad_out = 0;
        make_scn(&s, 3u + r); load_scn(&s);
        memset(g_p.buf[b], 0xEE, sizeof g_p.buf[b]);
        g_p.back = (uint8_t)b; g_p.stale[b] = (uint16_t)(1u << r);        /* only text row r is drawn */
        (void)am_fb_panel_render(&g_p);
        first = (r == 0u) ? 0u : 4u + 8u * r; last = (r == 15u) ? 135u : 11u + 8u * r;
        for (y = 0; y < AM_FB_PANEL_IDX_H; y++) {
            unsigned x;
            for (x = 0; x < AM_FB_PANEL_W; x++) {
                int own = (y >= first && y <= last);
                uint8_t v = g_p.buf[b][(size_t)y * AM_FB_PANEL_W + x];
                if (own && v == 0xEEu) bad_in++;
                if (!own && v != 0xEEu) bad_out++;
            }
        }
        CHECK(bad_in == 0u && bad_out == 0u, "text row %u, buffer %u: draws index rows %u..%u whole (%u unwritten) and nothing else (%u stray bytes)", r, b, first, last, bad_in, bad_out);
    }
    {   /* a write-shadow over pseudo-random sequences: a render changes bytes only inside the index rows of the rows it was asked to draw */
        unsigned trial, step, bad = 0;
        g_seed = 0xC0FFEEu;
        for (trial = 0; trial < 1000u; trial++) {
            scn_t s; make_scn(&s, trial % 40u); load_scn(&s);
            (void)am_fb_panel_render(&g_p); g_p.back ^= 1u; (void)am_fb_panel_render(&g_p);
            for (step = 0; step < 6u; step++) {
                unsigned nb = rnd() % 4u, i, bb = g_p.back & 1u, ok = 1;
                uint16_t want;
                for (i = 0; i < nb; i++) {
                    unsigned rr = rnd() % 16u; char cells[AM_FB_PANEL_COLS];
                    memcpy(cells, g_p.cell[rr], sizeof cells); cells[rnd() % AM_FB_PANEL_COLS] = (char)(0x21u + rnd() % 90u);
                    am_fb_panel_set_row_span(&g_p, rr, cells, g_p.attr[rr], g_p.span[rr][0], g_p.span[rr][1]);
                }
                memcpy(before, g_p.buf[bb], sizeof before);
                want = g_p.stale[bb];
                (void)am_fb_panel_render(&g_p);
                for (y = 0; y < AM_FB_PANEL_IDX_H && ok; y++) {
                    unsigned own = o_owner(y);
                    if (!((want >> own) & 1u) && memcmp(before + (size_t)y * AM_FB_PANEL_W, g_p.buf[bb] + (size_t)y * AM_FB_PANEL_W, AM_FB_PANEL_W) != 0) ok = 0;
                }
                if (!ok) bad++;
                if (rnd() % 2u) g_p.back ^= 1u;
            }
        }
        CHECK(bad == 0u, "1,000 pseudo-random sequences: no render changed a byte outside the index rows of the rows it drew (%u violations)", bad);
    }
}
#endif

int main(int argc, char **argv)
{
    FILE *o;
    if (argc < 2) { printf("usage: test_fr_panel <hash-file>\n"); return 2; }
    o = fopen(argv[1], "w");
    if (o == NULL) { printf("cannot open %s\n", argv[1]); return 2; }
    dump_hashes(o);
    fclose(o);
#ifndef R0575_BASE_DRIVER
    t_geom();
    t_pix();
    t_own();
    printf("test_fr_panel: %d checks, %d failures\n", checks, fails);
    printf("[%s] R0575 T-FR-GEOM, T-FR-PIX, T-FR-OWN\n", fails ? "FAIL" : "PASS");
#else
    printf("test_fr_panel (base): hashes written\n");
#endif
    return fails ? 1 : 0;
}
