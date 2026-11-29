/*
 * dump_panel.c - R0575 Gate 0 (preview of the F12 panel's frame variants). NOT a test of the product: a harness that drives the REAL code
 * path of the shipped menu (AM_EXT_DRIVES, AMINDS_DISK_MENU) and writes what it produces, for tools/preview_frame.py to lay out:
 *   - the composer am_dm_row_text (src/hal/rpi4/am_disk_menu.c) composes the 16 text rows from a hand-built view and synthetic names;
 *   - am_fb_panel_set_row_span / am_fb_panel_render (src/hal/rpi4/am_fb_rpi4.c, the scratch copy of R0550's common.sh) draw them with the
 *     project's font (src/hal/rpi4/am_menu_font.c) into the panel's 640 x 128 index buffer.
 * Usage: dump_panel <outdir> <cols>   cols = 80 (the real composer) or 79, 78, 77 (a scratch composer of variant 1: AM_DM_COLS = cols, the count's right
 * edge at cols - 2; its cells are the first `cols` of the 80-cell row, the rest blank: the layout script cuts the text at 8 x cols pixels).
 * Writes <outdir>/<scenario>_<cols>.cells (16 lines of 80 cell codes as hex, then 16 lines "attr c0 c1") and <scenario>_<cols>.idx (81,920 bytes).
 * No Denise pixel, no ROM or ADF byte is read; the names are synthetic.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include "am_menu_font.h"
#include "am_disk_menu.h"

void uart0_puts(const char *s) { (void)s; }
bool am_input_port_push_key(am_input_port_t *port, am_kbd_event_t ev) { (void)port; (void)ev; return true; }
bool am_input_port_push_pointing(am_input_port_t *port, am_pointing_event_t ev) { (void)port; (void)ev; return true; }
unsigned am_input_port_release_held(am_input_port_t *port, uint8_t keep, uint8_t out_codes[16]) { (void)port; (void)keep; memset(out_codes, 0, 16); return 0; }
bool am_input_port_key_down(const am_input_port_t *port, uint8_t code) { (void)port; (void)code; return false; }

static am_fb_panel_t g_p;
static char g_names[300][300];
static const char *entry(void *ctx, unsigned i) { (void)ctx; return g_names[i % 300u]; }
static am_dm_names_t g_n = { entry, NULL, "Foreign_power_on.adf" };

static void longname(char *d, unsigned len, const char *seed)
{
    unsigned i, k = (unsigned)strlen(seed);
    for (i = 0; i + 4 < len; i++) d[i] = seed[i % k];
    memcpy(d + len - 4, ".adf", 4);
    d[len] = '\0';
}

static void run(const char *outdir, const char *scn, unsigned cols)
{
    am_dm_hostview_t hv;
    am_dm_view_t v;
    unsigned r, i;
    char path[512], row80[80];
    FILE *f;

    memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    hv.state = AM_DM_OPEN; v.pend_unit = 0xFFu; v.drive = AM_DM_DRIVE_CATALOGUED;
    v.u[0].conn = 1;
    if (strcmp(scn, "s1") == 0) {
        static const char *nm[14] = { "Workbench_1.3.adf", "Extras_1.3.adf", "Fonts_and_Storage.adf", "Kickstart_tools_disk_A.adf", "Paint_program_v2.adf",
            "Data_disk_backup_2026-11.adf", "Game_collection_vol_01.adf", "Game_collection_vol_02.adf", "Music_tracker_demo.adf", "Utilities_disk.adf",
            "Word_processor.adf", "Scene_demo_pack_07.adf", "Spare_blank_disk.adf", "Test_write_copy.adf" };
        for (i = 0; i < 14u; i++) snprintf(g_names[i], sizeof g_names[i], "%s", nm[i]);
        v.count = 14; v.current = 0; v.place = 0; hv.cursor = 3;
        v.u[0].light = AM_DM_LIGHT_LIT;
        v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 5; v.u[1].light = AM_DM_LIGHT_WRITE;
        hv.tab = 0;
    } else if (strcmp(scn, "s2") == 0) {
        /* the worst case: a full catalogue (256), the cursor on a long name, a name of 77 characters (fits 80 columns, not 78), a name of 67 with the
         * "(in DF1)" mark (fits 80, not 78), a name of 100 (cut in both), the drive row's name of 90, the status line */
        longname(g_names[112], 77, "Scene_demo_collection_");
        longname(g_names[114], 100, "Very_long_file_name_of_a_diskette_image_");
        longname(g_names[116], 67, "Another_long_catalogue_name_");
        longname(g_names[3], 90, "Currently_inserted_diskette_with_a_long_name_");
        v.count = 256; v.current = 3; v.place = 3; hv.cursor = 114;
        v.u[0].light = AM_DM_LIGHT_LIT;
        v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 116; v.u[1].light = AM_DM_LIGHT_OFF;
        v.u[2].conn = 1; v.u[2].drive = AM_DM_DRIVE_CATALOGUED; v.u[2].idx = 111; v.u[2].light = AM_DM_LIGHT_LIT;
        hv.status = AM_DM_ST_EMPTY_ARM; hv.req_unit = 0;
    } else {   /* s3: the F3 tab, not connected */
        v.count = 14; v.current = 0;
        hv.tab = 2; hv.cursor = 0;
        v.u[0].light = AM_DM_LIGHT_LIT;
        v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_EMPTY; v.u[1].light = AM_DM_LIGHT_OFF;
    }
    memset(&g_p, 0, sizeof g_p);
    am_fb_panel_show(&g_p);
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) {
        am_dm_span_t sp;
        char out[80];
        unsigned a;
        memset(out, ' ', 80);
        a = am_dm_row_text(&hv, &v, AM_DM_OUT_NONE, 0u, &g_n, r, out, &sp);
        memset(row80, ' ', 80);
        memcpy(row80, out, cols);
        am_fb_panel_set_row_span(&g_p, r, row80, a, sp.c0, sp.c1);
    }
    (void)am_fb_panel_render(&g_p);
    snprintf(path, sizeof path, "%s/%s_%u.cells", outdir, scn, cols);
    f = fopen(path, "w"); if (f == NULL) exit(2);
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) { for (i = 0; i < 80u; i++) fprintf(f, "%02x", (unsigned char)g_p.cell[r][i]); fprintf(f, "\n"); }
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) fprintf(f, "%u %u %u\n", g_p.attr[r], g_p.span[r][0], g_p.span[r][1]);
    fclose(f);
    snprintf(path, sizeof path, "%s/%s_%u.glyph", outdir, scn, cols);   /* the font's 8 rows of every cell as the renderer reads them (am_menu_font_glyph) */
    f = fopen(path, "wb"); if (f == NULL) exit(2);
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) for (i = 0; i < 80u; i++) fwrite(am_menu_font_glyph((uint8_t)g_p.cell[r][i]), 1, 8, f);
    fclose(f);
    snprintf(path, sizeof path, "%s/%s_%u.idx", outdir, scn, cols);
    f = fopen(path, "wb"); if (f == NULL) exit(2);
    fwrite(g_p.buf[g_p.back & 1u], 1, AM_FB_PANEL_BYTES, f);
    fclose(f);
}

/* "thr": for a list row holding a name of L characters, with and without the "(in DF1)" mark, does the row show the name whole (the last cell of the name is
 * its own last character) or cut (the cut cell 0x7F)? Prints the largest L that fits. Question-check evidence (docs/gate0/question_check_gate0.txt). */
static void thresholds(unsigned cols)
{
    unsigned L, mark, best[2] = { 0, 0 };
    for (mark = 0; mark < 2; mark++) {
        for (L = 50; L < 90; L++) {
            am_dm_hostview_t hv; am_dm_view_t v; am_dm_span_t sp; char out[80]; unsigned i, cut = 0;
            memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
            memset(g_names[0], 0, sizeof g_names[0]); for (i = 0; i < L; i++) g_names[0][i] = 'x';
            snprintf(g_names[1], sizeof g_names[1], "other.adf");
            v.count = 2; v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 1; v.pend_unit = 0xFFu; v.u[0].conn = 1;
            if (mark) { v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 0; }
            hv.state = AM_DM_OPEN; hv.cursor = 1;
            memset(out, ' ', 80);
            (void)am_dm_row_text(&hv, &v, AM_DM_OUT_NONE, 0u, &g_n, 3u, out, &sp);
            for (i = 0; i < 80u; i++) if ((unsigned char)out[i] == AM_DM_CELL_CUT) cut = 1;
            if (!cut) best[mark] = L;
        }
    }
    printf("composer width %u: the longest name shown whole: %u characters without the mark, %u with the mark \"  (in DF1)\"\n", cols, best[0], best[1]);
}

int main(int argc, char **argv)
{
    unsigned cols;
    if (argc < 3) { printf("usage: dump_panel <outdir> <80|78>\n"); return 2; }
    cols = (unsigned)atoi(argv[2]);
    if (argc > 3 && strcmp(argv[3], "thr") == 0) { thresholds(cols); return 0; }
    if (cols < 77u || cols > 80u) return 2;
    if (cols == 80u) {
        char path[512]; unsigned c; FILE *f;
        snprintf(path, sizeof path, "%s/font.bin", argv[1]);   /* all 256 codes, 8 rows each */
        f = fopen(path, "wb"); if (f == NULL) return 2;
        for (c = 0; c < 256u; c++) fwrite(am_menu_font_glyph((uint8_t)c), 1, 8, f);
        fclose(f);
    }
    run(argv[1], "s1", cols); run(argv[1], "s2", cols); run(argv[1], "s3", cols);
    return 0;
}
