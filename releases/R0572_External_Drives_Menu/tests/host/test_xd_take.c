/*
 * test_xd_take.c - R0572 T-XD-TAKE (ADR-0086 Amendment A3.7, ADR-0092 D7; specs/external_drives_menu.txt 14.4, 5) and T-XD-LIGHT (d) (14.5): THE BOARD'S OWN
 * menu driver text, extracted from main.c at build time (extract_xd_menu.sh = R0571's set plus ks_dm_take, ks_dm_same, ks_menu_step and the new XD helpers),
 * over the real machine (aminds_machine_xd), the real units, the real menu unit and a fake card. R0571's harness (test_xd_driver.c: the card, the boot,
 * the field) is REUSED BY INCLUSION with its main renamed; this file adds the menu on top. Written BEFORE the code (it fails on B's text).
 * Built twice: the F view and (-DAMINDS_BOARD_HASH) the hash image's view, which only checks that every unit's request is refused with its print.
 */
#include "xd_menu_prologue.h"
#define main r0571_driver_main
#include "../../../R0571_External_Drives_Board/tests/host/test_xd_driver.c"
#undef main

#ifdef AMINDS_BOARD_HASH
static void ks_xd_tag(const char *tag, uint8_t unit) { uart0_puts(tag); if (unit >= 1u) { uart0_puts("df"); put_dec((uint64_t)unit); uart0_puts(" "); } }
#endif
static am_dm_outcome_t g_out_o;
static unsigned g_out_aux;
static void hstep(void) { am_disk_menu_host_step(&g_menu, &g_port); }
static void mkey(uint8_t code)
{
    am_kbd_event_t e;
    e.kind = AM_KBD_EV_MAKE; e.code = code; (void)am_disk_menu_filter_key(&g_menu, &g_port, e);
    e.kind = AM_KBD_EV_BREAK; (void)am_disk_menu_filter_key(&g_menu, &g_port, e);
}
static void hfield(void) { hstep(); field(); }
static void xboot(const am_machine_profile_t *p, const char *poweron, unsigned n, const char *d1, const char *d2, const char *d3)
{
    memset(g_xd_drive, 0, sizeof g_xd_drive); memset(g_xd_idx, 0, sizeof g_xd_idx);
    boot(p, poweron, n, d1, d2, d3, 0);
    am_input_port_init(&g_port, NULL, NULL); am_disk_menu_init(&g_menu);
    g_dm_first_field = 0u; g_dm_fields = 0u; g_dm_take_late = 0u; g_dm_aux = 0u; g_published = 0; g_renders = 0u; g_light_calls = 0u;
    memset(&g_panel, 0, sizeof g_panel);
}
static void menu_open(void)
{
    if (g_menu.state != AM_DM_CLOSED) return;   /* already open (a refusal leaves it open) */
    am_disk_menu_host(&g_menu, &g_port, AM_PKT_HOST_MENU);
    hfield(); hfield();
}
/* select a tab and put the cursor on an entry, then Return, then fields until the request is answered; returns the outcome */
static am_dm_outcome_t request(unsigned tab, unsigned entry_idx)
{
    unsigned i;
    mkey((uint8_t)(AM_DM_KEY_F1 + tab));
    g_menu.cursor = (uint16_t)entry_idx;
    g_published = 0;
    mkey(AM_DM_KEY_RETURN);
    g_out_o = AM_DM_OUT_NONE; g_out_aux = 0u;
    for (i = 0; i < 9u; i++) {
        hfield();
        if (i >= 1u) g_published = 1;
        g_out_o = am_disk_menu_drv_answered(&g_menu, (uint16_t)(g_menu.req >> 16), &g_out_aux);
        if (g_out_o != AM_DM_OUT_NONE) { hstep(); break; }
    }
    return g_out_o;
}
static unsigned light_of(unsigned u) { return g_menu.view.u[u].light; }

static void t_take(void)
{
    const am_machine_profile_t *P1 = &am_machine_profile_a500_pal_df1, *P2 = &am_machine_profile_a500_pal_df1_df2;
    uint32_t cur;
    unsigned ev0, id0, ins0, ins1;

    SECTION("W: the per-unit words: DF1-DF3's drive words and indexes follow the power-on (4.2)");
    dir_default();
    xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
    TCK(g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 2u, "DF1 C.ADF: CATALOGUED, index 2 (the catalogue is A B C D E)");
    xboot(P1, "A.ADF", 1u, "Q.ADF", NULL, NULL);
    TCK(g_xd_drive[1] == AM_DM_DRIVE_EMPTY, "DF1 not in the catalogue: EMPTY");
    dir_default();
    xboot(P2, "A.ADF", 2u, "B.ADF", "B.ADF", NULL);
    TCK(g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 1u && g_xd_drive[2] == AM_DM_DRIVE_EMPTY, "DF2 named with DF1's image: EMPTY; DF1 CATALOGUED 1");

    SECTION("SAME per unit: nothing swapped, the menu closes; no card stop");
    dir_default();
    xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
    menu_open();
    id0 = g_n_identify; ev0 = g_n_eject[1];
    TCK(request(1u, 2u) == AM_DM_OUT_SAME && g_menu.state == AM_DM_CLOSED && g_n_eject[1] == ev0 && g_n_identify == id0, "DF1: C.ADF again is SAME, closed, no eject, no identify");
    menu_open();
    TCK(request(0u, 0u) == AM_DM_OUT_SAME && g_menu.state == AM_DM_CLOSED, "DF0: A.ADF again is SAME");
    menu_open();
    TCK(g_menu.tab == 0u, "the menu opens on DF0 every time");

    SECTION("an interval of ANY drive: REFUSED_PENDING with aux = the pending unit; SAME is not decided while it runs; the requesting drive as it was");
    dir_default();
    xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
    cur = g_sel.current;
    (void)ks_disk_swap(&g_machine, 1u, "D.ADF");               /* DF1's countdown runs (the words are the menu's: set as the menu's take would) */
    ks_dm_apply_unit(1u, 3u, AM_DM_OUT_ARMED);
    menu_open();
    out_clear();
    TCK(request(0u, 1u) == AM_DM_OUT_REFUSED_PENDING && g_out_aux == 1u && g_menu.state == AM_DM_OPEN, "DF0 asks B.ADF during DF1's interval: PENDING, aux 1, menu open");
    TCK(df_holds(0, 0) && g_n_eject[0] == 0u && g_sel.current == cur && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "DF0 untouched, current back on prev");
    TCK(g_panel.cell[14][0] == 'D' && memcmp(g_panel.cell[14], "DF1: empty - D.ADF is being inserted", 36) == 0, "the status row: DF1: empty - D.ADF is being inserted ('%.40s')", g_panel.cell[14]);
    TCK(request(0u, 0u) == AM_DM_OUT_REFUSED_PENDING, "DF0's own entry during DF1's interval: PENDING, not SAME");
    fields(100u);
    menu_open();
    (void)ks_disk_swap(&g_machine, 0u, "B.ADF");               /* DF0's countdown runs */
    TCK(df_holds(1, 3) && g_xd_idx[1] == 3u, "DF1 holds D.ADF (index 3) after its own swap");
    TCK(request(1u, 3u) == AM_DM_OUT_REFUSED_PENDING && g_out_aux == 0u, "DF1 asks its own D.ADF during DF0's interval: PENDING (not SAME), aux 0");
    fields(100u);

    SECTION("the first-sight index refusal: no card read, no eject, aux = the holder");
    dir_default();
    xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
    menu_open();
    cur = g_sel.current; id0 = g_n_identify; out_clear();
    TCK(request(0u, 2u) == AM_DM_OUT_REFUSED_INDRIVE && g_out_aux == 1u, "DF0 asks C.ADF held by DF1: REFUSED_INDRIVE aux 1");
    TCK(g_n_identify == id0 && g_n_eject[0] == 0u && g_n_eject[1] == 0u && g_sel.current == cur && g_menu.state == AM_DM_OPEN, "no card stop, no eject, current unchanged, the menu stays open");
    TCK(strstr(g_out, "[R0572] df0 disk change NOT taken: C.ADF is in DF1\n") != NULL, "the line: [R0572] df0 disk change NOT taken: C.ADF is in DF1 (got '%s')", g_out);
    out_clear();
    TCK(request(1u, 0u) == AM_DM_OUT_REFUSED_INDRIVE && g_out_aux == 0u && g_n_identify == id0 && df_holds(1, 2), "DF1 asks A.ADF held by DF0: REFUSED_INDRIVE aux 0, DF1 as it was");
    TCK(strstr(g_out, "[R0572] df1 disk change NOT taken: A.ADF is in DF0\n") != NULL, "the line: [R0572] df1 ... A.ADF is in DF0 (got '%s')", g_out);
    TCK(g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 2u, "DF1's word and index as they were");

    SECTION("the identity refusal at the take: two names of one file, DF0's FOREIGN power-on name");
    g_ndir = 0; g_dir[g_ndir++] = "AA.ADF"; g_dir[g_ndir++] = "AB.ADF"; g_dir[g_ndir++] = "C.ADF"; g_dir[g_ndir++] = "D.ADF";
    xboot(P1, "AA.ADF", 1u, "C.ADF", NULL, NULL);
    menu_open(); id0 = g_n_identify; out_clear();
    TCK(request(1u, 1u) == AM_DM_OUT_REFUSED_INDRIVE && g_out_aux == 0u && g_n_identify == id0 + 1u, "DF1 asks AB.ADF, the same file as DF0's AA.ADF: REFUSED_INDRIVE aux 0 after ONE identify");
    TCK(g_n_eject[1] == 0u && df_holds(1, 2) && strstr(g_out, "[R0572] df1 disk change NOT taken: AB.ADF is in DF0\n") != NULL, "no eject, DF1 as it was, the line (got '%s')", g_out);
    g_ndir = 0; g_dir[g_ndir++] = "AA.ADF"; g_dir[g_ndir++] = "C.ADF"; g_dir[g_ndir++] = "D.ADF";
    xboot(P1, "AB.ADF", 1u, "C.ADF", NULL, NULL);               /* DF0's power-on name has no entry: FOREIGN */
    TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN, "DF0 FOREIGN (AB.ADF is not an entry)");
    menu_open(); id0 = g_n_identify;
    TCK(request(1u, 0u) == AM_DM_OUT_REFUSED_INDRIVE && g_out_aux == 0u && g_n_identify == id0 + 1u && g_n_eject[1] == 0u, "DF1 asks AA.ADF, the file FOREIGN DF0 holds: REFUSED_INDRIVE aux 0 (found by the identity, not the index)");

    SECTION("REFUSED_IDENT on a failing identify; every refusal precedes the eject");
    dir_default();
    xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
    menu_open(); card.ident_fail = 1; out_clear();
    TCK(request(1u, 3u) == AM_DM_OUT_REFUSED_IDENT && g_n_eject[1] == 0u && df_holds(1, 2) && g_menu.state == AM_DM_OPEN, "identify fails: REFUSED_IDENT, DF1 as it was, the menu open");
    TCK(strstr(g_out, "[R0572] df1 disk change NOT taken: D.ADF - cannot identify\n") != NULL, "the line (got '%s')", g_out);
    cur = g_sel.current;
    TCK(request(0u, 3u) == AM_DM_OUT_REFUSED_IDENT && g_sel.current == cur && df_holds(0, 0), "DF0 asks D.ADF, identify fails: IDENT, current unchanged, DF0 as it was");
    card.ident_fail = 0;

    SECTION("a request for DF1 never writes `current` or g_df0_drive: the arm, the insert, every refusal; the words follow");
    dir_default();
    xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
    menu_open(); cur = g_sel.current;
    ins0 = g_n_insert[0]; ins1 = g_n_insert[1];
    TCK(request(1u, 3u) == AM_DM_OUT_ARMED && g_menu.state == AM_DM_CLOSED, "DF1 asks D.ADF: ARMED, the menu closes");
    TCK(df_empty(1) && g_swap_unit == 1u && g_sel.current == cur && g_df0_drive == AM_DM_DRIVE_CATALOGUED && df_holds(0, 0), "DF1 ejected and armed; DF0, current, the drive word untouched");
    TCK(g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 3u, "DF1's word: CATALOGUED, the requested index 3");
    fields(99u);
    TCK(df_empty(1), "the interval runs: DF1 still empty at +99");
    field();
    TCK(df_holds(1, 3) && df_holds(0, 0) && g_n_insert[1] == ins1 + 1u && g_n_insert[0] == ins0, "the insert at +100 goes into DF1 only");
    TCK(g_sel.current == cur && g_df0_drive == AM_DM_DRIVE_CATALOGUED && g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 3u, "the insert wrote neither current nor g_df0_drive; DF1's word stands");
    /* EMPTY_LOAD: the next load fails */
    menu_open(); card.load_fail_at = (int)card.nloads + 1;
    TCK(request(1u, 1u) == AM_DM_OUT_EMPTY_LOAD && g_xd_drive[1] == AM_DM_DRIVE_EMPTY && g_sel.current == cur && g_df0_drive == AM_DM_DRIVE_CATALOGUED && g_menu.state == AM_DM_OPEN,
        "a failed load: EMPTY_LOAD, DF1's word EMPTY, current and the drive word untouched, the menu open");
    /* the words after the other outcomes, through the board's own function */
    g_xd_drive[1] = AM_DM_DRIVE_CATALOGUED; g_xd_idx[1] = 4u;
    ks_dm_apply_unit(1u, 2u, AM_DM_OUT_EMPTY_ARM);
    TCK(g_xd_drive[1] == AM_DM_DRIVE_EMPTY, "EMPTY_ARM: EMPTY");
    g_xd_drive[1] = AM_DM_DRIVE_CATALOGUED; g_xd_idx[1] = 4u;
    ks_dm_apply_unit(1u, 2u, AM_DM_OUT_ARMED);
    TCK(g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 2u, "ARMED: CATALOGUED, the requested index");
    {
        static const am_dm_outcome_t keep[] = { AM_DM_OUT_REFUSED_EJECT, AM_DM_OUT_REFUSED_KEPT, AM_DM_OUT_REFUSED_HASH, AM_DM_OUT_REFUSED_PENDING, AM_DM_OUT_REFUSED_INDRIVE, AM_DM_OUT_REFUSED_IDENT, AM_DM_OUT_SAME };
        unsigned i;
        for (i = 0; i < sizeof keep / sizeof keep[0]; i++) {
            g_xd_drive[1] = AM_DM_DRIVE_CATALOGUED; g_xd_idx[1] = 4u;
            ks_dm_apply_unit(1u, 0u, keep[i]);
            TCK(g_xd_drive[1] == AM_DM_DRIVE_CATALOGUED && g_xd_idx[1] == 4u, "outcome %d leaves DF1's word and index as they were", (int)keep[i]);
        }
    }
    {   /* a refused DF1 insert at the boundary: EMPTY */
        dir_default();
        xboot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL);
        menu_open();
        TCK(request(1u, 3u) == AM_DM_OUT_ARMED, "armed again");
        g_inj_ins_refuse_u = 1;
        fields(100u);
        TCK(df_empty(1) && g_xd_drive[1] == AM_DM_DRIVE_EMPTY, "a refused insert at the boundary: DF1's word EMPTY");
    }

    SECTION("the view carries the per-unit state; the light is read once a field for every connected unit, only while the menu is not closed");
    dir_default();
    xboot(P2, "A.ADF", 2u, "C.ADF", NULL, NULL);
    TCK(g_light_calls == 0u, "boot reads no light");
    fields(5u);
    TCK(g_light_calls == 0u && g_menu.view_seq == 0u, "the menu closed: five fields, no light read, no view written");
    am_disk_menu_host(&g_menu, &g_port, AM_PKT_HOST_MENU);
    g_light_calls = 0u;
    hfield();
    TCK(g_light_calls == 3u, "the first open field reads DF0, DF1, DF2 once each (got %u)", g_light_calls);
    TCK(g_menu.view.u[0].conn == 1u && g_menu.view.u[1].conn == 1u && g_menu.view.u[2].conn == 1u && g_menu.view.u[3].conn == 0u, "u[].conn: DF0-DF2 connected, DF3 not");
    TCK(g_menu.view.u[1].drive == AM_DM_DRIVE_CATALOGUED && g_menu.view.u[1].idx == 2u && g_menu.view.u[1].place == 2u && g_menu.view.u[2].drive == AM_DM_DRIVE_EMPTY && g_menu.view.u[2].place == 0u,
        "u[1]: CATALOGUED idx 2 place 2; u[2]: EMPTY place 0");
    TCK(g_menu.view.pend_unit == 0xFFu && g_menu.view.u[3].light == 0u, "no interval: pend_unit 0xFF; the unconnected unit's light 0");
    hfield(); hfield();
    TCK(g_light_calls == 9u, "three fields, three reads each (got %u)", g_light_calls);
    /* the forms: DF1's motor on, written 1,000 cck ago (the stamp follows the clock); DF0's motor off */
    g_machine.drive.motor = 0u; g_machine.ext[0].motor = 1u; g_machine.ext[1].motor = 0u;
    {
        unsigned seen_lit = 0, seen_wr = 0, f;
        unsigned prev = 99u, changes = 0;
        g_machine.timing.cck = 5000000u;
        for (f = 0; f < 40u; f++) {
            unsigned want;
            g_machine.ext[0].last_write_cck = g_machine.timing.cck ? g_machine.timing.cck - 1000u : 0u;
            if (g_machine.ext[0].last_write_cck == 0u) g_machine.ext[0].last_write_cck = 1u;
            hfield();
            want = am_dm_light_form(1u, g_machine.ext[0].last_write_cck, g_machine.timing.cck, g_dm_fields);
            TCK(light_of(1u) == want && light_of(0u) == 0u && light_of(2u) == 0u, "field %u: DF1's form is the pure function's (%u), DF0 and DF2 OFF", f, want);
            if (light_of(1u) == 1u) seen_lit++; else if (light_of(1u) == 2u) seen_wr++;
            if (prev != 99u && prev != light_of(1u)) changes++;
            prev = light_of(1u);
        }
        TCK(seen_lit >= 16u && seen_wr >= 16u && changes >= 8u && changes <= 11u, "DF1 alternates LIT and WRITE: %u lit, %u write, %u changes in 40 fields (every 4)", seen_lit, seen_wr, changes);
    }
    /* closing: F12 while open; the closing field reads once; the next none */
    g_light_calls = 0u;
    am_disk_menu_host(&g_menu, &g_port, AM_PKT_HOST_MENU);
    hfield();
    TCK(g_menu.state == AM_DM_CLOSED && g_light_calls == 3u && g_panel.want == 0u, "the closing field (state CLOSED, want still set) reads once: 3 calls, then the panel is hidden");
    hfield(); hfield();
    TCK(g_light_calls == 3u, "after the close no read (got %u)", g_light_calls);
    /* pend_unit while an interval runs */
    (void)ks_disk_swap(&g_machine, 2u, "B.ADF");
    ks_dm_apply_unit(2u, 1u, AM_DM_OUT_ARMED);
    am_disk_menu_host(&g_menu, &g_port, AM_PKT_HOST_MENU);
    hfield();
    TCK(g_menu.view.pend_unit == 2u && g_menu.view.busy == 1u && g_menu.view.u[2].drive == AM_DM_DRIVE_CATALOGUED && g_menu.view.u[2].idx == 1u, "an interval for DF2: pend_unit 2, busy, DF2's incoming index 1");
}

#ifdef AMINDS_BOARD_HASH
static void t_hash(void)
{
    const am_machine_profile_t *P2 = &am_machine_profile_a500_pal_df1_df2;
    unsigned u;
    SECTION("the hash image: every unit's request is refused, with its print, nothing swapped");
    dir_default();
    xboot(P2, "A.ADF", 2u, "B.ADF", "C.ADF", NULL);
    menu_open();
    for (u = 0; u < 3u; u++) {
        uint32_t cur = g_sel.current;
        out_clear();
        TCK(request(u, 3u) == AM_DM_OUT_REFUSED_HASH && g_menu.state == AM_DM_OPEN && g_sel.current == cur, "unit %u: REFUSED_HASH, the menu open, current back on prev", u);
        if (u == 0u) TCK(strstr(g_out, "[R0522] disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1): D.ADF\n") != NULL, "DF0's print is today's (got '%s')", g_out);
        else { char want[200]; snprintf(want, sizeof want, "[R0522] df%u disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1): D.ADF\n", u); TCK(strstr(g_out, want) != NULL, "DF%u's print names the drive (got '%s')", u, g_out); }
        TCK(g_n_eject[u] == 0u, "no eject for unit %u", u);
    }
    TCK(request(1u, 1u) == AM_DM_OUT_SAME, "the entry the drive holds is SAME first (DF1 holds B.ADF)");
}
#endif

int main(void)
{
    printf("=== R0572 T-XD-TAKE, T-XD-LIGHT (d): the board's menu driver text with DF1-DF3 ===\n");
#ifdef AMINDS_BOARD_HASH
    t_hash();
#else
    t_take();
#endif
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf("  [%s] R0572 T-XD-TAKE\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
