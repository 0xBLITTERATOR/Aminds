/*
 * test_xd_panel.c - R0572 T-XD-FONT and T-XD-PANEL (ADR-0086 Amendment A3.5, A3.9; specs/external_drives_menu.txt 7, 8, 14.6; written BEFORE the code:
 * it fails on B's text, docs/gate3/base_fail/), on the REAL driver (a scratch copy of src/hal/rpi4/am_fb_rpi4.c, R0550's common.sh build_driver) and the REAL
 * menu unit, font and composer. Two builds of this one file, run by run_xd_panel_tests.sh:
 *   - the XD build (AM_EXT_DRIVES, AMINDS_DISK_MENU): argv[1] = the pixel-hash file, argv[2] = the preview dump (compared by preview_equal.py);
 *   - the BASE build (-DR0572_BASE): the pinned R0569 driver and composer, no option: writes only the hash file; the runner compares the two.
 * Checks: (T-XD-FONT) the six glyphs equal the spec's 8.5 text, the table has 102 glyphs, every other byte below 0x20 and above 0x7E is the substitute,
 * the composer's name-byte mapping gives the pixels the base gives for every name byte 0x00-0xFF; (T-XD-PANEL) the span draws [c0, c1) with ink 0 on 3
 * and only there, the colour of the write form per tab state, a span-only change is stale, rows without a span are the base's draw.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include "am_menu_font.h"
#include "am_disk_menu.h"

void uart0_puts(const char *s) { (void)s; }
/* the menu unit's calls into the input port: stubs (the panel test never drives the filter) */
bool am_input_port_push_key(am_input_port_t *port, am_kbd_event_t ev) { (void)port; (void)ev; return true; }
bool am_input_port_push_pointing(am_input_port_t *port, am_pointing_event_t ev) { (void)port; (void)ev; return true; }
unsigned am_input_port_release_held(am_input_port_t *port, uint8_t keep, uint8_t out_codes[16]) { (void)port; (void)keep; memset(out_codes, 0, 16); return 0; }
bool am_input_port_key_down(const am_input_port_t *port, uint8_t code) { (void)port; (void)code; return false; }
static int fails, checks __attribute__((unused));
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); fails++; } } while (0)

static am_fb_panel_t g_p;
static char g_names[300][300];
static const char *entry(void *ctx, unsigned i) { (void)ctx; return g_names[i % 300u]; }
static am_dm_names_t g_n = { entry, NULL, "Foreign_power_on.adf" };

static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; size_t i; for (i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; } return h; }
/* R0575 (ADR-0086 A5; spec 13.0): rowpix(r) is the first pixel of text row r's TEXT REGION: in the new panel the grid starts at column AM_FB_PANEL_PAD of index row TEXT_IDX0 + 8r (the frame and the margin
 * are not text); the base build's header has no such constants. Was: g_p.buf[back] + r * ROWPX * W (the old panel: text from column 0 of index row 8r). The hashes below fold the 8 index rows of
 * the 78-cell text region, so the two builds agree iff their text pixels agree (spec 12.2). */
#ifdef R0572_BASE
static const uint8_t *rowpix(unsigned r) { return g_p.buf[g_p.back & 1u] + (size_t)r * AM_FB_PANEL_ROWPX * AM_FB_PANEL_W; }
#else
static const uint8_t *rowpix(unsigned r) { return g_p.buf[g_p.back & 1u] + (size_t)(AM_FB_PANEL_TEXT_IDX0 + r * AM_FB_PANEL_ROWPX) * AM_FB_PANEL_W + AM_FB_PANEL_PAD; }
#endif
static uint64_t row_hash(unsigned r)
{
    uint64_t h = 1469598103934665603ull;
    unsigned ir;
    for (ir = 0; ir < AM_FB_PANEL_ROWPX; ir++) { h ^= fnv(rowpix(r) + (size_t)ir * AM_FB_PANEL_W, 78u * AM_FB_PANEL_CELL_W); h *= 1099511628211ull; }
    return h;
}
static void fresh_panel(void) { memset(&g_p, 0, sizeof g_p); am_fb_panel_show(&g_p); }

#ifdef R0572_BASE
/* the BASE: R0569's composer and driver. A row is composed, set and rendered; the pixels are hashed */
typedef struct { uint16_t count; uint16_t place; uint16_t current; uint8_t drive; uint8_t busy; } base_view_t;
static unsigned compose_set(unsigned row, const am_dm_hostview_t *hv, const base_view_t *v, am_dm_outcome_t ans, char out[AM_FB_PANEL_COLS])
{
    unsigned a = am_dm_row_text(hv, (const am_dm_view_t *)v, ans, &g_n, row, out);
    am_fb_panel_set_row(&g_p, row, out, a);
    return a;
}
#else
static unsigned compose_set(unsigned row, const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, char out[AM_FB_PANEL_COLS])
{
    am_dm_span_t sp; unsigned a;
    a = am_dm_row_text(hv, v, ans, 0u, &g_n, row, out, &sp);
    am_fb_panel_set_row_span(&g_p, row, out, a, sp.c0, sp.c1);
    return a;
}
#endif

/* the pixel hashes the XD build and the base build must agree on: list rows with a name byte b (0x00-0xFF) in them, row 14 statuses, the rules */
static void hash_scenarios(FILE *out)
{
    unsigned b, r, i;
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    for (b = 0; b < 256u; b++) {
        am_dm_hostview_t hv;
#ifdef R0572_BASE
        base_view_t v;
#else
        am_dm_view_t v;
#endif
        char cells[AM_FB_PANEL_COLS];
        memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
        v.count = 5; v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 1;
        hv.state = AM_DM_OPEN; hv.cursor = 2;
#ifndef R0572_BASE
        v.u[0].conn = 1; v.pend_unit = 0xFFu;
#endif
        snprintf(g_names[2], sizeof g_names[2], "A%cB%c", (char)(b ? b : 'x'), (char)(b ? b : 'y'));
        if (b == 0u) { g_names[2][1] = '\0'; }
        fresh_panel();
        for (r = 2; r <= 13u; r++) (void)compose_set(r, &hv, &v, AM_DM_OUT_NONE, cells);
        (void)am_fb_panel_render(&g_p);
        for (r = 2; r <= 13u; r++) fprintf(out, "byte %02x row %u %016llx\n", b, r, (unsigned long long)row_hash(r));
    }
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    {   /* the printable-name rows, the status row, the rules, a cut name */
        am_dm_hostview_t hv;
#ifdef R0572_BASE
        base_view_t v;
#else
        am_dm_view_t v;
#endif
        static const am_dm_outcome_t outs[] = { AM_DM_OUT_NONE, AM_DM_OUT_REFUSED_EJECT, AM_DM_OUT_REFUSED_KEPT, AM_DM_OUT_EMPTY_LOAD, AM_DM_OUT_REFUSED_HASH };
        unsigned o; char cells[AM_FB_PANEL_COLS];
        memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
        v.count = 12; v.drive = AM_DM_DRIVE_FOREIGN; v.current = 3; hv.state = AM_DM_OPEN; hv.cursor = 4;
#ifndef R0572_BASE
        v.u[0].conn = 1; v.pend_unit = 0xFFu;
#endif
        memset(g_names[6], 'n', 60); g_names[6][60] = '\0';   /* R0575 (A5.4): was 120 characters, cut in both builds at cell 79; the 78-cell grid cuts at cell 77, so the cut is T-FR-ROWS's; a 60-character name is whole in both */
        for (o = 0; o < sizeof outs / sizeof outs[0]; o++) {
            fresh_panel();
            for (r = 2; r <= 14u; r++) (void)compose_set(r, &hv, &v, outs[o], cells);
            (void)am_fb_panel_render(&g_p);
            for (r = 2; r <= 14u; r++) fprintf(out, "scn %u row %u %016llx\n", o, r, (unsigned long long)row_hash(r));
        }
    }
}

#ifndef R0572_BASE
static const char *k_glyph[6][8] = {   /* specs/external_drives_menu.txt 8.5, verbatim */
    { "########", "#...####", "#...####", "#.######", "#.#.....", "#.######", "########", "........" },
    { "#####...", "##...#..", "##....#.", "#####.#.", "....#.#.", "#####.#.", "#######.", "........" },
    { "#####...", "#####...", "#####...", "########", "###.....", "########", "########", "........" },
    { ".####...", ".#####..", ".######.", "#######.", "....###.", "#######.", "#######.", "........" },
    { "########", "#...####", "#...####", "#..#.#.#", "#.#.#.#.", "#..#.#.#", "########", "........" },
    { "#####...", "##...#..", "##....#.", ".#.#..#.", "#.#.#.#.", ".#.#..#.", "#######.", "........" } };

static unsigned px(unsigned tr, unsigned ir, unsigned c, unsigned k) { return rowpix(tr)[(size_t)ir * AM_FB_PANEL_W + c * AM_FB_PANEL_CELL_W + k]; }

/* the expected ink and paper of a cell (spec 7.2, 7.4) */
static void exp_colours(unsigned attr, unsigned code, int in_span, unsigned *ink, unsigned *paper)
{
    if (attr == AM_DM_ATTR_BAR || in_span) { *ink = 0; *paper = 3; }
    else if (code == 5u || code == 6u) { *ink = 3; *paper = 0; }
    else { *ink = 1; *paper = 0; }
}
static int row_matches(unsigned tr, const char *cells, unsigned attr, unsigned c0, unsigned c1)
{
    unsigned ir, c, k;
    for (ir = 0; ir < AM_FB_PANEL_ROWPX; ir++) for (c = 0; c < AM_FB_PANEL_COLS; c++) {
        const uint8_t *g = am_menu_font_glyph((uint8_t)cells[c]);
        unsigned ink, paper;
        exp_colours(attr, (unsigned char)cells[c], c >= c0 && c < c1, &ink, &paper);
        for (k = 0; k < 8u; k++) {
            unsigned want = ((g[ir] >> (7u - k)) & 1u) ? ink : paper;
            if (px(tr, ir, c, k) != want) return 0;
        }
    }
    return 1;
}

static void t_font(void)
{
    unsigned code, ir, k, ok;
    printf("--- T-XD-FONT\n");
    CHECK(AM_MENU_FONT_COUNT == 102u, "the table has 102 glyphs (96 + 6)");
    CHECK(AM_MENU_FONT_SUB == 95u, "the substitute stays at index 95");
    for (code = 1; code <= 6u; code++) {
        const uint8_t *g = am_menu_font_glyph((uint8_t)code);
        ok = 1;
        for (ir = 0; ir < 8u; ir++) for (k = 0; k < 8u; k++) if ((((g[ir] >> (7u - k)) & 1u) != 0u) != (k_glyph[code - 1u][ir][k] == '#')) ok = 0;
        CHECK(ok, "glyph 0x%02x equals the spec's 8.5 drawing", code);
        CHECK(g != am_menu_font[AM_MENU_FONT_SUB], "glyph 0x%02x is not the substitute", code);
        CHECK(g == am_menu_font[95u + code], "glyph 0x%02x is table index %u", code, 95u + code);
    }
    for (code = 0; code < 256u; code++) {
        const uint8_t *g = am_menu_font_glyph((uint8_t)code);
        if ((code >= 0x20u && code <= 0x7Eu) || (code >= 1u && code <= 6u)) continue;
        if (g != am_menu_font[AM_MENU_FONT_SUB]) { CHECK(0, "byte 0x%02x is not the substitute", code); break; }
    }
    CHECK(am_menu_font_glyph(0x00) == am_menu_font[95] && am_menu_font_glyph(0x07) == am_menu_font[95] && am_menu_font_glyph(0x1F) == am_menu_font[95] && am_menu_font_glyph(0x7F) == am_menu_font[95] && am_menu_font_glyph(0xC4) == am_menu_font[95],
          "0x00, 0x07, 0x1F, 0x7F, 0xC4 draw the substitute");
    {   /* the gutter rules the generator checks: column 7 empty except the left halves 01, 03, 05; row 7 empty in all six */
        for (code = 1; code <= 6u; code++) {
            const uint8_t *g = am_menu_font_glyph((uint8_t)code);
            int left = (code & 1u);
            for (ir = 0; ir < 8u; ir++) { if (!left && (g[ir] & 1u)) CHECK(0, "glyph %u: column 7 has ink in a right half", code); }
            CHECK(g[7] == 0u, "glyph %u: row 7 is empty", code);
        }
    }
}

static void t_panel(void)
{
    char cells[AM_FB_PANEL_COLS];
    unsigned t, f, r, c, ir, k, bad;
    printf("--- T-XD-PANEL (d): the span draws [c0, c1) with ink 0 on paper 3, and only there\n");
    for (c = 0; c < AM_FB_PANEL_COLS; c++) cells[c] = (char)('A' + (c % 26u));
    {
        static const unsigned sp[][2] = { { 0, 0 }, { 0, 11 }, { 11, 22 }, { 33, 44 }, { 5, 6 }, { 0, AM_FB_PANEL_COLS }, { AM_FB_PANEL_COLS - 1u, AM_FB_PANEL_COLS } };   /* R0575: was { 0, 80 }, { 79, 80 } */
        for (t = 0; t < sizeof sp / sizeof sp[0]; t++) {
            fresh_panel();
            am_fb_panel_set_row_span(&g_p, 0, cells, AM_FB_PANEL_ATTR_TEXT, (uint8_t)sp[t][0], (uint8_t)sp[t][1]);
            (void)am_fb_panel_render(&g_p);
            CHECK(row_matches(0, cells, AM_FB_PANEL_ATTR_TEXT, sp[t][0], sp[t][1]), "span [%u, %u): ink 0 on 3 inside, ink 1 on 0 outside", sp[t][0], sp[t][1]);
        }
    }
    printf("--- T-XD-PANEL (d2): the colour per tab state, over the pixels of the tab row\n");
    for (t = 0; t < 4u; t++) for (f = 0; f < 3u; f++) {
        am_dm_hostview_t hv; am_dm_view_t v; am_dm_span_t sp; unsigned a;
        memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
        v.count = 12; v.pend_unit = 0xFFu;
        for (k = 0; k < 4u; k++) { v.u[k].conn = (uint8_t)(k <= 2u); v.u[k].light = (uint8_t)((f + k) % 3u); }
        hv.state = AM_DM_OPEN; hv.tab = (uint8_t)t; hv.cursor = 4;
        a = am_dm_row_text(&hv, &v, AM_DM_OUT_NONE, 0u, &g_n, 0, cells, &sp);
        fresh_panel();
        am_fb_panel_set_row_span(&g_p, 0, cells, a, sp.c0, sp.c1);
        (void)am_fb_panel_render(&g_p);
        CHECK(row_matches(0, cells, a, sp.c0, sp.c1), "tab %u, forms rotated by %u: every cell in its colours (OFF/LIT white or inverse, WRITE orange or inverse, blanks)", t, f);
        bad = 0;
        for (ir = 0; ir < 8u; ir++) for (c = 0; c < AM_FB_PANEL_COLS; c++) for (k = 0; k < 8u; k++) {
            unsigned p = px(0, ir, c, k), in_span = (c >= sp.c0 && c < sp.c1), code = (unsigned char)cells[c];
            if (p == 3u && !in_span && !(code == 5u || code == 6u)) bad++;
        }
        CHECK(bad == 0u, "tab %u: index 3 never appears outside the span but as the write halves' ink (%u)", t, bad);
    }
    {   /* a BAR row with the codes 5 and 6 draws inverse; a name byte 0x05 in a list row is the substitute in normal colours */
        char row5[AM_FB_PANEL_COLS];
        memset(row5, ' ', AM_FB_PANEL_COLS); row5[3] = 5; row5[4] = 6; row5[10] = 3; row5[11] = 4;
        fresh_panel(); am_fb_panel_set_row_span(&g_p, 4, row5, AM_FB_PANEL_ATTR_BAR, 0, 0); (void)am_fb_panel_render(&g_p);
        CHECK(row_matches(4, row5, AM_FB_PANEL_ATTR_BAR, 0, 0), "a BAR row with 0x05/0x06: inverse (ink 0 on 3), never 3 on 3");
        fresh_panel(); am_fb_panel_set_row_span(&g_p, 5, row5, AM_FB_PANEL_ATTR_TEXT, 0, 0); (void)am_fb_panel_render(&g_p);
        CHECK(row_matches(5, row5, AM_FB_PANEL_ATTR_TEXT, 0, 0), "a TEXT row with 0x05/0x06 and 0x03/0x04, no span: the write halves orange, the lit halves white");
        {   /* LIT 0x03/0x04 never orange (M28) and OFF 0x01/0x02 never orange */
            unsigned any3 = 0;
            for (ir = 0; ir < 8u; ir++) for (k = 0; k < 16u; k++) if (px(5, ir, 10u + k / 8u, k % 8u) == 3u) any3++;
            CHECK(any3 == 0u, "the LIT halves (0x03, 0x04) draw no orange pixel");
        }
        memset(row5, ' ', AM_FB_PANEL_COLS);
        {
            unsigned bad2 = 0;
            for (k = 0; k < 40u; k++) row5[k] = (char)(k % 7u);   /* 0x00..0x06 mixed */
            fresh_panel(); am_fb_panel_set_row_span(&g_p, 6, row5, AM_FB_PANEL_ATTR_TEXT, 0, 0); (void)am_fb_panel_render(&g_p);
            for (c = 0; c < 40u; c++) { unsigned code = (unsigned char)row5[c]; if (code == 0 || (code >= 1 && code <= 4)) { for (ir = 0; ir < 8u; ir++) for (k = 0; k < 8u; k++) if (px(6, ir, c, k) == 3u) bad2++; } }
            CHECK(bad2 == 0u, "codes 0x00-0x04 never draw index 3 outside a bar row or a span (%u)", bad2);
        }
    }
    printf("--- T-XD-PANEL: a row whose span changes is stale; a row with no span change and no cell change is not\n");
    memset(cells, ' ', AM_FB_PANEL_COLS); cells[2] = 'x';
    fresh_panel();
    am_fb_panel_set_row_span(&g_p, 0, cells, AM_FB_PANEL_ATTR_TEXT, 0, 11); (void)am_fb_panel_render(&g_p);
    g_p.stale[0] = 0; g_p.stale[1] = 0;
    am_fb_panel_set_row_span(&g_p, 0, cells, AM_FB_PANEL_ATTR_TEXT, 0, 11);
    CHECK(g_p.stale[0] == 0u && g_p.stale[1] == 0u, "identical cells, attribute and span: not stale");
    am_fb_panel_set_row_span(&g_p, 0, cells, AM_FB_PANEL_ATTR_TEXT, 11, 22);
    CHECK((g_p.stale[0] & 1u) && (g_p.stale[1] & 1u), "only the span changed (a selection move): row 0 stale in both buffers");
    g_p.stale[0] = 0; g_p.stale[1] = 0;
    am_fb_panel_set_row_span(&g_p, 0, cells, AM_FB_PANEL_ATTR_TEXT, 11, 21);
    CHECK((g_p.stale[0] & 1u) && (g_p.stale[1] & 1u), "the span's end moved by one cell: stale");
    g_p.stale[0] = 0; g_p.stale[1] = 0;
    am_fb_panel_set_row(&g_p, 0, cells, AM_FB_PANEL_ATTR_TEXT);
    CHECK((g_p.stale[0] & 1u) && (g_p.stale[1] & 1u), "am_fb_panel_set_row (no span) after a span: the span cleared, so stale");
    (void)r;
    printf("--- T-XD-PANEL: show clears the spans\n");
    fresh_panel();
    CHECK(g_p.span[0][0] == 0u && g_p.span[0][1] == 0u && g_p.span[15][1] == 0u, "a shown panel has no span");
}

static void dump_preview(FILE *o)
{
    /* the tab row for every selected tab and several light patterns, N = 2 (tab 3 not connected), count 12, cursor 4: raw index bytes, 8 rows x 640 */
    static const unsigned pat[5][3] = { { 0, 0, 0 }, { 1, 1, 1 }, { 2, 2, 2 }, { 0, 1, 2 }, { 2, 1, 0 } };
    unsigned t, p, k, i;
    char cells[AM_FB_PANEL_COLS];
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    for (t = 0; t < 4u; t++) for (p = 0; p < 5u; p++) {
        am_dm_hostview_t hv; am_dm_view_t v; am_dm_span_t sp; unsigned a;
        memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
        v.count = 12; v.pend_unit = 0xFFu;
        for (k = 0; k < 4u; k++) { v.u[k].conn = (uint8_t)(k <= 2u); v.u[k].light = (uint8_t)(k <= 2u ? pat[p][k] : 0u); }
        hv.state = AM_DM_OPEN; hv.tab = (uint8_t)t; hv.cursor = 4;
        a = am_dm_row_text(&hv, &v, AM_DM_OUT_NONE, 0u, &g_n, 0, cells, &sp);
        fresh_panel(); am_fb_panel_set_row_span(&g_p, 0, cells, a, sp.c0, sp.c1); (void)am_fb_panel_render(&g_p);
        fprintf(o, "tab %u pattern %u %u %u\n", t, pat[p][0], pat[p][1], pat[p][2]);
        /* R0575: the tab row's cells 0..43 (352 pixels of the text region); was 640 pixels of the old row (the position count, at cell 78 then and 76 now, is the composer's and no longer in the picture) */
        for (i = 0; i < AM_FB_PANEL_ROWPX; i++) { size_t j; for (j = 0; j < 44u * AM_FB_PANEL_CELL_W; j++) fputc('0' + rowpix(0)[(size_t)i * AM_FB_PANEL_W + j], o); fputc('\n', o); }
    }
}
#endif

int main(int argc, char **argv)
{
    FILE *o;
    if (argc < 2) { printf("usage: test_xd_panel <hash-file> [preview-dump]\n"); return 2; }
    o = fopen(argv[1], "w");
    if (o == NULL) { printf("cannot open %s\n", argv[1]); return 2; }
    hash_scenarios(o);
    fclose(o);
#ifndef R0572_BASE
    t_font();
    t_panel();
    if (argc > 2) { FILE *q = fopen(argv[2], "w"); if (q == NULL) return 2; dump_preview(q); fclose(q); }
    printf("test_xd_panel: %d checks, %d failures\n", checks, fails);
    printf("[%s] R0572 T-XD-FONT, T-XD-PANEL\n", fails ? "FAIL" : "PASS");
#else
    printf("test_xd_panel (base): hashes written\n");
#endif
    return fails ? 1 : 0;
}
