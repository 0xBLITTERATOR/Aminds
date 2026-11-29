/*
 * test_dm_menu.c - R0564 T-MENU (ADR-0086 Acceptance 6, D3, D7.2; spec 5.3-5.5, 6.1, 10.2, 14): the menu unit's state machine, its
 * hand-off words and the panel's text, on src/hal/rpi4/am_disk_menu.c with the real input port. The driver's side is played by calls
 * of the [driver] functions (the gesture's overtake, which needs the driver's live facts, is T-SWAP's).
 */
#include <stdlib.h>
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"
#include "am_disk_menu.h"
#include "dm_test.h"

static am_input_port_t g_port;
static am_disk_menu_t g_m;

static void key(uint8_t code) { am_kbd_event_t e; e.kind = AM_KBD_EV_MAKE; e.code = code; (void)am_disk_menu_filter_key(&g_m, &g_port, e); e.kind = AM_KBD_EV_BREAK; (void)am_disk_menu_filter_key(&g_m, &g_port, e); }
static void f12(void) { am_disk_menu_host(&g_m, &g_port, AM_PKT_HOST_MENU); }
static void step(void) { am_disk_menu_host_step(&g_m, &g_port); }
static void view(uint16_t count, uint16_t place, uint16_t current, uint8_t drive, uint8_t busy)
{
    am_dm_view_t v; v.count = count; v.place = place; v.current = current; v.drive = drive; v.busy = busy;
    am_disk_menu_drv_view(&g_m, &v);
}
static void fresh(void) { am_input_port_init(&g_port, NULL, NULL); am_disk_menu_init(&g_m); }
static void open_seen(uint16_t count, uint16_t place) { f12(); view(count, place, place, AM_DM_DRIVE_CATALOGUED, 0); step(); }
static am_dm_hostview_t poll(int take) { am_dm_hostview_t hv; am_disk_menu_drv_poll(&g_m, &hv, take); return hv; }

/* names for the composer */
static char g_names[256][80];
static const char *entry(void *ctx, unsigned i) { (void)ctx; return g_names[i]; }
static void row(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, unsigned r, char out[81], unsigned *attr)
{
    am_dm_names_t n; n.entry = entry; n.ctx = NULL; n.foreign = "Foreign_power_on.adf";
    memset(out, ' ', 80);   /* R0575 (ADR-0086 A5.4): the composer writes AM_DM_COLS (78) cells; cells 78 and 79 stay blank, asserted below */
    *attr = am_dm_row_text(hv, v, ans, &n, r, out);
    out[80] = '\0';
}
static int starts(const char *row80, const char *s) { return strncmp(row80, s, strlen(s)) == 0; }
static int blank_from(const char *row80, unsigned from) { unsigned i; for (i = from; i < 80u; i++) if (row80[i] != ' ') return 0; return 1; }

int main(void)
{
    unsigned i, attr;
    am_dm_hostview_t hv;
    char out[81];

    for (i = 0; i < 256u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);

    SECTION("open, the first view, keys ignored before it (D3.2)");
    fresh();
    f12();
    CHECK(g_m.state == AM_DM_OPEN && g_m.awaiting_view == 1u && g_m.opens == 1u, "F12 opens and awaits the first view");
    key(AM_DM_KEY_RETURN); key(AM_DM_KEY_DOWN);
    CHECK((g_m.req >> 16) == 0u && g_m.state == AM_DM_OPEN && g_m.cursor == 0u, "before the first view: Return posts nothing, Down moves nothing");
    view(10, 7, 7, AM_DM_DRIVE_CATALOGUED, 0);
    step();
    CHECK(g_m.awaiting_view == 0u && g_m.cursor == 7u, "the first view places the cursor on `place` (7)");
    f12();
    CHECK(g_m.state == AM_DM_CLOSED, "F12 closes");
    f12();
    CHECK(g_m.awaiting_view == 1u, "reopened: awaiting again (the old view is not used)");
    key(AM_DM_KEY_ESC);
    CHECK(g_m.state == AM_DM_CLOSED, "Esc closes even before the first view");
    fresh(); f12(); view(5, 9, 9, AM_DM_DRIVE_CATALOGUED, 0); step();
    CHECK(g_m.cursor == 4u, "a place past the end is clamped to count - 1");
    fresh(); f12(); view(0, 0, 0, AM_DM_DRIVE_EMPTY, 0); step();
    CHECK(g_m.cursor == 0u && g_m.awaiting_view == 0u, "an empty catalogue: cursor 0");

    SECTION("Up/Down wrap; Left/Right page at 256 entries (26 pages of 10, the last of 6)");
    fresh(); open_seen(256, 0);
    key(AM_DM_KEY_UP);   CHECK(g_m.cursor == 255u, "Up from 0 wraps to 255");
    key(AM_DM_KEY_DOWN); CHECK(g_m.cursor == 0u, "Down from 255 wraps to 0");
    key(AM_DM_KEY_DOWN); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_DOWN);
    CHECK(g_m.cursor == 5u, "five Downs: 5");
    key(AM_DM_KEY_RIGHT); CHECK(g_m.cursor == 15u, "Right: the next page, the same row (15)");
    for (i = 0; i < 24u; i++) key(AM_DM_KEY_RIGHT);
    CHECK(g_m.cursor == 255u, "to the last page (row 5 of 6): 255");
    key(AM_DM_KEY_RIGHT); CHECK(g_m.cursor == 5u, "Right from the last page wraps to page 0, row 5");
    key(AM_DM_KEY_LEFT);  CHECK(g_m.cursor == 255u, "Left from page 0 wraps to the last page, row 5 (255)");
    for (i = 0; i < 4u; i++) key(AM_DM_KEY_UP);
    CHECK(g_m.cursor == 251u, "251");
    key(AM_DM_KEY_LEFT);  CHECK(g_m.cursor == 241u, "Left: 241");
    fresh(); open_seen(256, 249);
    key(AM_DM_KEY_RIGHT); CHECK(g_m.cursor == 255u, "Right from row 9 of page 24 clamps to the last entry (255)");
    fresh(); open_seen(256, 9);
    key(AM_DM_KEY_LEFT);  CHECK(g_m.cursor == 255u, "Left from row 9 of page 0 clamps to 255");
    {   /* 26 pages: the page of 255 is 25 */
        CHECK(255u / AM_DM_PAGE == 25u && (256u + AM_DM_PAGE - 1u) / AM_DM_PAGE == 26u, "26 pages of 10");
    }

    SECTION("Return: the request, consumed once (seq against taken), with every drive-word value (SAME is the driver's)");
    {
        static const uint8_t drives[] = { AM_DM_DRIVE_CATALOGUED, AM_DM_DRIVE_FOREIGN, AM_DM_DRIVE_EMPTY };
        unsigned d;
        for (d = 0; d < 3u; d++) {
            fresh(); f12(); view(10, 3, 3, drives[d], 0); step();
            key(AM_DM_KEY_RETURN);
            CHECK(g_m.state == AM_DM_INSERTING && g_m.status == AM_DM_ST_INSERTING, "drive %u: Return on the entry in the drive still posts (no SAME in the menu)", d);
            CHECK((g_m.req >> 16) == 1u && (g_m.req & 0xFFFFu) == 4u, "the request word is (seq 1, index 3 + 1)");
            hv = poll(0);
            CHECK(hv.pending && hv.req_seq == 1u && hv.req_index_plus1 == 4u, "the driver sees it pending");
            hv = poll(1);
            CHECK(hv.pending && g_m.taken == 1u, "the take sets taken");
            hv = poll(1);
            CHECK(!hv.pending, "consumed exactly once");
        }
    }
    fresh(); f12(); view(0, 0, 0, AM_DM_DRIVE_EMPTY, 0); step();
    key(AM_DM_KEY_RETURN);
    CHECK(g_m.status == AM_DM_ST_NOCAT && (g_m.req >> 16) == 0u && g_m.state == AM_DM_OPEN, "an empty catalogue: NOCAT, nothing posted");

    SECTION("the outcome word for each row of D7.2: ARMED and SAME close (from host_step, never from the driver group); refusals reopen");
    {
        static const am_dm_outcome_t refusals[] = { AM_DM_OUT_REFUSED_PENDING, AM_DM_OUT_REFUSED_EJECT, AM_DM_OUT_REFUSED_KEPT,
                                                    AM_DM_OUT_EMPTY_LOAD, AM_DM_OUT_EMPTY_ARM, AM_DM_OUT_REFUSED_HASH };
        static const uint8_t st[] = { AM_DM_ST_REFUSED_PENDING, AM_DM_ST_REFUSED_EJECT, AM_DM_ST_REFUSED_KEPT, AM_DM_ST_EMPTY_LOAD,
                                      AM_DM_ST_EMPTY_ARM, AM_DM_ST_REFUSED_HASH };
        am_dm_outcome_t closers[2] = { AM_DM_OUT_ARMED, AM_DM_OUT_SAME };
        unsigned k;
        for (k = 0; k < 2u; k++) {
            fresh(); open_seen(10, 2); key(AM_DM_KEY_RETURN);
            hv = poll(1);
            am_disk_menu_drv_outcome(&g_m, hv.req_seq, closers[k]);
            CHECK(g_m.state == AM_DM_INSERTING, "outcome %u written: the driver group does not close the menu", k);
            step();
            CHECK(g_m.state == AM_DM_CLOSED && g_m.seen == 1u, "host_step closes on %s", k ? "SAME" : "ARMED");
        }
        for (k = 0; k < 6u; k++) {
            fresh(); open_seen(10, 2); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_RETURN);
            hv = poll(1);
            am_disk_menu_drv_outcome(&g_m, hv.req_seq, refusals[k]);
            step();
            CHECK(g_m.state == AM_DM_OPEN && g_m.status == st[k] && g_m.cursor == 3u, "refusal %u: open again, its status, the cursor on the entry asked for", k);
            key(AM_DM_KEY_RETURN);
            CHECK(g_m.state == AM_DM_INSERTING && (g_m.req >> 16) == 2u, "a second Return posts the next request (seq 2)");
        }
    }

    SECTION("inserting: every key but RESET ignored (F12 and Esc included), before and after the take");
    fresh(); open_seen(10, 0); key(AM_DM_KEY_RETURN);
    f12(); key(AM_DM_KEY_ESC); key(AM_DM_KEY_DOWN);
    CHECK(g_m.state == AM_DM_INSERTING && g_m.cursor == 0u, "before the take: F12, Esc, Down ignored");
    hv = poll(1);
    f12(); key(AM_DM_KEY_ESC);
    CHECK(g_m.state == AM_DM_INSERTING, "after the take: F12, Esc ignored");
    CHECK(am_disk_menu_reset(&g_m, &g_port) == 1 && g_m.state == AM_DM_CLOSED, "RESET closes it (returns 1: the RESET is pushed after)");
    CHECK((g_m.req >> 16) == 1u, "the request stays posted");
    am_disk_menu_drv_outcome(&g_m, hv.req_seq, AM_DM_OUT_ARMED);
    step();
    CHECK(g_m.state == AM_DM_CLOSED && g_m.seen == 1u, "its outcome is then consumed while closed");

    SECTION("C-5 (a): RESET closes an inserting menu with its request unanswered; F12 then Return posts nothing; the status reads Inserting");
    fresh(); open_seen(10, 4); key(AM_DM_KEY_RETURN);
    (void)am_disk_menu_reset(&g_m, &g_port);
    f12();
    CHECK(g_m.status == AM_DM_ST_INSERTING, "the reopened menu's status is Inserting");
    view(10, 4, 4, AM_DM_DRIVE_CATALOGUED, 0); step();
    key(AM_DM_KEY_UP); key(AM_DM_KEY_RETURN);
    CHECK((g_m.req >> 16) == 1u && (g_m.req & 0xFFFFu) == 5u && g_m.state == AM_DM_OPEN && g_m.status == AM_DM_ST_INSERTING,
          "Return posts nothing (the request is (1, 5) still), the state OPEN, the status Inserting");
    hv = poll(1); am_disk_menu_drv_outcome(&g_m, hv.req_seq, AM_DM_OUT_ARMED); step();
    CHECK(g_m.state == AM_DM_OPEN && g_m.seen == 1u, "the outcome while OPEN is consumed only (spec revision 3, 14 item 4)");
    key(AM_DM_KEY_RETURN);
    CHECK((g_m.req >> 16) == 2u && g_m.state == AM_DM_INSERTING, "answered: the next Return posts");

    SECTION("RESET while open closes (D2.7); RESET while closed does nothing but return 1");
    fresh(); open_seen(10, 0);
    CHECK(am_disk_menu_reset(&g_m, &g_port) == 1 && g_m.state == AM_DM_CLOSED, "closed");
    CHECK(am_disk_menu_reset(&g_m, &g_port) == 1 && g_m.state == AM_DM_CLOSED, "still closed");

    SECTION("the host step's closed path; reserved host codes; counters");
    fresh();
    step(); CHECK(g_m.state == AM_DM_CLOSED && g_m.seen == 0u, "closed, nothing new: nothing changes");
    am_disk_menu_host(&g_m, &g_port, 0x11u);
    CHECK(g_m.state == AM_DM_CLOSED && g_m.opens == 0u, "a code other than MENU does nothing");
    {
        am_dm_counters_t c;
        open_seen(5, 0); key(0x30u); f12();
        am_disk_menu_counters(&g_m, &c);
        CHECK(c.opens == 1u && c.withheld == 2u, "the counters read (opens %u, withheld %u)", c.opens, c.withheld);
    }

    SECTION("the panel's text (6.1; revision 3, 14 items 6-8)");
    {
        am_dm_view_t v; am_dm_hostview_t h;
        memset(&h, 0, sizeof h); memset(&v, 0, sizeof v);
        v.count = 256; v.place = 3; v.current = 3; v.drive = AM_DM_DRIVE_CATALOGUED; v.busy = 0;
        h.state = AM_DM_OPEN; h.cursor = 12; h.awaiting = 0; h.status = AM_DM_ST_NONE;
        row(&h, &v, AM_DM_OUT_NONE, 0, out, &attr);
        CHECK(starts(out, " DF0: choose a diskette") && attr == AM_DM_ATTR_TEXT, "row 0: the title, TEXT");
        /* R0575 (ADR-0086 A5.4): the count ends at cell 76 (AM_DM_COUNT_LAST), was cell 78 of 80: out + 73 / out[78] / out[79]. */
        CHECK(strncmp(out + 71, "13/256", 6) == 0 && out[76] == '6' && out[77] == ' ' && out[78] == ' ' && out[79] == ' ', "row 0: the position 13/256 right-aligned to cell 76 ('%.10s')", out + 68);
        row(&h, &v, AM_DM_OUT_NONE, 1, out, &attr);
        CHECK(starts(out, "DF0: Disk_003.adf") && blank_from(out, 17), "row 1: DF0: <name> (CATALOGUED)");
        row(&h, &v, AM_DM_OUT_NONE, 2, out, &attr); CHECK(attr == AM_DM_ATTR_RULE && blank_from(out, 0), "row 2: a separator");
        row(&h, &v, AM_DM_OUT_NONE, 13, out, &attr); CHECK(attr == AM_DM_ATTR_RULE, "row 13: a separator");
        row(&h, &v, AM_DM_OUT_NONE, 3, out, &attr);
        CHECK(out[0] == ' ' && out[1] == ' ' && starts(out + 2, "Disk_010.adf") && attr == AM_DM_ATTR_TEXT, "row 3: page 1's first entry (10) from cell 2");
        row(&h, &v, AM_DM_OUT_NONE, 5, out, &attr);
        CHECK(starts(out + 2, "Disk_012.adf") && attr == AM_DM_ATTR_BAR, "row 5: the cursor's entry, BAR");
        row(&h, &v, AM_DM_OUT_NONE, 14, out, &attr); CHECK(blank_from(out, 0), "row 14: NONE is blank");
        row(&h, &v, AM_DM_OUT_NONE, 15, out, &attr);
        CHECK(starts(out, "Up/Down move  Left/Right page  Return insert  Esc/F12 close") && blank_from(out, 59), "row 15: the help, 59 cells");
        h.cursor = 255;
        row(&h, &v, AM_DM_OUT_NONE, 8, out, &attr); CHECK(starts(out + 2, "Disk_255.adf") && attr == AM_DM_ATTR_BAR, "last page: row 8 is 255");
        row(&h, &v, AM_DM_OUT_NONE, 9, out, &attr); CHECK(blank_from(out, 0), "past the last entry: blank");
        v.busy = 1; v.current = 7;
        row(&h, &v, AM_DM_OUT_NONE, 1, out, &attr); CHECK(starts(out, "DF0: empty - Disk_007.adf is being inserted"), "busy: the incoming");
        v.busy = 0; v.drive = AM_DM_DRIVE_FOREIGN;
        row(&h, &v, AM_DM_OUT_NONE, 1, out, &attr); CHECK(starts(out, "DF0: Foreign_power_on.adf (not in the catalogue)"), "FOREIGN: the power-on name");
        v.drive = AM_DM_DRIVE_EMPTY;
        row(&h, &v, AM_DM_OUT_NONE, 1, out, &attr); CHECK(starts(out, "DF0: empty") && blank_from(out, 10), "EMPTY");
        v.count = 0; h.cursor = 0;
        row(&h, &v, AM_DM_OUT_NONE, 0, out, &attr); CHECK(strncmp(out + 74, "0/0", 3) == 0, "an empty catalogue's position: 0/0");   /* R0575 (ADR-0086 A5.4): the count ends at cell 76, was out + 76 (cell 78) */
        h.status = AM_DM_ST_NOCAT;
        row(&h, &v, AM_DM_OUT_NONE, 14, out, &attr); CHECK(starts(out, "no diskette in /aminds/disks"), "NOCAT");

        /* the status texts */
        v.count = 256; v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 3;
        h.status = AM_DM_ST_INSERTING; h.req_index_plus1 = 20;
        row(&h, &v, AM_DM_OUT_NONE, 14, out, &attr); CHECK(starts(out, "Inserting Disk_019.adf"), "Inserting <the requested entry>");
        {
            static const struct { am_dm_outcome_t o; const char *t; } T[] = {
                { AM_DM_OUT_REFUSED_PENDING, "DF0: empty - Disk_003.adf is being inserted" }, { AM_DM_OUT_REFUSED_EJECT, "eject refused: Disk_003.adf stays in" },
                { AM_DM_OUT_REFUSED_KEPT, "kept: not saved to the card" }, { AM_DM_OUT_EMPTY_LOAD, "load failed: DF0 is empty" },
                { AM_DM_OUT_EMPTY_ARM, "swap refused: DF0 is empty" }, { AM_DM_OUT_REFUSED_HASH, "this image keeps its diskette" } };
            unsigned k;
            for (k = 0; k < 6u; k++) { row(&h, &v, T[k].o, 14, out, &attr); CHECK(starts(out, T[k].t), "answered %u: '%s'", k, T[k].t); }
        }
        SECTION("C-1: an answered request never draws Inserting (SAME, REFUSED_PENDING, REFUSED_HASH at first sight; ARMED)");
        {
            static const am_dm_outcome_t A[] = { AM_DM_OUT_SAME, AM_DM_OUT_REFUSED_PENDING, AM_DM_OUT_REFUSED_HASH, AM_DM_OUT_ARMED };
            unsigned k;
            for (k = 0; k < 4u; k++) { row(&h, &v, A[k], 14, out, &attr); CHECK(!starts(out, "Inserting"), "answered %u: not Inserting", k); }
            row(&h, &v, AM_DM_OUT_SAME, 14, out, &attr); CHECK(blank_from(out, 0), "SAME: blank");
            row(&h, &v, AM_DM_OUT_ARMED, 14, out, &attr); CHECK(blank_from(out, 0), "ARMED: blank");
        }
        SECTION("N-8: the first render after an open draws view.place, not the stale cursor");
        h.status = AM_DM_ST_NONE; h.awaiting = 1; h.cursor = 200; v.place = 3;
        row(&h, &v, AM_DM_OUT_NONE, 0, out, &attr); CHECK(strncmp(out + 72, "4/256", 5) == 0, "the title shows 4/256 (place 3)");   /* R0575: was out + 74 (cell 78 of 80) */
        row(&h, &v, AM_DM_OUT_NONE, 6, out, &attr); CHECK(attr == AM_DM_ATTR_BAR && starts(out + 2, "Disk_003.adf"), "the bar on entry 3");
        SECTION("a name too wide for its row is cut, its last shown cell the substitute (6.1)");
        h.awaiting = 0;
        memset(g_names[7], 'N', 63); g_names[7][63] = '\0';
        memset(g_names[8], 'M', 78); g_names[8][78] = '\0';   /* R0569 (ADR-0086 A2.3): a list row held 78 characters whole; R0575 (A5.4): it holds 76, so this one is cut */
        memset(g_names[9], 'K', 76); g_names[9][76] = '\0';
        v.busy = 1; v.current = 7;
        row(&h, &v, AM_DM_OUT_NONE, 1, out, &attr);
        /* R0575 (ADR-0086 A5.4): 13 + 46 + the cut mark + 18 = 78 cells; was out[61] the substitute, " is being inserted" at out + 62, out[79] == 'd' (80 cells) */
        CHECK(starts(out, "DF0: empty - NNN") && (unsigned char)out[59] == AM_DM_CELL_CUT && starts(out + 60, " is being inserted") && out[77] == 'd' && out[78] == ' ' && out[79] == ' ',
              "the drive row: 13 + 46 + the cut mark + 18 = 78 cells");
        h.cursor = 7; v.busy = 0;
        row(&h, &v, AM_DM_OUT_NONE, 10, out, &attr);
        CHECK(out[2] == 'N' && out[64] == 'N' && out[65] == ' ', "a list row holds a 63-character name whole (2 + 63 <= 78)");
        h.cursor = 8;
        row(&h, &v, AM_DM_OUT_NONE, 11, out, &attr);
        /* R0575 (ADR-0086 A5.4): a 78-character name is now cut: its first 75 bytes in cells 2..76 and the substitute in cell 77. Was: out[2] == 'M' && out[79] == 'M' (whole, 2 + 78 <= 80). */
        CHECK(out[2] == 'M' && out[76] == 'M' && (unsigned char)out[77] == AM_DM_CELL_CUT && out[78] == ' ' && out[79] == ' ', "a list row cuts a 78-character name: 75 bytes in cells 2..76, the substitute in cell 77 (2 + 78 > 78)");
        h.cursor = 9;
        row(&h, &v, AM_DM_OUT_NONE, 12, out, &attr);
        CHECK(out[2] == 'K' && out[77] == 'K' && out[78] == ' ' && out[79] == ' ', "a list row holds a 76-character name whole (2 + 76 <= 78)");
    }
    return dm_done("T-MENU");
}
