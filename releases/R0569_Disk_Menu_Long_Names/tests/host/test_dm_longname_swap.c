/*
 * test_dm_longname_swap.c - R0569 T-LN-SWAP (ADR-0086 Amendment A2.2, Acceptance H2; specs/long_names.txt 5.3): the board's request path with
 * Francesco's long names, the real machine and R0564's fake card. R0564's test_dm_swap.c is INCLUDED as the harness (its main renamed
 * r0564_swap_main, never called): the extracted driver text of main.c, the real units, the fake card, the helpers. R0564's own main, with
 * its 64-character case amended to the 256-character case where the assertion lives, runs as r0564_swap.
 *   a. a card holding Altered Beast Disk 1 and Disk 2 (the exact 71-character names): both are catalogue entries, none refused;
 *   b. Return on Disk 1: the card's load is asked for the FULL name; the status row first draws Inserting + the name cut as R0564 cuts it;
 *      then the menu closes, the drive reads CATALOGUED with current on Disk 1;
 *   c. the drive row then reads DF0: + the name, whole (5 + 71 = 76);
 *   d. a power-on diskette with a 71-character name is CATALOGUED; a 255-character one too; a 256-character one is FOREIGN with the print.
 */
#ifdef AMINDS_BOARD_HASH
#error "T-LN-SWAP is the F image's path"
#endif
#define main r0564_swap_main
#include "../../../R0564_Disk_Menu/tests/host/test_dm_swap.c"
#undef main

static const char *k_ab1 = "Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf";
static const char *k_ab2 = "Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf";

static unsigned index_of(const char *name)
{
    unsigned i;
    for (i = 0; i < g_sel.count; i++) if (strcmp(g_sel.name[i], name) == 0) return i;
    return 0xFFFFu;
}
/* the menu opens on the drive's entry; move to `target` with Down/Up and press Return */
static void request_by_name(const char *target)
{
    unsigned from = g_menu.cursor, to = index_of(target);
    while (from < to) { key(AM_DM_KEY_DOWN); from++; }
    while (from > to) { key(AM_DM_KEY_UP); from--; }
    key(AM_DM_KEY_RETURN);
}

int main(void)
{
    printf("=== R0569 T-LN-SWAP (the F image's path, Francesco's long names) ===\n");

    SECTION("a. the card of the three titles' kind: Altered Beast Disk 1 and 2 are catalogue entries");
    g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = k_ab2; g_dir[g_ndir++] = "B.ADF"; g_dir[g_ndir++] = k_ab1;
    boot("A.ADF", 0, 100u);
    TCK(g_sel.count == 4u && index_of(k_ab1) != 0xFFFFu && index_of(k_ab2) != 0xFFFFu, "four entries, both Altered Beast disks among them");
    TCK(!out_has("name too long") && !out_has("not in the catalogue"), "no refusal print");
    TCK(index_of(k_ab1) < index_of(k_ab2), "sorted: Disk 1 before Disk 2");
    TCK(out_has("[R0564] catalogue 2: Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf\n[R0564] catalogue 3: Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf\n"),
        "the sorted print carries the whole names (A.ADF, then Disk 1, Disk 2, then B.ADF: 'A.' sorts before 'Al')");

    SECTION("b. Return on Disk 1: the load is asked for the full name; Inserting is drawn cut as R0564 cuts it");
    open_menu();
    TCK(drive_row_is("DF0: A.ADF"), "the first view: the drive row names A.ADF");
    request_by_name(k_ab1);
    field();
    TCK(g_menu.state == AM_DM_INSERTING, "first sight: waiting for the publication");
    {
        const char *want = "Inserting Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).a";
        /* R0575 (ADR-0086 A5.4): the grid is 78 cells, so 10 + 71 = 81 > 78: the name is cut after 67 bytes, the substitute in cell 77. Was: strncmp(.., want, 79) == 0 && cell[14][79] == AM_DM_CELL_CUT (80 cells; 69 bytes). */
        TCK(strncmp(g_panel.cell[14], want, 77) == 0 && (unsigned char)g_panel.cell[14][77] == AM_DM_CELL_CUT, "the status row: Inserting + the name cut after 67 bytes + the substitute in cell 77 (the 71-character name is four cells too wide for 78)");
    }
    g_published = 1; g_last_load_name[0] = '\0'; field();
    TCK(strcmp(g_last_load_name, k_ab1) == 0, "the card's load was asked for the FULL 71-character name (got '%s')", g_last_load_name);
    TCK(out_has("[R0479] disk change requested: Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf\n"), "the swap's own print carries the whole name");
    TCK(g_menu.state == AM_DM_CLOSED && g_n_eject_calls == 1u && current_is(k_ab1) && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "ARMED: the menu closed, current on Disk 1, CATALOGUED");
    {
        unsigned n; for (n = 0; n < 100u; n++) field();
        TCK(!drive_empty() && !am_disk_swap_busy(&g_swap) && current_is(k_ab1), "the insert at +100: Disk 1 is in");
    }
    g_published = 0;

    SECTION("c. the drive row reads the whole name once it is in (5 + 71 = 76 cells)");
    open_menu();
    TCK(drive_row_is("DF0: Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf") && g_panel.cell[1][76] == ' ', "DF0: + the 71-character name, whole");
    f12(); field();

    SECTION("d. the power-on diskette: 71 and 255 characters CATALOGUED, 256 FOREIGN with the print");
    {
        static char n255[300], n256[300];
        memset(n255, 'L', 255); n255[0] = 'A'; memcpy(n255 + 251, ".adf", 4); n255[255] = '\0';
        memset(n256, 'L', 256); n256[0] = 'A'; memcpy(n256 + 252, ".adf", 4); n256[256] = '\0';
        g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = k_ab1;
        boot(k_ab1, 0, 100u);
        TCK(g_df0_drive == AM_DM_DRIVE_CATALOGUED && current_is(k_ab1), "a 71-character power-on name: CATALOGUED, current on it");
        g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = n255;
        boot(n255, 0, 100u);
        TCK(strlen(n255) == 255u && g_df0_drive == AM_DM_DRIVE_CATALOGUED && g_sel.count == 2u && current_is(n255), "a 255-character power-on name: CATALOGUED");
        g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = n256;
        boot(n256, 0, 100u);
        TCK(strlen(n256) == 256u && g_df0_drive == AM_DM_DRIVE_FOREIGN && g_sel.count == 1u && out_has(" (name too long)\n"), "a 256-character power-on name: FOREIGN, the refusal printed");
        TCK(out_has("[R0564] not in the catalogue: AL"), "the print names the refused file");
    }

    printf("T-LN-SWAP: %d checks, %d FAIL\n", g_checks, g_failures);
    printf("[%s] T-LN-SWAP\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
