/*
 * test_xd_hash.c - R0571 T-HASH (ADR-0092 D8, ADR-0070 Amendment A2, RATIFIED by Francesco 2026-11-24; specs/external_drives_board.txt
 * 13.8): R0522's T3 METHOD ON THE XD MACHINE. R0522's harness (releases/R0522_Board_Hash/tests/host/test_board_method.c) is INCLUDED, its
 * board loop, record sink, [BH] buffer (the board's own board_hash.c) and wire unchanged, with two hooks made by macros after its headers:
 *   - its composition, am_machine_init, becomes the board's XD composition: the `[XD] drives.txt: external=1 profile=a500_pal_df1` line the
 *     boot stop prints, then am_machine_init_with_profile(a500_pal_df1);
 *   - just before the models' init (ks_on_start's order: DF0's insert and its [BM] line, then the power-on loop, then the models), DF1's
 *     power-on insert (am_machine_disk_insert_unit, between the reset and the first step) and its `[BM] df1 medium_id=... insert_us=0` line,
 *     formatted by am_inrec_bm_format_unit.
 * The capture then goes through tools/board_compare.sh with the DF1 ADF (REFEXPORT_XD = refexport_xd): PASS over the compared fields (run A's
 * inputs, past DF1's identification at field 104); and the refusals: the DF1 ADF replaced by another (REFUSED), omitted (REFUSED), the
 * capture's [XD] line naming a500_pal_df1_df2 (not PASS: the replay diverges, FAIL; finding F-HASH-PROF), the [XD] line inconsistent
 * (external=2 with a500_pal_df1: REFUSED). The R0522 form (no [XD] line) is board_compare.sh --selftest's, in the verify.
 * Usage: test_xd_hash ROM DF0_ADF DF1_ADF OTHER_ADF      ROM and ADFs read in place; scratch under TMPDIR, removed.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_input_port.h"
#include "aminds/am_input_record.h"
#include "board_hash.h"
#include "uart0.h"
#include "am_build_identity.h"

#ifndef AM_EXT_DRIVES
#error "link aminds_machine_xd"
#endif

static am_status_t xd_compose(am_machine_t *m);
static void xd_df1(void);
#define am_machine_init(m) xd_compose(m)
#define am_kbd_model_init(k) (xd_df1(), am_kbd_model_init(k))
#define main r0522_main
#include "../../../R0522_Board_Hash/tests/host/test_board_method.c"
#undef main
#undef am_kbd_model_init
#undef am_machine_init

static const char *g_df1_path;
static am_disk_medium_t g_med1;
static int g_df1_rc;

static am_status_t xd_compose(am_machine_t *m)
{
    direct_puts("[XD] drives.txt: external=1 profile=a500_pal_df1\n");
    return am_machine_init_with_profile(m, &am_machine_profile_a500_pal_df1);
}

static void xd_df1(void)
{
    size_t got = 0;
    char bm[AM_INREC_LINE_MAX];

    if (!read_file(g_df1_path, g_med1.bytes, sizeof g_med1.bytes, &got) || got != AM_DISK_MEDIUM_BYTES) { g_df1_rc = 1; return; }
    if (am_machine_disk_insert_unit(&g_m, 1u, &g_med1) != AM_OK) { g_df1_rc = 2; return; }
    direct_puts("[XD] df1 power-on: df1.adf inserted\n");
    if (am_inrec_bm_format_unit(bm, sizeof bm, 1u, am_machine_medium_id_unit(&g_m, 1u), 0u) <= 0) { g_df1_rc = 3; return; }
    direct_puts(bm); direct_puts("\n");
}

static int g_xf;
#define XCK(c, ...) do { if (!(c)) { g_xf++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); } else { printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* board_compare.sh on a capture, with REFEXPORT_XD; out holds its last line */
static int xtool(const char *cap, const char *rom, const char *adf0, const char *adf1, char *out, size_t outn)
{
    char cmd[6000]; FILE *p; char l[2048]; int st;
    snprintf(cmd, sizeof cmd, "TMPDIR='%s' REFEXPORT_NEW='%s' REFEXPORT_XD='%s' ORACLE='%s' AMINDS_BOARD_COMPARE_ALLOW_DIRTY=1 bash '%s' '%s' '%s' '%s'%s%s%s 2>&1",
             g_tmp, R0522_REFEXPORT_NEW, R0571_REFEXPORT_XD, R0522_ORACLE, R0522_TOOL, cap, rom, adf0, adf1 ? " '" : "", adf1 ? adf1 : "", adf1 ? "'" : "");
    p = popen(cmd, "r");
    if (!p) return -1;
    out[0] = '\0';
    while (fgets(l, sizeof l, p)) { size_t n = strlen(l); if (n && l[n - 1] == '\n') l[n - 1] = '\0'; snprintf(out, outn, "%s", l); }
    st = pclose(p);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* a copy of the capture with its [XD] line replaced */
static int recap(const char *in, const char *outp, const char *xd)
{
    size_t n = 0; char *t = slurp(in, &n), *s; FILE *f;
    if (!t) return 0;
    /* [Gate 3 fix, recorded: the line was first matched with its LF, which the wire carries as CR LF; it is matched without its ending] */
    s = strstr(t, "[XD] drives.txt: external=1 profile=a500_pal_df1");
    if (!s) { free(t); return 0; }
    f = fopen(outp, "wb");
    if (!f) { free(t); return 0; }
    fwrite(t, 1, (size_t)(s - t), f); fputs(xd, f); s += strlen("[XD] drives.txt: external=1 profile=a500_pal_df1"); fwrite(s, 1, n - (size_t)(s - t), f);
    fclose(f); free(t);
    return 1;
}

int main(int argc, char **argv)
{
    res_t r; int rc; char cap[700], bars[700], cap2[700], out[2048];

    if (argc < 5) { fprintf(stderr, "usage: %s ROM DF0_ADF DF1_ADF OTHER_ADF\n", argv[0]); return 2; }
    g_df1_path = argv[3];
    snprintf(g_tmp, sizeof g_tmp, "%s/r0571_hash.XXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
    if (!mkdtemp(g_tmp)) { perror("mkdtemp"); return 2; }
    snprintf(cap, sizeof cap, "%s/cap", g_tmp); snprintf(bars, sizeof bars, "%s/bars", g_tmp); snprintf(cap2, sizeof cap2, "%s/cap2", g_tmp);
    printf("=== R0571 T-HASH: R0522's T3 method on the XD machine, DF1 connected with a power-on diskette (spec 13.8) ===\n");
    memset(&r, 0, sizeof r); r.run = 'A'; r.last_part = 130u;
    rc = run_child(argv[1], argv[2], &r, cap, bars);
    XCK(rc == 0 && g_df1_rc == 0, "the harness ran the board's loop on a500_pal_df1 (rc %d) over %lu boundaries, %lu steps", rc, r.boundaries, r.steps);
    rc = xtool(cap, argv[1], argv[2], argv[3], out, sizeof out);
    XCK(rc == 0 && strncmp(out, "PASS over ", 10) == 0, "board_compare.sh with the DF1 ADF: '%s' (exit %d)", out, rc);
    rc = xtool(cap, argv[1], argv[2], argv[4], out, sizeof out);
    XCK(rc == 2 && strstr(out, "REFUSED: ADF df1:") != NULL, "the DF1 ADF replaced by another: '%s' (exit %d)", out, rc);
    rc = xtool(cap, argv[1], argv[2], NULL, out, sizeof out);
    XCK(rc == 2 && strstr(out, "REFUSED: the capture has 1 [BM] df line(s) and 0 extra ADF(s)") != NULL, "the DF1 ADF omitted: '%s' (exit %d)", out, rc);
    if (recap(cap, cap2, "[XD] drives.txt: external=2 profile=a500_pal_df1_df2")) {
        rc = xtool(cap2, argv[1], argv[2], argv[3], out, sizeof out);
        XCK(rc != 0 && strncmp(out, "PASS", 4) != 0, "the [XD] line naming a500_pal_df1_df2: not PASS, '%s' (exit %d; F-HASH-PROF)", out, rc);
    } else XCK(0, "the capture's [XD] line could not be rewritten");
    if (recap(cap, cap2, "[XD] drives.txt: external=2 profile=a500_pal_df1")) {
        rc = xtool(cap2, argv[1], argv[2], argv[3], out, sizeof out);
        XCK(rc == 2 && strstr(out, "REFUSED: the [XD] line names external=2 with profile a500_pal_df1") != NULL, "an inconsistent [XD] line: '%s' (exit %d)", out, rc);
    }
    remove(cap); remove(bars); remove(cap2); rmdir(g_tmp);
    printf("T-HASH: %s\n", g_xf ? "FAIL" : "PASS");
    return g_xf ? 1 : 0;
}
