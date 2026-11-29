/*
 * test_dm_longname_look.c - R0569 T-LN-LOOK (ADR-0086 Amendment A2.3, Acceptance H3; specs/long_names.txt 5.2): the list row's text.
 *
 * R0575 (ADR-0086 A5.4; spec menu_frame.txt 12.3, 13.0): the composer is now 78 cells (AM_DM_COLS). THE IDENTITY BELOW IS THE RELATION OF fr_rel.h (cells 0..77 equal; the count two cells left;
 * names of 77..80 cells cut), not cell-for-cell equality over 80 cells; the amended assertions keep their old text in a comment. The pinned reference still composes at 80 cells (its own header is
 * pinned beside it, spec 13.1).
 *
 * THE REFERENCE is R0564's text code verbatim (ref/am_disk_menu_r0564.c, via ref_dm_wrap.c, symbols renamed r0564_*), pinned by
 * sha256. The new composer (src/hal/rpi4/am_disk_menu.c) is compared with it cell for cell:
 *   b. IDENTITY, exhaustive: every name length 0..78, every row 0..15, the cursor, the page, the status, the answered outcome, the
 *      drive word, busy, current and the request index over their cases: all 80 cells and the attribute byte are equal.
 *   c. THE CUT: every length 79..255, every list row: cells 0-1 blank, cells 2-78 the first 77 bytes, cell 79 AM_DM_CELL_CUT, the
 *      attribute unchanged; against the reference only cell 79 differs.
 *   d. THE EDGE: 78 whole, 79 first cut.
 *   e. HIS CARD: the 31 names (data/card_31.inc) through the real catalogue, sorted; every page, the cursor on every entry, all 16 rows
 *      equal the reference's (no list row is cut on his card), and the research record's rows as literals.
 *   f. THE OTHER ROWS: for every length 0..255, rows 0, 1, 2, 13, 14, 15 equal the reference's.
 * What a pass does not mean: nothing here runs on the board; the glyph for 0x7F is R0564's T-PANEL's, unchanged.
 */
#define DM_WITH_SHA256
#include "am_disk_select.h"
#include "am_disk_menu.h"
#include "dm_test.h"
#include "../../../R0575_Menu_Frame/tests/host/fr_rel.h"   /* R0575 (ADR-0086 A5.4, spec 12.3): the relation of the 78-cell composer to the pinned 80-cell one */

#ifndef R0569_TESTS_DIR
#error "R0569_TESTS_DIR must name releases/R0569_Disk_Menu_Long_Names/tests/host"
#endif
/* sha256 of ref/am_disk_menu_r0564.c: src/hal/rpi4/am_disk_menu.c at the base of R0569 */
#define REF_SHA256 "03a4b9ea4891d79a52c6a11183960274aae9c1ffbb1f5d14e8a121ffbabe4110"

unsigned r0564_am_dm_row_text(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t answered,
                              const am_dm_names_t *n, unsigned row, char out[80]);

#define NMAX 32
#define LMAX 256
static char g_names[NMAX][LMAX + 1];
static char g_foreign[LMAX + 1];
static const char *entry(void *ctx, unsigned i) { (void)ctx; return g_names[i % NMAX]; }

/* a name of length L whose bytes are distinct by position and by index (so a misplaced cell shows); no 0x7F, no NUL, a few CP437 bytes */
static void make_name(char *d, unsigned idx, unsigned L)
{
    unsigned k;
    for (k = 0; k < L; k++) {
        unsigned c = 0x21u + ((k * 5u + idx * 11u + L) % 90u);       /* 0x21 .. 0x7A */
        if ((k % 13u) == 12u) c = 0xC4u + (idx & 3u);               /* a byte >= 0x80 */
        d[k] = (char)c;
    }
    d[L] = '\0';
}
static void fill_names(unsigned L)
{
    unsigned i;
    for (i = 0; i < NMAX; i++) make_name(g_names[i], i, L);
    make_name(g_foreign, 31u, L);
}

static unsigned new_row(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, unsigned r, char out[80])
{
    am_dm_names_t n; n.entry = entry; n.ctx = NULL; n.foreign = g_foreign;
    return am_dm_row_text(hv, v, ans, &n, r, out);
}
static unsigned ref_row(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, unsigned r, char out[80])
{
    am_dm_names_t n; n.entry = entry; n.ctx = NULL; n.foreign = g_foreign;
    return r0564_am_dm_row_text(hv, v, ans, &n, r, out);
}

static unsigned long g_compared, g_diff;
static int same_row(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, unsigned r)
{
    char a[80], b[80];
    unsigned xa, xb;
    memset(a, 0x55, sizeof a); memset(b, 0x55, sizeof b);
    xa = new_row(hv, v, ans, r, a);
    xb = ref_row(hv, v, ans, r, b);
    g_compared++;
    /* R0575: was `memcmp(a, b, 80) != 0` (all 80 cells equal); now the relation of spec 12.3, with cells 78 and 79 of the new row untouched (the 0x55 canary) */
    if (xa != xb || !fr_rel(a, b, r, 0x55)) { g_diff++; return 0; }
    return 1;
}

static int is_blank(const char *p, unsigned n) { unsigned i; for (i = 0; i < n; i++) if (p[i] != ' ') return 0; return 1; }

int main(void)
{
    unsigned L, r, i, bad;

    SECTION("a. the pinned reference: R0564's text code, by hash");
    CHECK(dm_file_sha256_is(R0569_TESTS_DIR "/ref/am_disk_menu_r0564.c", REF_SHA256), "ref/am_disk_menu_r0564.c is the pinned copy of R0564's composer");
    /* R0575 (ADR-0086 A5.4, spec 13.1): the pinned composer must find ITS header (c04efd0b's am_disk_menu.h, AM_DM_COLS 80) beside it, not the live one (78) */
    CHECK(dm_file_sha256_is(R0569_TESTS_DIR "/ref/am_disk_menu.h", "02b58d4b2c343a97336fe86b9cdf0138e1c8051724a1efbf04bcf5e260f5f9c3"), "ref/am_disk_menu.h is the pinned header of R0564's composer (AM_DM_COLS 80)");

    SECTION("b. IDENTITY: every name of 0..78 characters, every row, every state, equal to R0564's");
    {
        static const unsigned counts[] = { 0u, 1u, 10u, 11u, 25u };
        unsigned ci, hc, st, dr, bu, cu, rq;
        bad = 0;
        for (L = 0; L <= 78u; L++) {
            fill_names(L);
            for (ci = 0; ci < sizeof counts / sizeof counts[0]; ci++) {
                unsigned count = counts[ci];
                for (hc = 0; hc < 4u; hc++) {
                    am_dm_hostview_t hv; am_dm_view_t v;
                    memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
                    v.count = (uint16_t)count;
                    hv.state = AM_DM_OPEN;
                    switch (hc) {
                    case 0: hv.awaiting = 0; hv.cursor = 0; break;
                    case 1: hv.awaiting = 0; hv.cursor = (uint16_t)(count / 2u); break;
                    case 2: hv.awaiting = 0; hv.cursor = (uint16_t)(count ? count - 1u : 0u); break;
                    default: hv.awaiting = 1; hv.cursor = 200; v.place = (uint16_t)(count / 2u + 3u); break;
                    }
                    for (st = 0; st < 18u; st++) {
                        am_dm_outcome_t ans = AM_DM_OUT_NONE;
                        if (st < 10u) hv.status = (uint8_t)st; else { hv.status = 0; ans = (am_dm_outcome_t)(st - 9u); }   /* statuses 0..9; outcomes 1..8 */
                        for (dr = 0; dr < 3u; dr++) for (bu = 0; bu < 2u; bu++) for (cu = 0; cu < 3u; cu++) for (rq = 0; rq < 3u; rq++) {
                            v.drive = (uint8_t)dr; v.busy = (uint8_t)bu;
                            v.current = (uint16_t)(cu == 0u ? 0u : (cu == 1u ? count / 2u : (count ? count - 1u : 0u)));
                            hv.req_index_plus1 = (uint16_t)(rq == 0u ? 0u : (rq == 1u ? 1u : (count ? count : 1u)));
                            for (r = 0; r < 16u; r++) if (!same_row(&hv, &v, ans, r)) bad++;
                        }
                    }
                }
            }
        }
        CHECK(bad == 0u, "every row of every state, names of 0..78 characters, equals R0564's (%lu rows compared, %u differ)", g_compared, bad);
        CHECK(g_compared > 24000000ul, "the sweep is the exhaustive one (%lu rows), not a stub", g_compared);
    }

    SECTION("c. THE CUT: names of 79..255 characters, every list row");
    {
        unsigned count, cu, row_bad = 0, blank_bad = 0, mark_bad = 0, body_bad = 0, attr_bad = 0, ref_bad = 0, nrows = 0;
        for (L = 79; L <= 255u; L++) {
            fill_names(L);
            for (count = 1; count <= 25u; count += 12u) {
                for (cu = 0; cu < count; cu += (count > 1u ? (count - 1u) / 2u : 1u)) {
                    am_dm_hostview_t hv; am_dm_view_t v;
                    memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
                    v.count = (uint16_t)count; hv.cursor = (uint16_t)cu; hv.state = AM_DM_OPEN;
                    v.drive = AM_DM_DRIVE_CATALOGUED;
                    for (r = 3; r <= 12u; r++) {
                        unsigned idx = (cu / AM_DM_PAGE) * AM_DM_PAGE + (r - 3u);
                        char a[80], b[80];
                        unsigned xa, xb;
                        memset(a, 0x55, sizeof a);   /* R0575: the canary of cells 78 and 79 */
                        xa = new_row(&hv, &v, AM_DM_OUT_NONE, r, a); xb = ref_row(&hv, &v, AM_DM_OUT_NONE, r, b);
                        if (idx >= count) { if (!is_blank(a, 78) || a[78] != 0x55 || !fr_rel(a, b, r, 0x55)) row_bad++; continue; }   /* R0575: was is_blank(a, 80) && memcmp(a, b, 80) */
                        nrows++;
                        if (!is_blank(a, 2)) blank_bad++;
                        if (memcmp(a + 2, g_names[idx], 75) != 0) body_bad++;                     /* R0575: was 77 bytes in cells 2-78 */
                        if ((unsigned char)a[77] != AM_DM_CELL_CUT) mark_bad++;                    /* was cell 79 */
                        if (xa != ((idx == cu) ? AM_DM_ATTR_BAR : AM_DM_ATTR_TEXT) || xa != xb) attr_bad++;
                        /* R0575: was `memcmp(a, b, 79) != 0 || b[79] != g_names[idx][77]` (cells 0-78 equal, only cell 79 differs); the pinned reference still cuts at cell 79, the new row at cell 77 (spec 12.3 (iv)) */
                        if (!fr_rel(a, b, r, 0x55) || (unsigned char)b[79] != (unsigned char)g_names[idx][77]) ref_bad++;
                    }
                }
            }
        }
        CHECK(nrows > 1000u, "enough cut rows were examined (%u)", nrows);
        CHECK(blank_bad == 0u, "cells 0-1 are the blank cursor margin (%u bad)", blank_bad);
        CHECK(body_bad == 0u, "cells 2-76 are the name's first 75 bytes (%u bad)", body_bad);
        CHECK(mark_bad == 0u, "cell 77 is AM_DM_CELL_CUT (%u bad)", mark_bad);
        CHECK(attr_bad == 0u, "the attribute is the bar on the cursor row and text elsewhere, as R0564's (%u bad)", attr_bad);
        CHECK(ref_bad == 0u, "against R0564's row: the relation of spec 12.3 (iv): the two name cells before the substitute removed (%u bad)", ref_bad);
        CHECK(row_bad == 0u, "a list row past the last entry is blank and equal to R0564's (%u bad)", row_bad);
    }

    SECTION("d. THE EDGE: 76 characters whole, 77 cut (R0575; was 78 whole, 79 cut)");
    {
        am_dm_hostview_t hv; am_dm_view_t v; char a[80];
        memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
        v.count = 3; hv.state = AM_DM_OPEN;
        memset(a, 0x55, sizeof a);
        fill_names(76); (void)new_row(&hv, &v, AM_DM_OUT_NONE, 3, a);
        CHECK(memcmp(a + 2, g_names[0], 76) == 0 && a[78] == 0x55 && a[79] == 0x55, "76 characters: cells 2..77 hold the whole name, no mark");   /* was 78 characters, cells 2..79 */
        fill_names(77); (void)new_row(&hv, &v, AM_DM_OUT_NONE, 3, a);
        CHECK(memcmp(a + 2, g_names[0], 75) == 0 && (unsigned char)a[77] == AM_DM_CELL_CUT, "77 characters: the first 75 bytes, then the mark in cell 77");   /* was 79: 77 bytes, cell 79 */
        fill_names(255); (void)new_row(&hv, &v, AM_DM_OUT_NONE, 4, a);
        CHECK(memcmp(a + 2, g_names[1], 75) == 0 && (unsigned char)a[77] == AM_DM_CELL_CUT && g_names[1][254] != '\0' && g_names[1][255] == '\0', "255 characters: cut the same way, the name itself kept whole");
    }

    SECTION("e. HIS CARD: the 31 names through the real catalogue; every page, every cursor, equal to R0564's; the record's rows");
    {
        static const char *const card[] = {
#include "data/card_31.inc"
        };
        static am_disk_select_t sel;
        unsigned n = sizeof card / sizeof card[0], cur, count, cur_idx = 0, nbad = 0;
        am_dm_hostview_t hv; am_dm_view_t v; char a[80];
        const char *wb = "Wb13_1.adf";

        am_disk_select_init(&sel);
        for (i = 0; i < n; i++) (void)am_disk_select_add(&sel, card[i]);
        am_disk_select_sort(&sel);
        count = sel.count;
        CHECK(n == 31u && count == 31u, "his card's 31 names are all in the catalogue (%u)", count);
        for (i = 0; i < count; i++) { snprintf(g_names[i % NMAX], sizeof g_names[0], "%s", sel.name[i]); if (strcmp(sel.name[i], wb) == 0) cur_idx = i; }
        /* the entry callback cycles modulo NMAX = 32 > 31: no aliasing */
        snprintf(g_foreign, sizeof g_foreign, "%s", "Foreign.adf");
        memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
        v.count = (uint16_t)count; v.current = (uint16_t)cur_idx; v.drive = AM_DM_DRIVE_CATALOGUED; hv.state = AM_DM_OPEN;
        for (cur = 0; cur < count; cur++) {
            hv.cursor = (uint16_t)cur;
            for (r = 0; r < 16u; r++) if (!same_row(&hv, &v, AM_DM_OUT_NONE, r)) nbad++;
            hv.status = AM_DM_ST_INSERTING; hv.req_index_plus1 = (uint16_t)(cur + 1u);
            for (r = 0; r < 16u; r++) if (!same_row(&hv, &v, AM_DM_OUT_NONE, r)) nbad++;
            hv.status = 0; hv.req_index_plus1 = 0;
        }
        CHECK(nbad == 0u, "every row of the four pages, the cursor on every entry, plain and Inserting: equal to R0564's (%u differ)", nbad);

        /* the record's rows (research record section 4): page 1, Workbench 1.3 in the drive, the cursor on entry 1 after Return */
        hv.cursor = 0; hv.status = AM_DM_ST_INSERTING; hv.req_index_plus1 = 1; v.busy = 0;
        (void)new_row(&hv, &v, AM_DM_OUT_NONE, 1, a);
        CHECK(memcmp(a, "DF0: Wb13_1.adf", 15) == 0 && is_blank(a + 15, 63), "the drive row: DF0: Wb13_1.adf");   /* was is_blank(a + 15, 65): 80 cells */
        (void)new_row(&hv, &v, AM_DM_OUT_NONE, 3, a);
        CHECK(memcmp(a, "  Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf", 73) == 0 && is_blank(a + 73, 5),   /* was is_blank(a + 73, 7) */
              "row 3: entry 1, Altered Beast Disk 1, 71 characters, whole (73 cells)");
        (void)new_row(&hv, &v, AM_DM_OUT_NONE, 4, a);
        CHECK(memcmp(a, "  Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf", 73) == 0, "row 4: entry 2, Altered Beast Disk 2, whole");
        (void)new_row(&hv, &v, AM_DM_OUT_NONE, 14, a);
        /* R0575: 10 + 71 = 81 > 78: the name is cut after 67 bytes, the substitute in cell 77. Was: first 79 bytes "...(Disk 1 of 2).a" and a[79] the mark (80 cells). */
        CHECK(memcmp(a, "Inserting Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2)", 77) == 0 && (unsigned char)a[77] == AM_DM_CELL_CUT,
              "the status row: Inserting + the name less its last four bytes, then the mark in cell 77");
        v.busy = 1; v.current = 0;
        (void)new_row(&hv, &v, AM_DM_OUT_NONE, 1, a);
        /* R0575: 13 + 46 + the mark + 18 = 78 cells. Was: 61 bytes ending "[t +1 Av", the mark at cell 61, " is being inserted" from cell 62 (80 cells). */
        CHECK(memcmp(a, "DF0: empty - Altered Beast (1989)(Activision)[cr QTX][t +1 ", 59) == 0 && (unsigned char)a[59] == AM_DM_CELL_CUT && memcmp(a + 60, " is being inserted", 18) == 0,
              "the busy drive row for Altered Beast: 13 + 46 + the mark + 18 = 78 cells (R-DM-CUTSAME's row)");
        v.busy = 0;
        {   /* Samurai: entry 23 (index 22), page 3 (0-based 2), row 5 */
            unsigned sam = 0;
            for (i = 0; i < count; i++) if (strncmp(g_names[i], "Samurai", 7) == 0) sam = i;
            CHECK(sam == 22u, "Samurai is entry 23 (index %u)", sam);
            hv.cursor = (uint16_t)sam; hv.status = AM_DM_ST_NONE; v.current = (uint16_t)sam;
            (void)new_row(&hv, &v, AM_DM_OUT_NONE, 3 + (sam % AM_DM_PAGE), a);
            CHECK(memcmp(a + 2, "Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf", 64) == 0 && a[66] == ' ', "Samurai's list row: 64 characters, whole");
            (void)new_row(&hv, &v, AM_DM_OUT_NONE, 1, a);
            CHECK(memcmp(a, "DF0: Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf", 69) == 0 && is_blank(a + 69, 9), "the drive row: whole (5 + 64 = 69)");   /* was is_blank(a + 69, 11) */
        }
    }

    SECTION("f. THE OTHER ROWS are unchanged for every length 0..255");
    {
        unsigned bad2 = 0, st, rr;
        static const unsigned rows[] = { 0u, 1u, 2u, 13u, 14u, 15u };
        for (L = 0; L <= 255u; L++) {
            am_dm_hostview_t hv; am_dm_view_t v;
            fill_names(L);
            memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
            v.count = 12; v.current = 5; hv.state = AM_DM_OPEN; hv.cursor = 5; hv.req_index_plus1 = 6;
            for (st = 0; st < 3u * 2u * 10u; st++) {
                v.drive = (uint8_t)(st % 3u); v.busy = (uint8_t)((st / 3u) % 2u); hv.status = (uint8_t)(st / 6u);
                for (rr = 0; rr < sizeof rows / sizeof rows[0]; rr++) if (!same_row(&hv, &v, AM_DM_OUT_NONE, rows[rr])) bad2++;
            }
        }
        CHECK(bad2 == 0u, "the title, drive, rule, status and help rows equal R0564's for names of 0..255 characters (%u differ)", bad2);
    }
    return dm_done("T-LN-LOOK");
}
