/*
 * dump_real_panel.c - R0575 Gate 3 (the PNG of the REAL panel; derived from Gate 0's dump_panel.c, whose frame was laid around the buffer by a script): now the frame is the DRIVER'S OWN. The live composer
 * (AM_EXT_DRIVES, 78 cells), the live driver (a scratch copy, R0550's common.sh build_driver) and the project's font draw the panel; the whole index buffer (136 rows x 640: border, margin, text) is dumped
 * for render_real_png.py, which places it at (16, 120) of the 672 x 512 picture. Synthetic: the names (as in Gate 0's scenarios s1, s2, s3) and, in the PNG, the backdrop.
 * Usage: dump_real_panel <outdir>      Writes <outdir>/<scn>.cells (16 lines of AM_FB_PANEL_COLS hex cells, then 16 lines "attr c0 c1"), <scn>.glyph and <scn>.idx (87,040 bytes).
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

static void run(const char *outdir, const char *scn)
{
    am_dm_hostview_t hv; am_dm_view_t v;
    unsigned r, i, c; char path[512]; FILE *f;
    memset(&hv, 0, sizeof hv); memset(&v, 0, sizeof v);
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    hv.state = AM_DM_OPEN; v.pend_unit = 0xFFu; v.drive = AM_DM_DRIVE_CATALOGUED; v.u[0].conn = 1;
    if (strcmp(scn, "s1") == 0) {
        static const char *nm[14] = { "Workbench_1.3.adf", "Extras_1.3.adf", "Fonts_and_Storage.adf", "Kickstart_tools_disk_A.adf", "Paint_program_v2.adf",
            "Data_disk_backup_2026-11.adf", "Game_collection_vol_01.adf", "Game_collection_vol_02.adf", "Music_tracker_demo.adf", "Utilities_disk.adf",
            "Word_processor.adf", "Scene_demo_pack_07.adf", "Spare_blank_disk.adf", "Test_write_copy.adf" };
        for (i = 0; i < 14u; i++) snprintf(g_names[i], sizeof g_names[i], "%s", nm[i]);
        v.count = 14; v.current = 0; v.place = 0; hv.cursor = 3;
        v.u[0].light = AM_DM_LIGHT_LIT;
        v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 5; v.u[1].light = AM_DM_LIGHT_WRITE;
    } else if (strcmp(scn, "s2") == 0) {
        longname(g_names[112], 76, "Scene_demo_collection_");
        longname(g_names[114], 100, "Very_long_file_name_of_a_diskette_image_");
        longname(g_names[116], 66, "Another_long_catalogue_name_");
        longname(g_names[3], 90, "Currently_inserted_diskette_with_a_long_name_");
        v.count = 256; v.current = 3; v.place = 3; hv.cursor = 114;
        v.u[0].light = AM_DM_LIGHT_LIT;
        v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 116; v.u[1].light = AM_DM_LIGHT_OFF;
        v.u[2].conn = 1; v.u[2].drive = AM_DM_DRIVE_CATALOGUED; v.u[2].idx = 111; v.u[2].light = AM_DM_LIGHT_LIT;
        hv.status = AM_DM_ST_EMPTY_ARM; hv.req_unit = 0;
    } else {   /* s3: the F3 tab, not connected */
        v.count = 14; v.current = 0; hv.tab = 2; hv.cursor = 0;
        v.u[0].light = AM_DM_LIGHT_LIT;
        v.u[1].conn = 1; v.u[1].drive = AM_DM_DRIVE_EMPTY; v.u[1].light = AM_DM_LIGHT_OFF;
    }
    memset(&g_p, 0, sizeof g_p);
    am_fb_panel_show(&g_p);
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) {
        am_dm_span_t sp; char out[AM_DM_COLS]; unsigned a;
        memset(out, ' ', sizeof out);
        a = am_dm_row_text(&hv, &v, AM_DM_OUT_NONE, 0u, &g_n, r, out, &sp);
        am_fb_panel_set_row_span(&g_p, r, out, a, sp.c0, sp.c1);
    }
    (void)am_fb_panel_render(&g_p);
    snprintf(path, sizeof path, "%s/%s.cells", outdir, scn);
    f = fopen(path, "w"); if (f == NULL) exit(2);
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) { for (c = 0; c < AM_FB_PANEL_COLS; c++) fprintf(f, "%02x", (unsigned char)g_p.cell[r][c]); fprintf(f, "\n"); }
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) fprintf(f, "%u %u %u\n", g_p.attr[r], g_p.span[r][0], g_p.span[r][1]);
    fclose(f);
    snprintf(path, sizeof path, "%s/%s.glyph", outdir, scn);
    f = fopen(path, "wb"); if (f == NULL) exit(2);
    for (r = 0; r < AM_FB_PANEL_ROWS; r++) for (c = 0; c < AM_FB_PANEL_COLS; c++) fwrite(am_menu_font_glyph((uint8_t)g_p.cell[r][c]), 1, 8, f);
    fclose(f);
    snprintf(path, sizeof path, "%s/%s.idx", outdir, scn);
    f = fopen(path, "wb"); if (f == NULL) exit(2);
    fwrite(g_p.buf[g_p.back & 1u], 1, AM_FB_PANEL_BYTES, f);
    fclose(f);
}

int main(int argc, char **argv)
{
    unsigned c; char path[512]; FILE *f;
    if (argc < 2) { printf("usage: dump_real_panel <outdir>\n"); return 2; }
    snprintf(path, sizeof path, "%s/font.bin", argv[1]);
    f = fopen(path, "wb"); if (f == NULL) return 2;
    for (c = 0; c < 256u; c++) fwrite(am_menu_font_glyph((uint8_t)c), 1, 8, f);
    fclose(f);
    run(argv[1], "s1"); run(argv[1], "s2"); run(argv[1], "s3");
    return 0;
}
