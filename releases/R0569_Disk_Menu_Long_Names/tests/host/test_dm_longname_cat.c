/*
 * test_dm_longname_cat.c - R0569 T-LN-CAT (ADR-0086 Amendment A2.1, A2.2, Acceptance H1; specs/long_names.txt 5.1), on
 * src/hal/rpi4/am_disk_select.c alone:
 *   a. the tie: AM_DISK_SELECT_NAME == FF_LFN_BUF + 1 == sizeof FILINFO.fname (a _Static_assert: a build error, not a runtime miss);
 *   b. 255 accepted whole, 256 refused AM_DS_REFUSE_LONG and never truncated, 63 and 64 accepted;
 *   c. his card's 31 names: all accepted, sorted, Altered Beast at 1 and 2 (indices 0, 1), Samurai at 23 (index 22);
 *   d. names equal over their first 100 characters (and over 254) sort apart and are found apart;
 *   e. FULL is still tested first for a long name.
 */
#include "am_disk_select.h"
#include "dm_test.h"
#include "ff.h"

#ifndef R0569_SKIP_TIE   /* only the Gate 3 record's run on the base defines it, to list the runtime failures too; CMake never does */
_Static_assert(AM_DISK_SELECT_NAME == FF_LFN_BUF + 1u, "AM_DISK_SELECT_NAME is FF_LFN_BUF + 1 (ADR-0086 A2.1)");
_Static_assert(sizeof(((FILINFO *)0)->fname) == AM_DISK_SELECT_NAME, "AM_DISK_SELECT_NAME is sizeof FILINFO.fname (ADR-0086 A2.1)");
#endif

static am_disk_select_t g_s;

static int sorted(const am_disk_select_t *s)
{
    unsigned i, k;
    for (i = 1; i < s->count; i++) {
        const char *a = s->name[i - 1], *b = s->name[i];
        for (k = 0;; k++) {
            int x = (a[k] >= 'A' && a[k] <= 'Z') ? a[k] - 'A' + 'a' : (unsigned char)a[k];
            int y = (b[k] >= 'A' && b[k] <= 'Z') ? b[k] - 'A' + 'a' : (unsigned char)b[k];
            if (x != y) { if (x > y) return 0; break; }
            if (a[k] == '\0') { if (strcmp(a, b) > 0) return 0; break; }
        }
    }
    return 1;
}

static void longname(char *d, unsigned n, char c) { memset(d, c, n); d[n] = '\0'; }

int main(void)
{
    static char nm[600];
    unsigned i;

    SECTION("a. the bound is the card's: FF_LFN_BUF + 1 (compile-time, above), and the runtime values");
    CHECK(AM_DISK_SELECT_NAME == 256u && FF_LFN_BUF == 255, "AM_DISK_SELECT_NAME is 256, FF_LFN_BUF 255");
    CHECK(sizeof(am_disk_select_t) == 12u + 256u * 256u, "am_disk_select_t is 65,548 bytes (A2.4)");

    SECTION("b. names: 255 accepted whole, 256 refused as LONG (never truncated); 63 and 64 accepted");
    am_disk_select_init(&g_s);
    for (i = 0; i < 255u; i++) nm[i] = (char)('a' + (i % 26u));
    nm[255] = '\0';
    CHECK(am_disk_select_refusal(&g_s, nm) == 0 && am_disk_select_add(&g_s, nm) == 1 && g_s.count == 1u, "255 characters accepted");
    CHECK(strlen(g_s.name[0]) == 255u && memcmp(g_s.name[0], nm, 256) == 0, "stored whole, 255 characters and the NUL, every byte equal");
    longname(nm, 256, 'b');
    CHECK(am_disk_select_refusal(&g_s, nm) == AM_DS_REFUSE_LONG, "256: AM_DS_REFUSE_LONG");
    CHECK(am_disk_select_add(&g_s, nm) == 0 && g_s.count == 1u, "256: refused, count unchanged");
    longname(nm, 400, 'c');
    CHECK(am_disk_select_refusal(&g_s, nm) == AM_DS_REFUSE_LONG && am_disk_select_add(&g_s, nm) == 0 && g_s.count == 1u, "400: refused");
    CHECK(strlen(g_s.name[0]) == 255u && g_s.name[0][0] == 'a', "a refusal leaves the catalogue as it was (nothing truncated into it)");
    am_disk_select_init(&g_s);
    longname(nm, 63, 'd');
    CHECK(am_disk_select_add(&g_s, nm) == 1 && strlen(g_s.name[0]) == 63u, "63 characters accepted whole");
    longname(nm, 64, 'e');
    CHECK(am_disk_select_refusal(&g_s, nm) == 0 && am_disk_select_add(&g_s, nm) == 1 && strlen(g_s.name[1]) == 64u && g_s.count == 2u, "64 characters accepted whole (R0564 refused it)");
    longname(nm, 71, 'f');
    CHECK(am_disk_select_add(&g_s, nm) == 1 && strlen(g_s.name[2]) == 71u, "71 characters accepted whole (Altered Beast's length)");
    CHECK(am_disk_select_refusal(&g_s, "ok.adf") == 0, "an ordinary name: 0");
    CHECK(am_disk_select_refusal(NULL, "x") == 0 && am_disk_select_add(&g_s, NULL) == 0, "NULL: nothing");

    SECTION("c. HIS CARD: 31 names accepted, sorted, in the places the research record gives");
    {
        static const char *const card[] = {
#include "data/card_31.inc"
        };
        unsigned n = sizeof card / sizeof card[0], ok = 0, found = 0;
        am_disk_select_init(&g_s);
        for (i = 0; i < n; i++) ok += (unsigned)am_disk_select_add(&g_s, card[i]);
        CHECK(n == 31u && ok == 31u && g_s.count == 31u, "all 31 accepted (%u)", ok);
        am_disk_select_sort(&g_s);
        CHECK(sorted(&g_s), "sorted by D6.4's rule");
        CHECK(strcmp(g_s.name[0], "Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf") == 0, "entry 1: Altered Beast Disk 1");
        CHECK(strcmp(g_s.name[1], "Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf") == 0, "entry 2: Altered Beast Disk 2");
        CHECK(strcmp(g_s.name[22], "Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf") == 0, "entry 23: Samurai");
        CHECK(strcmp(g_s.name[23], "Shinobi (1989)(Sales Curve)[cr PNA].adf") == 0, "entry 24: Shinobi");
        CHECK(strcmp(g_s.name[29], "Wb13_1.adf") == 0 && strcmp(g_s.name[30], "XENON.ADF") == 0, "entries 30 and 31: Wb13_1.adf, XENON.ADF");
        CHECK(strcmp(g_s.name[2], "ARKANOID.ADF") == 0, "entry 3: ARKANOID.ADF");
        for (i = 0; i < n; i++) {
            unsigned ix;
            found += (unsigned)am_disk_select_set_current(&g_s, card[i]);
            for (ix = 0; ix < g_s.count; ix++) if (strcmp(g_s.name[ix], card[i]) == 0) break;
            CHECK(g_s.current == ix, "set_current lands on the entry itself: %s", card[i]);
        }
        CHECK(found == 31u, "every one of the 31 is found by its whole name (%u)", found);
    }

    SECTION("d. names equal over their first 100 (and 254) characters sort apart and are found apart");
    {
        static char x[300], y[300];
        am_disk_select_init(&g_s);
        longname(x, 100, 'm'); strcpy(x + 100, "a_second.adf"); strcpy(y, x); y[100] = 'Z';
        /* x and y are equal for 100 characters, differ at character 101: 'a' against 'Z'. D6.4's order folds only A-Z, so 'a' < 'Z' (as 'z'), while
         * the byte-exact order the sort falls back on for ties has 'Z' (0x5A) before 'a' (0x61): the case-insensitive pass decides. */
        CHECK(am_disk_select_add(&g_s, x) == 1 && am_disk_select_add(&g_s, y) == 1, "both accepted");
        am_disk_select_sort(&g_s);
        CHECK(strcmp(g_s.name[0], x) == 0 && strcmp(g_s.name[1], y) == 0, "the sort orders them by the character at 101, case-insensitively ('a' before 'Z')");
        CHECK(am_disk_select_set_current(&g_s, x) == 1 && g_s.current == 0u && am_disk_select_set_current(&g_s, y) == 1 && g_s.current == 1u, "set_current finds each apart");
        CHECK(am_disk_select_set_current(&g_s, "m") == 0, "a prefix is not a name");
        am_disk_select_init(&g_s);
        longname(x, 254, 'p'); strcpy(y, x); x[254] = 'a'; x[255] = '\0'; y[254] = 'Z'; y[255] = '\0';
        CHECK(am_disk_select_add(&g_s, y) == 1 && am_disk_select_add(&g_s, x) == 1, "two 255-character names equal over 254, both accepted");
        am_disk_select_sort(&g_s);
        CHECK(strcmp(g_s.name[0], x) == 0 && strcmp(g_s.name[1], y) == 0 && strlen(g_s.name[0]) == 255u, "ordered by character 255, case-insensitively ('a' before 'Z'), both whole");
        CHECK(am_disk_select_set_current(&g_s, x) == 1 && g_s.current == 0u && am_disk_select_set_current(&g_s, y) == 1 && g_s.current == 1u, "each found by its whole 255 characters");
        am_disk_select_init(&g_s);
        longname(x, 200, 'q'); strcpy(y, x); y[199] = 'r';
        (void)am_disk_select_add(&g_s, y); (void)am_disk_select_add(&g_s, x);
        am_disk_select_sort(&g_s);
        CHECK(strcmp(g_s.name[0], x) == 0 && strcmp(g_s.name[1], y) == 0, "two 200-character names differing at the last character: the sort moves the first behind the second");
    }

    SECTION("e. the entry bound and FULL first (R0564's cases, kept)");
    am_disk_select_init(&g_s);
    for (i = 0; i < 256u; i++) { snprintf(nm, sizeof nm, "d%03u.adf", i); CHECK(am_disk_select_add(&g_s, nm) == 1, "entry %u accepted", i); }
    CHECK(g_s.count == 256u && AM_DISK_SELECT_MAX == 256u, "256 entries");
    longname(nm, 300, 'x');
    CHECK(am_disk_select_refusal(&g_s, nm) == AM_DS_REFUSE_FULL, "full is tested first, even for a name of 300 characters");
    longname(nm, 255, 'x');
    CHECK(am_disk_select_refusal(&g_s, nm) == AM_DS_REFUSE_FULL && am_disk_select_add(&g_s, nm) == 0, "a 255-character name past the bound is FULL, not LONG");
    return dm_done("T-LN-CAT");
}
