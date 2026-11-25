/*
 * test_xd_config.c - R0571 T-CFG (ADR-0092 D2.4-D2.7, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)";
 * specs/external_drives_board.txt 13.2, 2.3-2.6): the parser of /aminds/drives.txt, src/hal/am_xd_config.c itself, on the host with
 * AM_EXT_DRIVES (linked against aminds_machine_xd for the profile objects). Every accepted form: external 0-3; df lines; CRLF; blank lines;
 * comments; no final LF; names with blanks and with '#' inside. Every refusal of spec 2.4 with its code, its line and its text. The 4,096
 * boundary. Each refusal gives a500_pal. The parse is a pure function (two calls, equal results).
 */
#include <stdio.h>
#include <string.h>
#include "aminds/am_xd_config.h"

static int g_checks, g_failures;
#define CK(c, ...) do { g_checks++; if (!(c)) { g_failures++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); } } while (0)

static am_xd_config_t g_c, g_c2;

static int parse(const char *s) { return am_xd_config_parse((const uint8_t *)s, (uint32_t)strlen(s), &g_c); }
static int parse_n(const char *s, uint32_t n) { return am_xd_config_parse((const uint8_t *)s, n, &g_c); }

/* an accepted file: its N, its three names, its profile object and name */
static void acc(const char *what, const char *s, unsigned n, const char *d1, const char *d2, const char *d3)
{
    static const char *const pn[4] = { "a500_pal", "a500_pal_df1", "a500_pal_df1_df2", "a500_pal_df1_df3" };
    const am_machine_profile_t *po[4] = { &am_machine_profile_a500_pal, &am_machine_profile_a500_pal_df1,
                                          &am_machine_profile_a500_pal_df1_df2, &am_machine_profile_a500_pal_df1_df3 };
    int rc = parse(s);

    CK(rc == AM_XD_OK && g_c.reason == AM_XD_OK, "%s: accepted (rc %d line %u)", what, rc, (unsigned)g_c.line);
    CK(g_c.ext == n, "%s: external %u (got %u)", what, n, (unsigned)g_c.ext);
    CK(strcmp(g_c.name[0], d1) == 0 && strcmp(g_c.name[1], d2) == 0 && strcmp(g_c.name[2], d3) == 0,
       "%s: names '%s' '%s' '%s' (got '%s' '%s' '%s')", what, d1, d2, d3, g_c.name[0], g_c.name[1], g_c.name[2]);
    CK(am_xd_config_profile(&g_c) == po[n] && po[n]->ext_drives == n, "%s: the profile object", what);
    CK(strcmp(am_xd_config_profile_name(&g_c), pn[n]) == 0, "%s: the profile name %s", what, pn[n]);
}

/* a refused file: its code, its line, its text, a500_pal and no name */
static void ref(const char *what, const char *s, uint32_t n, int code, unsigned line, const char *text)
{
    char t[64];
    int rc = parse_n(s, n);

    am_xd_config_reason_text(&g_c, g_c.reason, t, sizeof t);
    CK(rc == code && g_c.reason == code, "%s: code %d (got %d)", what, code, rc);
    CK(g_c.line == line, "%s: line %u (got %u)", what, line, (unsigned)g_c.line);
    CK(strcmp(t, text) == 0, "%s: text '%s' (got '%s')", what, text, t);
    CK(am_xd_config_profile(&g_c) == &am_machine_profile_a500_pal, "%s: gives a500_pal", what);
    CK(strcmp(am_xd_config_profile_name(&g_c), "a500_pal") == 0, "%s: named a500_pal", what);
    CK(g_c.ext == 0u && g_c.name[0][0] == '\0' && g_c.name[1][0] == '\0' && g_c.name[2][0] == '\0', "%s: no drive, no name", what);
}
#define REF(w, s, code, line, text) ref((w), (s), (uint32_t)strlen(s), (code), (line), (text))

int main(void)
{
    static char big[4200], nm[300], line[400];
    char t[64];
    uint32_t i;

    printf("=== R0571 T-CFG: /aminds/drives.txt's grammar and refusals (spec 13.2) ===\n");
    /* the accepted forms */
    acc("external 0", "external 0\n", 0u, "", "", "");
    acc("external 1", "external 1\n", 1u, "", "", "");
    acc("external 2", "external 2\n", 2u, "", "", "");
    acc("external 3", "external 3\n", 3u, "", "", "");
    acc("df1 named", "external 1\ndf1 Wb13_2.adf\n", 1u, "Wb13_2.adf", "", "");
    acc("three named, any order", "df3 C.adf\nexternal 3\ndf1 A.adf\ndf2 B.adf\n", 3u, "A.adf", "B.adf", "C.adf");
    acc("df2 named, df1 not", "external 2\ndf2 Two.adf\n", 2u, "", "Two.adf", "");
    acc("CRLF", "external 2\r\ndf1 A b.adf\r\ndf2 B.adf\r\n", 2u, "A b.adf", "B.adf", "");
    acc("blank lines and blanks", "\n   \n\t\n  external\t 1  \n\n  df1   Disk.adf \t \n\n", 1u, "Disk.adf", "", "");
    acc("comments", "# drives\n  # indented comment\nexternal 1 \n#df1 X.adf\ndf1 Y.adf\n", 1u, "Y.adf", "", "");
    acc("no final LF", "external 1\ndf1 Last.adf", 1u, "Last.adf", "", "");
    acc("no final LF after a CRLF line", "external 1\r\ndf1 Z.adf", 1u, "Z.adf", "", "");
    acc("names with blanks and #", "external 2\ndf1 Monkey Island (Disk 1 of 4).adf\ndf2 a#b # c.adf\n", 2u,
        "Monkey Island (Disk 1 of 4).adf", "a#b # c.adf", "");
    acc("an empty file's comment only plus external", "#\nexternal 0", 0u, "", "", "");
    memset(nm, 'n', 255u); nm[255] = '\0';
    snprintf(line, sizeof line, "external 1\ndf1 %s\n", nm);
    acc("a 255-byte name", line, 1u, nm, "", "");

    /* the refusals, spec 2.4's codes and texts */
    REF("empty file", "", AM_XD_R_NOEXT, 0u, "no external line");
    REF("no external", "df1 A.adf\n", AM_XD_R_NOEXT, 0u, "no external line");
    REF("BOM", "\xEF\xBB\xBF" "external 1\n", AM_XD_R_ASCII, 1u, "not ASCII at line 1");
    REF("a NUL byte", "external 1\ndf1 A\x01.adf\n", AM_XD_R_ASCII, 2u, "not ASCII at line 2");
    REF("a byte above 0x7E", "external 1\n# caf\xE9\n", AM_XD_R_ASCII, 2u, "not ASCII at line 2");
    REF("unknown keyword", "external 1\ndrive1 A.adf\n", AM_XD_R_KEY, 2u, "line 2: unknown keyword");
    REF("keyword in capitals", "External 1\n", AM_XD_R_KEY, 1u, "line 1: unknown keyword");
    REF("dfx", "external 1\ndfx A.adf\n", AM_XD_R_KEY, 2u, "line 2: unknown keyword");
    REF("external1 glued", "external1\n", AM_XD_R_KEY, 1u, "line 1: unknown keyword");
    REF("trailing comment", "external 1 # one\n", AM_XD_R_ARG, 1u, "line 1: malformed");
    REF("external missing N", "external\n", AM_XD_R_ARG, 1u, "line 1: malformed");
    REF("external two digits", "external 12\n", AM_XD_R_ARG, 1u, "line 1: malformed");
    REF("external a letter", "external x\n", AM_XD_R_ARG, 1u, "line 1: malformed");
    REF("external 4", "external 4\n", AM_XD_R_RANGE, 1u, "line 1: out of range");
    REF("external 9", "\nexternal 9\n", AM_XD_R_RANGE, 2u, "line 2: out of range");
    REF("df0", "external 1\ndf0 A.adf\n", AM_XD_R_RANGE, 2u, "line 2: out of range");
    REF("df4", "external 3\ndf4 A.adf\n", AM_XD_R_RANGE, 2u, "line 2: out of range");
    REF("external repeated", "external 1\nexternal 1\n", AM_XD_R_DUPEXT, 2u, "line 2: external repeated");
    REF("df repeated", "external 2\ndf2 A.adf\ndf2 B.adf\n", AM_XD_R_DUPDF, 3u, "line 3: df2 repeated");
    REF("df above N", "external 1\ndf2 A.adf\n", AM_XD_R_DFGTN, 2u, "line 2: df2 but external 1");
    REF("df above N before external", "df3 C.adf\ndf2 B.adf\nexternal 1\n", AM_XD_R_DFGTN, 1u, "line 1: df3 but external 1");
    REF("df with external 0", "external 0\ndf1 A.adf\n", AM_XD_R_DFGTN, 2u, "line 2: df1 but external 0");
    REF("empty name", "external 1\ndf1\n", AM_XD_R_NAME, 2u, "line 2: name");
    REF("blank name", "external 1\ndf1   \t\n", AM_XD_R_NAME, 2u, "line 2: name");
    memset(nm, 'n', 256u); nm[256] = '\0';
    snprintf(line, sizeof line, "external 1\ndf1 %s\n", nm);
    REF("a 256-byte name", line, AM_XD_R_NAME, 2u, "line 2: name");
    REF("a bad line after good ones refuses the whole file", "external 2\ndf1 A.adf\ndf2 B.adf\nbogus\n", AM_XD_R_KEY, 4u,
        "line 4: unknown keyword");
    REF("a CR not before an LF", "external 1\r\r\n", AM_XD_R_ARG, 1u, "line 1: malformed");
    REF("the first faulty line decides", "external 5\nbogus\n", AM_XD_R_RANGE, 1u, "line 1: out of range");

    /* the 4,096 boundary */
    memset(big, '#', sizeof big);
    memcpy(big, "external 1\n", 11u);
    for (i = 11u; i < sizeof big; i += 64u) big[i + 63u < sizeof big ? i + 63u : sizeof big - 1u] = '\n';
    CK(parse_n(big, 4096u) == AM_XD_OK && g_c.ext == 1u, "4,096 bytes accepted");
    ref("4,097 bytes", big, 4097u, AM_XD_R_LONG, 0u, "too long");

    /* R-ABSENT and R-UNREAD come from the read, their texts from the same formatter */
    am_xd_config_reason_text(NULL, AM_XD_R_ABSENT, t, sizeof t);
    CK(strcmp(t, "absent") == 0, "the text of R-ABSENT");
    am_xd_config_reason_text(NULL, AM_XD_R_UNREAD, t, sizeof t);
    CK(strcmp(t, "unreadable") == 0, "the text of R-UNREAD");
    am_xd_config_reason_text(NULL, AM_XD_R_LONG, t, sizeof t);
    CK(strcmp(t, "too long") == 0, "the text of R-LONG");
    am_xd_config_reason_text(NULL, AM_XD_OK, t, sizeof t);
    CK(t[0] == '\0', "no text for an accepted file");
    CK(am_xd_config_profile(NULL) == &am_machine_profile_a500_pal, "no configuration gives a500_pal");

    /* a pure function: two calls, equal results */
    {
        const char *s = "external 3\ndf1 A.adf\ndf3 C c.adf\n";

        (void)am_xd_config_parse((const uint8_t *)s, (uint32_t)strlen(s), &g_c);
        memset(&g_c2, 0xA5, sizeof g_c2);
        (void)am_xd_config_parse((const uint8_t *)s, (uint32_t)strlen(s), &g_c2);
        CK(g_c.ext == g_c2.ext && g_c.reason == g_c2.reason && g_c.line == g_c2.line
           && memcmp(g_c.name, g_c2.name, sizeof g_c.name) == 0, "two calls, equal results (accepted)");
        s = "external 1\ndf2 B.adf\n";
        (void)am_xd_config_parse((const uint8_t *)s, (uint32_t)strlen(s), &g_c);
        memset(&g_c2, 0x5A, sizeof g_c2);
        (void)am_xd_config_parse((const uint8_t *)s, (uint32_t)strlen(s), &g_c2);
        CK(g_c.reason == g_c2.reason && g_c.line == g_c2.line && g_c.k == g_c2.k && g_c.n == g_c2.n
           && memcmp(g_c.name, g_c2.name, sizeof g_c.name) == 0, "two calls, equal results (refused)");
    }

    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf("  [%s] R0571 T-CFG: the grammar, every refusal, the 4,096 boundary, a500_pal on refusal, a pure function\n",
           g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
