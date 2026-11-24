/*
 * test_dm_longname_fat.c - R0569 T-LN-FAT (ADR-0086 Amendment A2, Acceptance H4; specs/long_names.txt 5.4): the real storage unit
 * (src/hal/rpi4/am_storage_rpi4.c over FatFs) on a FAT32 image built by the pinned dosfstools and mtools (make_longname_images.sh), holding
 * the three names from Francesco's card that the F12 catalogue refused at R0564 (Altered Beast Disk 1 and 2, 71 characters; Samurai, 64) and
 * one name of 255 characters. Each is listed whole by am_storage_list_each, fed through R0479's filter (transcribed from main.c's
 * ks_catalog_entry, with the refusal check) into the REAL catalogue, and loaded BY ITS CATALOGUE NAME through the real am_storage_load;
 * the 901,120 bytes that reach the medium equal the file's. The harness is R0463's (storage_host_harness.h), included.
 * What a pass does not mean: the image is mtools', not the board's card; the boot's walk and the F12 swap on the board are the sitting's.
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"
#include "am_disk_select.h"

static const char *k_ab1 = "Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf";
static const char *k_ab2 = "Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf";
static const char *k_sam = "Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf";

static am_disk_select_t g_sel;
static unsigned g_refused, g_dirs;
static char g_seen[16][300];
static unsigned g_nseen;

/* main.c's ks_catalog_entry (R0479's filter and R0564's refusal), transcribed: not a directory, not "._", ends .adf/.ADF */
static void catalog_entry(void *ctx, const char *name, int is_dir)
{
    am_disk_select_t *sel = (am_disk_select_t *)ctx;
    unsigned n = 0u;
    if (is_dir != 0) { g_dirs++; return; }
    if (g_nseen < 16u) snprintf(g_seen[g_nseen++], sizeof g_seen[0], "%s", name);
    if (name[0] == '.' && name[1] == '_') return;
    while (name[n] != '\0') n++;
    if (n < 5u) return;
    if (name[n - 4u] != '.' || (name[n - 3u] != 'a' && name[n - 3u] != 'A') || (name[n - 2u] != 'd' && name[n - 2u] != 'D')
            || (name[n - 1u] != 'f' && name[n - 1u] != 'F')) return;
    if (am_disk_select_add(sel, name) == 0) g_refused++;
}

int main(void)
{
    static uint8_t payload[DD_BYTES];
    char path[1024], cmd[2600], n255[300];
    static const char *const files[] = { "adf_ab1.bin", "adf_ab2.bin", "adf_sam.bin", "adf_255.bin" };
    unsigned i, k;
    const char *names[4];
    int rc;

    snprintf(g_dir, sizeof g_dir, "%s", AM_STORAGE_TEST_DIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir);
    run_shell(cmd, "cannot make the image directory in the build tree");
    write_payload("adf_ab1.bin", DD_BYTES, 11u);
    write_payload("adf_ab2.bin", DD_BYTES, 12u);
    write_payload("adf_sam.bin", DD_BYTES, 13u);
    write_payload("adf_255.bin", DD_BYTES, 14u);
    write_payload("fork.bin", 4096u, 15u);
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_STORAGE_TEST_GENERATOR, g_dir);
    run_shell(cmd, "make_longname_images.sh could not build the card image");

    snprintf(n255, sizeof n255, "Long255_");
    memset(n255 + 8, 'x', 243); memcpy(n255 + 251, ".adf", 4); n255[255] = '\0';
    names[0] = k_ab1; names[1] = k_ab2; names[2] = k_sam; names[3] = n255;
    check_u(strlen(k_ab1), 71u, "Altered Beast Disk 1 is 71 characters");
    check_u(strlen(k_ab2), 71u, "Altered Beast Disk 2 is 71 characters");
    check_u(strlen(k_sam), 64u, "Samurai is 64 characters");
    check_u(strlen(n255), 255u, "the long name is 255 characters (FF_LFN_BUF)");

    path_of(path, sizeof path, "longnames.img");
    bd_open(path);
    medium_reset();
    lines_reset();
    am_disk_select_init(&g_sel);

    printf("--- the listing: every name whole, the walk and the filter into the real catalogue\n");
    rc = am_storage_list_each(&g_dev, &g_env, catalog_entry, &g_sel);
    check_i(rc, AM_STORAGE_OK, "the listing walk");
    for (i = 0; i < 4; i++) {
        int seen = 0;
        char want[400];
        for (k = 0; k < g_nseen; k++) if (strcmp(g_seen[k], names[i]) == 0) seen = 1;
        check(seen, "the callback is handed the whole name (not cut at 63)");
        snprintf(want, sizeof want, "storage: entry %s ", names[i]);
        check(line_with(want) != NULL, "the printed listing line carries the whole name");
    }
    check_u(g_sel.count, 4u, "the catalogue holds the four diskettes (the ._ fork and readme.txt are not entries)");
    check_u(g_refused, 0u, "none refused for its name (R0564 refused three of them: name too long)");
    check_u(g_dirs, 0u, "no directory entry in /aminds/disks");
    am_disk_select_sort(&g_sel);
    check(strcmp(g_sel.name[0], k_ab1) == 0 && strcmp(g_sel.name[1], k_ab2) == 0, "sorted: Altered Beast Disk 1, Disk 2 first");
    for (i = 0; i < 4; i++) check(am_disk_select_set_current(&g_sel, names[i]) == 1, "set_current finds each name");

    printf("--- the load by catalogue name: the bytes that reach the medium equal the file's\n");
    for (i = 0; i < 4; i++) {
        unsigned ix;
        const char *nm = NULL;
        for (ix = 0; ix < g_sel.count; ix++) if (strcmp(g_sel.name[ix], names[i]) == 0) nm = g_sel.name[ix];
        check(nm != NULL, "the diskette is a catalogue entry");
        if (nm == NULL) continue;
        medium_reset(); lines_reset();
        check_i(am_storage_load(&g_dev, &g_env, nm, &g_view, g_clock_us), AM_STORAGE_OK, "the load by the catalogue's own copy of the name");
        path_of(path, sizeof path, files[i]);
        read_file(path, payload, DD_BYTES);
        check(memcmp(g_medium, payload, DD_BYTES) == 0, "all 901,120 bytes reached the medium, equal to the file's, in order");
        {
            char want[400];
            snprintf(want, sizeof want, "storage: loaded %s ", nm);
            check(line_with(want) != NULL, "the load's printed line carries the whole name");
        }
    }
    {   /* a name one character too long for the catalogue cannot be a catalogue entry; the unit's own refusal */
        char n256[300];
        memset(n256, 'y', 256); n256[256] = '\0';
        check(am_disk_select_add(&g_sel, n256) == 0 && g_sel.count == 4u, "a 256-character name is refused by the catalogue, never truncated");
    }
    return harness_end("T-LN-FAT");
}
