/*
 * test_dm_catalogue.c - R0564 T-CAT (ADR-0086 Acceptance 7, D6; spec 6.3, 10.2 and its C-8): the catalogue unit's own parts, on
 * src/hal/rpi4/am_disk_select.c alone: the bound 256, the refusal reasons, the name lengths, the sort. The boot's order (the sort before the
 * lookup, FOREIGN / CATALOGUED) and the refusal prints are driven through main.c's extracted text in T-SWAP. R0479's own test
 * (releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c) runs unchanged beside this one.
 */
#include "am_disk_select.h"
#include "dm_test.h"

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
            if (a[k] == '\0') { if (strcmp(a, b) > 0) return 0; break; }   /* the byte-exact tie-break */
        }
    }
    return 1;
}

int main(void)
{
    char nm[300];   /* R0569: was 80; names go to 256 characters (ADR-0086 A2.1) */
    unsigned i;

    SECTION("the bound: 256 accepted, the 257th refused as FULL");
    am_disk_select_init(&g_s);
    CHECK(AM_DISK_SELECT_MAX == 256u, "AM_DISK_SELECT_MAX is 256 (C-DM1)");
    for (i = 0; i < 256u; i++) { snprintf(nm, sizeof nm, "d%03u.adf", 255u - i); CHECK(am_disk_select_add(&g_s, nm) == 1, "entry %u accepted", i); }
    CHECK(g_s.count == 256u, "256 entries");
    CHECK(am_disk_select_refusal(&g_s, "one_more.adf") == AM_DS_REFUSE_FULL, "the 257th: AM_DS_REFUSE_FULL");
    CHECK(am_disk_select_add(&g_s, "one_more.adf") == 0 && g_s.count == 256u, "and it is refused");
    memset(nm, 'x', 70); nm[70] = '\0';
    CHECK(am_disk_select_refusal(&g_s, nm) == AM_DS_REFUSE_FULL, "full is tested first (as add does), even for a long name");

    SECTION("names: 255 characters accepted whole, 256 refused as LONG (never truncated); 63 and 64 both accepted (ADR-0086 A2.1; R0564 had 63 and 64)");
    am_disk_select_init(&g_s);
    memset(nm, 'a', 255); nm[255] = '\0';
    CHECK(am_disk_select_refusal(&g_s, nm) == 0 && am_disk_select_add(&g_s, nm) == 1 && strlen(g_s.name[0]) == 255u, "255 characters accepted whole");
    memset(nm, 'b', 256); nm[256] = '\0';
    CHECK(am_disk_select_refusal(&g_s, nm) == AM_DS_REFUSE_LONG && am_disk_select_add(&g_s, nm) == 0 && g_s.count == 1u, "256: AM_DS_REFUSE_LONG, refused");
    am_disk_select_init(&g_s);
    memset(nm, 'c', 63); nm[63] = '\0';
    CHECK(am_disk_select_refusal(&g_s, nm) == 0 && am_disk_select_add(&g_s, nm) == 1 && strlen(g_s.name[0]) == 63u, "63 characters accepted whole");
    memset(nm, 'd', 64); nm[64] = '\0';
    CHECK(am_disk_select_refusal(&g_s, nm) == 0 && am_disk_select_add(&g_s, nm) == 1 && strlen(g_s.name[1]) == 64u, "64 characters accepted whole (R0564 refused it)");
    CHECK(am_disk_select_refusal(&g_s, "ok.adf") == 0, "an ordinary name: 0");

    SECTION("the sort: case-insensitive ASCII, total, stable; a card order that is not alphabetical (Context 13)");
    am_disk_select_init(&g_s);
    {
        /* the shape of Francesco's card at the F1 sitting: 5 diskettes in directory order (the ._ forks are the board's filter) */
        static const char *card[] = { "Wb13_1.adf", "demo_Wb13_1.adf", "Spooky_Town.adf", "capricorn_one.adf", "State_of_the_Art.adf" };
        static const char *want[] = { "capricorn_one.adf", "demo_Wb13_1.adf", "Spooky_Town.adf", "State_of_the_Art.adf", "Wb13_1.adf" };
        for (i = 0; i < 5u; i++) (void)am_disk_select_add(&g_s, card[i]);
        g_s.current = 3u; g_s.pending = 1u;
        am_disk_select_sort(&g_s);
        for (i = 0; i < 5u; i++) CHECK(strcmp(g_s.name[i], want[i]) == 0, "position %u: %s (got %s)", i, want[i], g_s.name[i]);
        CHECK(g_s.current == 0u && g_s.pending == 1u, "the sort leaves current at 0 and pending untouched");
    }
    am_disk_select_init(&g_s);
    (void)am_disk_select_add(&g_s, "b.adf"); (void)am_disk_select_add(&g_s, "B.adf"); (void)am_disk_select_add(&g_s, "a.adf"); (void)am_disk_select_add(&g_s, "A.ADF");
    am_disk_select_sort(&g_s);
    CHECK(strcmp(g_s.name[0], "A.ADF") == 0 && strcmp(g_s.name[1], "a.adf") == 0 && strcmp(g_s.name[2], "B.adf") == 0 && strcmp(g_s.name[3], "b.adf") == 0,
          "names differing only in case: the byte-exact tie-break orders them (A.ADF, a.adf, B.adf, b.adf), a total order (N-13: never on FAT)");
    am_disk_select_init(&g_s);
    for (i = 0; i < 256u; i++) { snprintf(nm, sizeof nm, "%s%03u.adf", (i & 1u) ? "D" : "d", (i * 97u) % 256u); (void)am_disk_select_add(&g_s, nm); }
    am_disk_select_sort(&g_s);
    CHECK(g_s.count == 256u && sorted(&g_s), "256 mixed-case names sort into order");
    {
        unsigned n = 0;
        for (i = 0; i < 256u; i++) { snprintf(nm, sizeof nm, "%s%03u.adf", (i & 1u) ? "D" : "d", (i * 97u) % 256u); n += (unsigned)am_disk_select_set_current(&g_s, nm); }
        CHECK(n == 256u, "every name is still there after the sort (no name lost or overwritten)");
    }
    {
        static const unsigned char hi[] = { 'z', 0xC4u, '.', 'a', 'd', 'f', 0 };   /* a CP437 byte compares as unsigned, after ASCII */
        am_disk_select_init(&g_s);
        (void)am_disk_select_add(&g_s, (const char *)hi); (void)am_disk_select_add(&g_s, "zz.adf");
        am_disk_select_sort(&g_s);
        CHECK(strcmp(g_s.name[0], "zz.adf") == 0, "bytes above 0x7F compare as unsigned (after 'z')");
    }

    SECTION("the gesture cycles the sorted order (am_disk_select_take unchanged)");
    am_disk_select_init(&g_s);
    (void)am_disk_select_add(&g_s, "c.adf"); (void)am_disk_select_add(&g_s, "a.adf"); (void)am_disk_select_add(&g_s, "b.adf");
    am_disk_select_sort(&g_s);
    {
        const char *w = NULL;
        g_s.pending = 1u; CHECK(am_disk_select_take(&g_s, &w) == 1 && strcmp(w, "b.adf") == 0, "from a: b");
        g_s.pending = 1u; CHECK(am_disk_select_take(&g_s, &w) == 1 && strcmp(w, "c.adf") == 0, "then c");
        g_s.pending = 1u; CHECK(am_disk_select_take(&g_s, &w) == 1 && strcmp(w, "a.adf") == 0, "then a");
    }
    return dm_done("T-CAT");
}
