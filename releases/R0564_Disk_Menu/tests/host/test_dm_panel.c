/*
 * test_dm_panel.c - R0564 T-PANEL (ADR-0086 A1.8, Acceptance 8; spec revision 3, 6.2, 6.4, 6.5, 10.2), on the REAL driver: a scratch copy
 * of src/hal/rpi4/am_fb_rpi4.c built by R0550's common.sh build_driver (run_panel_tests.sh), three ways (standard, AM_CORES_FLIP, and
 * AM_CORES_FLIP with 2,560 rows). The SAME file is also built against the BASE driver pinned by hash (ref/am_fb_rpi4_base.{c,h}, a2b1e900)
 * without AMINDS_DISK_MENU: then it only writes the closed scenarios' row hashes, and the runner compares them with this build's.
 *
 *   argv[1]: the file the closed scenarios' hashes are written to (both builds).
 *   closed: every row's bytes (hashed per scenario) equal the base's: 672 and 640 wide, LACE clear and set, both parities, short lines,
 *           the started flip mode; and the sink's on_line is the base function after every latch with the panel hidden.
 *   open  : every row equals the base function's except [px0, px1) of rows 120..391 (R0575, ADR-0086 A5.1: was 128..383), which hold the panel's palette values; on short
 *           lines too; the bytes land in the buffer the base drew into and no other buffer changes (C-8); fc_rows_after_marker[fc.d] rises
 *           by exactly 1 per window row (C-8); the switch only at a latch, never on_frame or ctx; a grant without `fits` never switches;
 *           the stale masks (k = 1, 2, up to 8 renders between latches, each render's rows within k*c + c and 16); the latched buffer never
 *           changes between two latches (never half a panel in flip images); am_fb_rpi4_panel_row_published, both rules, never early;
 *           the render's glyph bytes against the font table.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#ifdef AMINDS_DISK_MENU
#include "am_menu_font.h"
#endif

void uart0_puts(const char *s) { (void)s; }

static int fails, checks __attribute__((unused));
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

#define PITCH_CAN 2752u                    /* 672 * 4 + 64 */
#define NBUF_MEM  5u
static uint8_t *mem(void) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20)); }
static size_t mem_bytes(uint32_t height) { return (size_t)NBUF_MEM * height * PITCH_CAN; }
static uint16_t colour[4096];
static am_display_line_t line;

static void mkfb(am_fb_rpi4_t *fb, uint32_t margin, uint32_t width, uint32_t height, unsigned lace, unsigned parity)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)mem();
    fb->pitch = PITCH_CAN; fb->width = width; fb->height = height; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = margin; fb->lace = lace; fb->field_parity = parity;
    fb->double_buffered = 1; fb->virt_height = 2u * height;
    memset(mem(), 0xAA, mem_bytes(height));
}
static void mkline(uint32_t vpos, uint32_t units)
{
    uint32_t u;
    for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(((u * 7u) + vpos * 13u + 1u) & 0x0FFFu);
    memset(&line, 0, sizeof line);
    line.colour = colour; line.vpos = (uint16_t)vpos; line.units = (uint16_t)units;
}
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; size_t i; for (i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; } return h; }
/* R0579 (see closed_scenarios): the same hash over rows of PITCH_CAN bytes, skipping the 32-bit columns [c0, c1) of every row */
static uint64_t fnv_skip_cols(const uint8_t *p, size_t rows, uint32_t c0, uint32_t c1)
{
    uint64_t h = 1469598103934665603ull; size_t r, i;
    for (r = 0; r < rows; r++) for (i = 0; i < PITCH_CAN; i++) {
        if (i >= (size_t)c0 * 4u && i < (size_t)c1 * 4u) continue;
        h ^= p[r * PITCH_CAN + i]; h *= 1099511628211ull;
    }
    return h;
}

/* the closed scenarios: draw every line of a field through the sink's on_line, then hash the framebuffer memory */
static void closed_scenarios(FILE *out, am_display_line_fn *seen_fn)
{
    static const struct { uint32_t margin, width; } geo[2] = { { 16u, 672u }, { 0u, 640u } };
    static const uint32_t units[4] = { 908u, 520u, 250u, 0u };
    unsigned g, lace, par, u, started;
    for (g = 0; g < 2u; g++) for (lace = 0; lace < 2u; lace++) for (par = 0; par < 2u; par++) for (u = 0; u < 4u; u++) for (started = 0; started < 2u; started++) {
        am_fb_rpi4_t fb;
        am_display_sink_t s;
        uint32_t v;
#ifndef AM_CORES_FLIP
        if (started) continue;
#endif
        mkfb(&fb, geo[g].margin, geo[g].width, 512u, lace, par);
#ifdef AM_CORES_FLIP
        if (started) { fb.fc_on = 1; fb.fc.d = 2u; fb.fc_nbuf = 5u; }
#endif
        s = am_fb_rpi4_sink(&fb);
#ifdef AMINDS_DISK_MENU
        {
            static am_fb_panel_t p;
            memset(&p, 0, sizeof p);
            am_fb_rpi4_panel_attach(&fb, &p, &s);
            am_fb_rpi4_panel_latch(&fb);                           /* hidden: the sink keeps the base function */
            if (seen_fn != NULL) *seen_fn = s.on_line;
        }
#else
        (void)seen_fn;
#endif
        for (v = 0; v < 313u; v++) { mkline(v, (u == 1u) ? units[u] - (v % 3u) * 20u : units[u]); s.on_line(s.ctx, &line); }
        /* [AMENDED BY NAME, R0579 Gate 3, 2026-12-04 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579
         *  specs/visible_area.txt section 4: "margin-16 assertions on the six black columns ... amended in place and annotated; the ref/ copies ... are NOT
         *  edited"). R0579: A5 replaced this rule: at margin 16 (the 672 rung, A3's MID) columns 666..671 are no longer black - they are the TAIL, line w-1's
         *  columns written by row w's periods 0..5 (A5.D2). The base driver (ref/, a2b1e900, frozen) writes them black, so at margin 16 the hash skips those
         *  six columns of EVERY row of every buffer, in BOTH builds; every other byte is compared as before, and margin 0 (640) is hashed whole, as before.
         *  The tail's own content is R0579's T-PANEL / T-WIDE. Was: fnv(mem(), mem_bytes(512u)) for both geometries.] */
        fprintf(out, "closed geo=%u lace=%u parity=%u units=%u started=%u hash=%016llx\n", g, lace, par, u, started,
                (unsigned long long)(geo[g].margin == 16u ? fnv_skip_cols(mem(), (size_t)NBUF_MEM * 512u, 666u, 672u) : fnv(mem(), mem_bytes(512u))));
    }
}

#ifdef AMINDS_DISK_MENU
static am_fb_panel_t g_p;
static uint8_t g_before[NBUF_MEM * 512u * PITCH_CAN], g_after[NBUF_MEM * 512u * PITCH_CAN];

static void text_rows(unsigned seed)
{
    unsigned r, c;
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) {
        char cells[AM_FB_PANEL_COLS];   /* R0575 (ADR-0086 A5.4): was cells[80] */
        for (c = 0; c < AM_FB_PANEL_COLS; c++) cells[c] = (char)(0x20 + ((r * 7u + c * 3u + seed) % 95u));
        am_fb_panel_set_row(&g_p, r, cells, (r == 2u || r == 13u) ? AM_FB_PANEL_ATTR_RULE : (r == 5u ? AM_FB_PANEL_ATTR_BAR : AM_FB_PANEL_ATTR_TEXT));
    }
}
/* R0575 (ADR-0086 A5.1, spec 2.1): the expected index byte of the panel at (index row y, column x), from cell[], attr[] and the font table. THE LAYOUT IS THE SPEC'S, written
 * out here with its numbers (640 x 136 index rows: border 2, margin 6, text grid 78 x 16 at column 8 and index row 4); the old form took a text row and an index row of 8 and
 * 640 columns of text. Was: expect_idx(p, r, ir, x) over 16 x 8 x 640 with no frame. */
static uint8_t expect_idx(const am_fb_panel_t *p, unsigned y, unsigned x)
{
    unsigned r, ir, cx;
    if (y == 0u || y == 135u) return 1u;                      /* the top and bottom border rows: the frame colour (index 1) */
    if (x < 2u || x >= 638u) return 1u;                       /* the border columns */
    if (y <= 3u || (y >= 132u && y <= 134u)) return 0u;      /* the margin rows */
    if (x < 8u || x >= 632u) return 0u;                       /* the margin columns */
    r = (y - 4u) / 8u; ir = (y - 4u) % 8u; cx = x - 8u;
    {
        unsigned attr = p->attr[r];
        if (attr == AM_FB_PANEL_ATTR_RULE) return (ir == AM_FB_PANEL_RULE_IR0 || ir == AM_FB_PANEL_RULE_IR1) ? AM_FB_PANEL_RULE : AM_FB_PANEL_BG;
        {
            uint8_t bits = am_menu_font_glyph((uint8_t)p->cell[r][cx / 8u])[ir];
            int on = (bits >> (7u - (cx % 8u))) & 1u;
            if (attr == AM_FB_PANEL_ATTR_BAR) return on ? AM_FB_PANEL_BG : AM_FB_PANEL_BAR;
            return on ? AM_FB_PANEL_FG : AM_FB_PANEL_BG;
        }
    }
}
static int buffer_matches_cells(const am_fb_panel_t *p, unsigned b)
{
    unsigned y, x;
    for (y = 0; y < 136u; y++) for (x = 0; x < 640u; x++)
        if (p->buf[b][(size_t)y * 640u + x] != expect_idx(p, y, x)) return 0;
    return 1;
}

static uint8_t *row_ptr(const am_fb_rpi4_t *fb, unsigned buf, unsigned row) { return mem() + ((size_t)buf * fb->height + row) * fb->pitch; }

/* draw one line closed (the base) into a copy of the memory, then open, and compare: equal outside the panel, the panel inside it */
static void open_line_case(am_fb_rpi4_t *fb, am_display_sink_t *s, uint32_t vpos, uint32_t units, unsigned draw_buf, const char *what)
{
    am_display_line_fn open_fn = s->on_line;
    uint32_t cols = am_fb_rpi4_pres_cols(fb), px0 = (cols - AM_FB_PANEL_W) / 2u, top, x;
    unsigned r, nrows = (fb->lace & 1u) ? 1u : 2u, bad_in = 0, bad_out = 0;
    int under;
#ifdef AM_CORES_FLIP
    uint32_t before_rows = fb->fc_rows_after_marker[fb->fc_on ? fb->fc.d : 0];
#endif
    memset(mem(), 0x5A, mem_bytes(fb->height));
    mkline(vpos, units);
    s->on_line = fb->panel_line_closed;  s->on_line(s->ctx, &line);   /* the base's picture (the test puts the closed function back) */
    memcpy(g_before, mem(), mem_bytes(fb->height));
    memset(mem(), 0x5A, mem_bytes(fb->height));
    s->on_line = open_fn;                s->on_line(s->ctx, &line);   /* the open function */
    memcpy(g_after, mem(), mem_bytes(fb->height));
    top = (vpos - 44u) * 2u + ((fb->lace & 1u) ? (fb->field_parity & 1u) : 0u);
    under = vpos >= 44u && vpos < 300u && top >= AM_FB_PANEL_TOP && top < AM_FB_PANEL_TOP + AM_FB_PANEL_H;
    {   /* every byte outside the panel's rectangle of this line's rows equals the base's */
        size_t i, n = mem_bytes(fb->height);
        for (i = 0; i < n; i++) {
            size_t off = i, buf = off / ((size_t)fb->height * fb->pitch), rem = off % ((size_t)fb->height * fb->pitch);
            unsigned rr = (unsigned)(rem / fb->pitch), cx = (unsigned)((rem % fb->pitch) / 4u);
            int in = under && buf == draw_buf && rr >= top && rr < top + nrows && cx >= px0 && cx < px0 + AM_FB_PANEL_W;
            if (!in && g_after[i] != g_before[i]) bad_out++;
        }
    }
    if (under) {
        for (r = 0; r < nrows; r++) for (x = 0; x < AM_FB_PANEL_W; x++) {
            uint32_t v; uint8_t idx = g_p.buf[fb->panel_buf & 1u][((top - AM_FB_PANEL_TOP) >> 1) * AM_FB_PANEL_W + x];
            memcpy(&v, g_after + ((size_t)draw_buf * fb->height + top + r) * fb->pitch + (size_t)(px0 + x) * 4u, 4);
            if (v != g_p.pal[idx & 15u]) bad_in++;
        }
    }
    CHECK(bad_out == 0, "%s vpos %u units %u: every byte outside the panel equals the base's (%u differ)", what, vpos, units, bad_out);
    CHECK(bad_in == 0, "%s vpos %u units %u: the panel's %u row(s) hold the palette values (%u differ)", what, vpos, units, nrows, bad_in);
#ifdef AM_CORES_FLIP
    if (fb->fc_on) {
        uint32_t want = (vpos >= 44u && vpos < 300u) ? 2u : 0u;   /* two draws of a window row: the closed and the open function */
        CHECK(fb->fc_rows_after_marker[fb->fc.d] - before_rows == want, "%s vpos %u: fc_rows_after_marker[D] rose by 1 per draw of a window row (got %u, want %u)",
              what, vpos, fb->fc_rows_after_marker[fb->fc.d] - before_rows, want);
    }
#endif
    (void)row_ptr;
}

static void open_tests(void)
{
    am_fb_rpi4_t fb;
    am_display_sink_t s;
    static const struct { uint32_t margin, width; } geo[2] = { { 16u, 672u }, { 0u, 640u } };
    unsigned g, lace, par, mode;
    uint32_t v;

    for (g = 0; g < 2u; g++) for (lace = 0; lace < 2u; lace++) for (par = 0; par < 2u; par++) for (mode = 0; mode < 3u; mode++) {
        unsigned draw_buf;
        char what[96];
#ifndef AM_CORES_FLIP
        if (mode == 2u) continue;
#endif
        mkfb(&fb, geo[g].margin, geo[g].width, 512u, lace, par);
        if (mode == 0u) { fb.double_buffered = 0; draw_buf = 0u; }                 /* single-buffered: buffer 0 */
        else { fb.back_parity = 1u; draw_buf = 1u; }                                /* not started, double-buffered: back_parity's half */
#ifdef AM_CORES_FLIP
        if (mode == 2u) { fb.fc_on = 1; fb.fc.d = 3u; fb.fc_nbuf = 5u; draw_buf = 3u; }   /* started: D */
#endif
        snprintf(what, sizeof what, "open geo=%u lace=%u parity=%u mode=%u:", g, lace, par, mode);
        s = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &s);
        CHECK(g_p.fits == 1u, "%s the grant holds the panel", what);
        am_fb_panel_show(&g_p);
        text_rows(g * 4u + lace * 2u + par);
        (void)am_fb_panel_render(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(s.on_line == fb.panel_line_open && s.on_line != fb.panel_line_closed, "%s the latch switched on_line to the panel's function", what);
        CHECK(s.ctx == (void *)&fb, "%s ctx untouched", what);
        CHECK(fb.panel_top_x == (AM_FB_PANEL_TOP ^ AM_FB_PANEL_SHOWN_X), "%s panel_top_x shown", what);
        for (v = 100u; v < 245u; v += 7u) { open_line_case(&fb, &s, v, 908u, draw_buf, what); }
        open_line_case(&fb, &s, 104u, 908u, draw_buf, what);   /* R0575 (A5.1): the panel's first machine line (was 108) */
        open_line_case(&fb, &s, 239u, 908u, draw_buf, what);   /* its last (was 235) */
        open_line_case(&fb, &s, 108u, 260u, draw_buf, what);   /* a short line (n = 18 at margin 16): the panel whatever n */
        open_line_case(&fb, &s, 200u, 600u, draw_buf, what);   /* short, n inside the panel */
        open_line_case(&fb, &s, 235u, 0u, draw_buf, what);     /* no units: the base draws black; the panel still drawn */
        open_line_case(&fb, &s, 240u, 908u, draw_buf, what);   /* below the panel (row 392..): nothing changes (R0575: was 236) */
        open_line_case(&fb, &s, 103u, 908u, draw_buf, what);   /* above it (was 107) */
        am_fb_panel_hide(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(s.on_line == fb.panel_line_closed && fb.panel_top_x == 0u, "%s hidden at the next latch: the base function again", what);
    }

    {   /* a grant without `fits` never switches */
        mkfb(&fb, 16u, 672u, 300u, 0, 0);
        s = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &s);
        am_fb_panel_show(&g_p); text_rows(1); (void)am_fb_panel_render(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(g_p.fits == 0u && s.on_line == fb.panel_line_closed && fb.panel_top_x == 0u, "fits 0 (height 300): never switched");
        mkfb(&fb, 0u, 600u, 512u, 0, 0);
        s = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &s);
        am_fb_panel_show(&g_p); text_rows(1); (void)am_fb_panel_render(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(g_p.fits == 0u && s.on_line == fb.panel_line_closed, "fits 0 (width 600 at margin 0): never switched");
    }
    {   /* the switch only at a latch; the latched buffer unchanged between two latches; the stale masks */
        unsigned k, trial;
        uint32_t seed = 12345u;
        mkfb(&fb, 16u, 672u, 512u, 0, 0);
        s = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &s);
        am_fb_panel_show(&g_p); text_rows(0);
        CHECK(am_fb_panel_render(&g_p) == 16u, "the open's render draws the whole panel (16 rows)");
        CHECK(s.on_line == fb.panel_line_closed, "a render alone does not switch (the latch does)");
        am_fb_rpi4_panel_latch(&fb);
        CHECK(buffer_matches_cells(&g_p, fb.panel_buf), "after the first latch the latched buffer shows the cells");
        for (trial = 0; trial < 400u; trial++) {
            unsigned kk = (trial % 3u == 0u) ? 1u : ((trial % 3u == 1u) ? 2u : 1u + (trial % 8u));
            unsigned lb = fb.panel_buf;
            am_display_line_fn fn = s.on_line;
            static uint8_t snap[AM_FB_PANEL_BYTES];
            memcpy(snap, g_p.buf[lb], AM_FB_PANEL_BYTES);
            for (k = 0; k < kk; k++) {
                unsigned c, rr, nch, drawn;
                seed = seed * 1103515245u + 12345u;
                c = 1u + (seed >> 16) % ((seed >> 8) % 5u == 0u ? 11u : 3u);    /* a cursor move (2), a page change (11), ... */
                for (nch = 0; nch < c; nch++) {
                    char cells[AM_FB_PANEL_COLS]; unsigned x;   /* R0575 (ADR-0086 A5.4): was cells[80], % 80u */
                    seed = seed * 1103515245u + 12345u;
                    rr = (seed >> 16) % 16u;
                    memcpy(cells, g_p.cell[rr], AM_FB_PANEL_COLS); cells[(seed >> 4) % AM_FB_PANEL_COLS] = (char)(0x21 + (seed >> 24) % 90u);
                    for (x = 0; x < AM_FB_PANEL_COLS; x++) (void)x;
                    am_fb_panel_set_row(&g_p, rr, cells, g_p.attr[rr]);
                }
                drawn = am_fb_panel_render(&g_p);
                /* the first render into the other buffer after the open draws it whole (ADR-0086 D4.6: "the first change after the open renders
                 * the whole of the other buffer, once"); every later render is within k*c + c */
                CHECK((trial == 0u && k == 0u) ? drawn <= 16u : (drawn <= kk * c + c && drawn <= 16u), "trial %u: a render drew %u rows, within k*c + c = %u and 16", trial, drawn, kk * c + c);
                CHECK(fb.panel_buf == lb && s.on_line == fn, "trial %u: no latch, no change of panel_buf or on_line", trial);
                CHECK(memcmp(snap, g_p.buf[lb], AM_FB_PANEL_BYTES) == 0, "trial %u: the latched buffer unchanged by the render (never half a panel)", trial);
            }
            am_fb_rpi4_panel_latch(&fb);
            CHECK(buffer_matches_cells(&g_p, fb.panel_buf), "trial %u (k = %u): after the latch the shown buffer equals the cells", trial, kk);
            (void)am_fb_panel_render(&g_p);
            CHECK(buffer_matches_cells(&g_p, g_p.back), "trial %u: one render after the latch brings the back buffer current (its stale rows)", trial);
        }
    }
    {   /* am_fb_rpi4_panel_row_published: the non-flip rule, never early */
        mkfb(&fb, 16u, 672u, 512u, 0, 0);
        s = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &s);
        am_fb_panel_show(&g_p); text_rows(0); (void)am_fb_panel_render(&g_p);
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "no mark: not published");
        am_fb_panel_mark(&g_p);
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "marked, not latched: not published");
        am_fb_rpi4_panel_latch(&fb);
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "the carrying latch itself: not yet");
        am_fb_rpi4_panel_latch(&fb);
        CHECK(am_fb_rpi4_panel_row_published(&fb), "a later latch point: published (the non-flip rule)");
        am_fb_panel_mark(&g_p);
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "a new mark: not published until carried");
        am_fb_panel_hide(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "a latch with the panel hidden does not carry the mark");
    }
#ifdef AM_CORES_FLIP
    {   /* the flip rule: head advanced by 2 since the carrying latch */
        mkfb(&fb, 16u, 672u, 512u, 0, 0);
        fb.fc_on = 1; fb.fc.d = 1u; fb.fc_nbuf = 5u; fb.fc.head = 40u;
        s = am_fb_rpi4_sink(&fb);
        memset(&g_p, 0, sizeof g_p);
        am_fb_rpi4_panel_attach(&fb, &g_p, &s);
        am_fb_panel_show(&g_p); text_rows(0); (void)am_fb_panel_render(&g_p);
        am_fb_panel_mark(&g_p);
        am_fb_rpi4_panel_latch(&fb);
        CHECK(g_p.row_latch_head == 40u, "the carrying latch recorded head 40");
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "head + 0: not published");
        fb.fc.head = 41u; am_fb_rpi4_panel_latch(&fb);
        CHECK(!am_fb_rpi4_panel_row_published(&fb), "head + 1 (the buffer closed at the latch's own cut): not yet");
        fb.fc.head = 42u;
        CHECK(am_fb_rpi4_panel_row_published(&fb), "head + 2: published");
    }
#endif
    {   /* the palette: four Workbench colours, 4..15 equal index 0 */
        static const uint16_t rgb[4] = AM_FB_PANEL_RGB12;
        unsigned i;
        CHECK(rgb[0] == 0x05Au && rgb[1] == 0xFFFu && rgb[2] == 0x002u && rgb[3] == 0xF80u, "AM_FB_PANEL_RGB12 = 05A FFF 002 F80 (the host observation)");
        for (i = 4; i < 16u; i++) CHECK(g_p.pal[i] == g_p.pal[0], "pal[%u] equals pal[0]", i);
        CHECK(g_p.pal[0] != g_p.pal[1] && g_p.pal[1] != g_p.pal[3], "the roles' colours differ");
    }
}
#endif

int main(int argc, char **argv)
{
    am_fb_rpi4_t fb;
    FILE *out;
    am_display_line_fn seen = NULL;

    if (argc != 2) { printf("usage: %s <hash file>\n", argv[0]); return 2; }
    if (fw_map() != 0) return 1;
    {
        /* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-5.2, specs/full_height.txt section 4): a flip build of a
         * driver with the tall rung (its header defines AM_FB_RPI4_TALL_HEIGHT; the pinned base driver does not) asks 784 x 572 first; the fake refuses it, so
         * the request this setup always answered comes second and both drivers draw the same 512 frame. Was: the one GRANT step alone. */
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
        if (am_fb_rpi4_init(&fb) != 0) { printf("[FAIL] setup: am_fb_rpi4_init through the fake firmware\n"); return 1; }
    }
    out = fopen(argv[1], "w");
    if (out == NULL) return 2;
    closed_scenarios(out, &seen);
    fclose(out);
#ifdef AMINDS_DISK_MENU
    {
        am_display_sink_t s = am_fb_rpi4_sink(&fb);
        CHECK(seen == s.on_line, "closed: after a latch with the panel hidden, the sink's on_line is am_fb_rpi4_sink's own");
    }
    open_tests();
    printf("test_dm_panel (menu): %d checks, %d FAIL\n", checks, fails);
#else
    printf("test_dm_panel (base): the closed scenarios' hashes written\n");
#endif
    return fails ? 1 : 0;
}
