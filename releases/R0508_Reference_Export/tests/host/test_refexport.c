/*
 * test_refexport.c - R0508's own suite.
 *   T1  the script grammar: every event kind parses to its fields; a malformed
 *       line is refused; blanks and comments are skipped.
 *   T2  determinism: two exports of the same 40 fields (no ROM, no disk - the
 *       pipeline alone) are byte-identical, and the footer hash equals an
 *       independent FNV over the F lines.
 *   T3  an input script changes the manifest's E lines and nothing refuses:
 *       a key make/break pair, a mouse delta, a switch mask, applied at the
 *       declared field and line.
 *   T4  the stage anchor's hash is the F line's hash of that field.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include "refexport.h"
static int g_fail = 0, g_pass = 0;
#define CHECK(c, msg) do { if (c) { g_pass++; printf("  [PASS] %s\n", msg); } else { g_fail++; printf("  [FAIL] *** %s\n", msg); } } while (0)
static char *slurp(FILE *f, size_t *n) { char *b; fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); fseek(f, 0, SEEK_SET); b = malloc(*n + 1); if (fread(b, 1, *n, f) != *n) { free(b); return NULL; } b[*n] = 0; return b; }
int main(void) {
    rx_event_t ev; rx_options_t o;
    printf("T1 script grammar\n");
    CHECK(rx_parse_event("12 key make 0x35\n", &ev) == 1 && ev.frame == 12 && ev.line == 0 && ev.kind == RX_EV_KEY_MAKE && ev.arg == 0x35, "key make at a field");
    CHECK(rx_parse_event("12:100 key break 35\n", &ev) == 1 && ev.line == 100 && ev.kind == RX_EV_KEY_BREAK && ev.arg == 0x35, "key break at field:line, hex code without prefix");
    CHECK(rx_parse_event("3 mouse dx -5\n", &ev) == 1 && ev.kind == RX_EV_MOUSE_DX && ev.arg == -5, "mouse dx negative");
    CHECK(rx_parse_event("3 mouse btn 1\n", &ev) == 1 && ev.kind == RX_EV_MOUSE_BTN && ev.arg == 1, "mouse button mask");
    CHECK(rx_parse_event("4 joy sw 0x5\n", &ev) == 1 && ev.kind == RX_EV_JOY && ev.arg == 5, "switch mask");
    CHECK(rx_parse_event("5 disk insert /tmp/x.adf\n", &ev) == 1 && ev.kind == RX_EV_DISK_INSERT && !strcmp(ev.path, "/tmp/x.adf"), "disk insert with path");
    CHECK(rx_parse_event("6 disk eject\n", &ev) == 1 && ev.kind == RX_EV_DISK_EJECT, "disk eject");
    CHECK(rx_parse_event("# comment\n", &ev) == 0 && rx_parse_event("\n", &ev) == 0, "blank and comment skipped");
    CHECK(rx_parse_event("7 key tap 0x35\n", &ev) == -1 && rx_parse_event("nonsense\n", &ev) == -1, "malformed lines refused");

    printf("T2 determinism of the pipeline\n");
    { FILE *a = tmpfile(), *b = tmpfile(); char *sa, *sb; size_t na, nb; memset(&o, 0, sizeof o); o.fields = 40; o.title = "t2";
      CHECK(rx_run(&o, a, NULL) == 0 && rx_run(&o, b, NULL) == 0, "two runs of 40 fields complete");
      sa = slurp(a, &na); sb = slurp(b, &nb);
      CHECK(sa && sb && na == nb && memcmp(sa, sb, na) == 0, "the two manifests are byte-identical");
      { /* footer check: FNV over the F lines */ uint64_t h = RX_FNV_INIT; char *p = sa, *q; unsigned nF = 0; char foot[64] = "";
        while ((q = strchr(p, '\n'))) { size_t len = (size_t)(q - p + 1); if (p[0] == 'F' && p[1] == ' ') { h = rx_fnv1a64(h, p, len); nF++; } if (!strncmp(p, "END ", 4)) { strncpy(foot, p, len < 63 ? len : 63); } p = q + 1; }
        { char want[80]; snprintf(want, sizeof want, "END fields 40 total %016llx\n", (unsigned long long)h); CHECK(nF == 40 && !strcmp(foot, want), "40 F lines, and the footer hash is the FNV over them"); } }
      free(sa); free(sb); fclose(a); fclose(b); }

    printf("T3 input events applied where declared\n");
    { char sp[] = "/tmp/refexport_t3_XXXXXX"; int fd = mkstemp(sp); FILE *f = fdopen(fd, "w"); FILE *m = tmpfile(); char *s; size_t n;
      fputs("2 key make 0x35\n3:50 key break 0x35\n5 mouse dx 3\n5 mouse btn 1\n6 joy sw 0x1\n", f); fclose(f);
      memset(&o, 0, sizeof o); o.fields = 10; o.script_path = sp; o.title = "t3";
      CHECK(rx_run(&o, m, NULL) == 0, "run with a script completes");
      s = slurp(m, &n);
      CHECK(s && strstr(s, "E 2 0 ") && strstr(s, "E 3 50 ") && strstr(s, "E 5 0 ") && strstr(s, "E 6 0 "), "E lines carry the declared field and line");
      CHECK(s && !strstr(s, "REFUSED") && !strstr(s, "SKIPPED"), "no event refused or skipped");
      free(s); fclose(m); unlink(sp); }

    printf("T4 stage anchor hash\n");
    { char sp[] = "/tmp/refexport_t4_XXXXXX"; int fd = mkstemp(sp); FILE *f = fdopen(fd, "w"); FILE *m = tmpfile(); char *s; size_t n; char fline[32] = "", sline[32] = "";
      fputs("boot 7\n", f); fclose(f);
      memset(&o, 0, sizeof o); o.fields = 10; o.stages_path = sp; o.title = "t4";
      CHECK(rx_run(&o, m, NULL) == 0, "run with a stage file completes");
      s = slurp(m, &n);
      { char *p = strstr(s, "\nF 7 "); char *q = strstr(s, "\nS boot 7 "); if (p) strncpy(fline, p + 5, 16); if (q) strncpy(sline, q + 10, 16); }
      CHECK(fline[0] && sline[0] && !strcmp(fline, sline), "S boot 7 carries F 7's frame hash");
      free(s); fclose(m); unlink(sp); }

    printf("T5 host profile per stage (R0512)\n");
    { char sp[] = "/tmp/refexport_t5_XXXXXX"; int fd = mkstemp(sp); FILE *f = fdopen(fd, "w"); char pp[] = "/tmp/refexport_t5p_XXXXXX"; int fd2 = mkstemp(pp); close(fd2); FILE *m = tmpfile(); FILE *pf; char line[256]; int sawP = 0, sawT = 0, n_a = -1;
      fputs("a 0\nb 6\n", f); fclose(f);
      memset(&o, 0, sizeof o); o.fields = 10; o.stages_path = sp; o.profile_path = pp; o.title = "t5";
      CHECK(rx_run(&o, m, NULL) == 0, "run with a profile path completes");
      pf = fopen(pp, "r");
      while (pf && fgets(line, sizeof line, pf)) { if (!strncmp(line, "P a 0 ", 6)) { sawP++; sscanf(line, "P a 0 %d", &n_a); } if (!strncmp(line, "P b 6 ", 6)) sawP++; if (!strncmp(line, "TOTAL fields 10 ", 16)) sawT = 1; }
      if (pf) fclose(pf);
      CHECK(sawP == 2 && sawT == 1, "one P line per stage and a TOTAL line");
      CHECK(n_a == 6, "stage a covers fields 0..5: six fields");
      fclose(m); unlink(sp); unlink(pp); }

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    printf(g_fail ? "%d TEST(S) FAILED\n" : "ALL TESTS PASSED\n", g_fail);
    return g_fail ? 1 : 0;
}
