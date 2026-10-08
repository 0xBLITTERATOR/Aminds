/*
 * R0531 T-PRED (ADR-0061 Amendment A2, specs/lost_sector.md section 3): the inside test of a written run, span_inside_run, at unit level.
 *
 * The test #includes the tree's am_drive.c (the pattern of tests/machine/test_cpu_dispatch_index.c: a machine source file included to
 * reach a static function), and calls span_inside_run on a hand-built am_drive_t (trk_len, wspan_first, wspan_len, wspan_last - hand-injected
 * run fields are existing practice, tests/machine/test_disk_drive.c:195 and :488) for every row of the truth table of section 2, then over an
 * exhaustive grid against the formal statement of A2.D1, written here as a MODEL (not the C text):
 *   with len = trk_len, offset = (start + len - wspan_first) mod len:
 *   inside <=> (C1) wspan_len == len or offset + count <= wspan_len,  and  (C2) ((wspan_last + len - start) mod len) + 1 >= count.
 * Which tree: R0531_DRIVE_C is the path of the am_drive.c to include, given on the command line (the repository's src/, the Reference's, or a
 * scratch tree's: the control CTL-UNFIXED and the mutants of section 4 are built this way).
 *   test_pred            expects the corrected column ("new");
 *   test_pred --expect-old   expects the unfixed column ("old") - the control run against CTL-UNFIXED.
 * A failing row is named by its id; the exit status is the number of failed checks (capped).
 */
#include R0531_DRIVE_C

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* am_drive.c calls the chipset's disk entries elsewhere; span_inside_run does not, so they are never reached here. */
am_status_t am_chipset_disk_input(am_chipset_t *c, uint16_t w) { (void)c; (void)w; return AM_OK; }
am_status_t am_chipset_disk_output(const am_chipset_t *c, uint16_t *w, int *p) { (void)c; *w = 0; *p = 0; return AM_OK; }
am_status_t am_chipset_disk_write_state(const am_chipset_t *c, int *a, int *b) { (void)c; *a = 0; *b = 0; return AM_OK; }
uint8_t     am_chipset_disk_drive_pins(const am_chipset_t *c) { (void)c; return 0; }
am_status_t am_chipset_disk_index(am_chipset_t *c) { (void)c; return AM_OK; }

static am_drive_t g_drive;
static int g_checks = 0, g_failures = 0;
#define CHECK(cond, ...) do { g_checks++; if (!(cond)) { g_failures++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); } } while (0)   /* failures are listed; passes are counted */

typedef struct { const char *id; unsigned len, first, wlen, last, start; int old_v, new_v; const char *what; } row_t;
static const row_t rows[] = {
    {"P1",  6334,    0, 6334,  480, 6272, 0, 1, "last sector of a 6,815-word stream (the defect)"},
    {"P2",  6334,    0, 6334,  480, 5728, 1, 1, "the sector before the last"},
    {"P3",  6334, 5862, 6334,    8, 5800, 0, 1, "the last sector, crossing word 0"},
    {"P4",  6334,    0, 6334,  480,  832, 1, 1, "the first sector, after the leading gap"},
    {"P5",  6334,    0, 6334,  480,  400, 0, 0, "a sector straddling the seam"},
    {"P6",  6334,  100, 3000, 3099,   90, 0, 0, "unsaturated 3,000-word run from 100; a remnant straddling the run's start"},
    {"P7",  6334,    0, 6333, 6332, 6333, 0, 0, "unsaturated 6,333-word run; a span starting at the one unwritten position"},
    {"P8",  6334,    0, 6333, 6332, 5791, 1, 1, "the same run; a sector ending at the run's last word"},
    {"P9",  6334,    0, 6334, 6333, 5792, 1, 1, "exactly one revolution; a sector ending at the last word"},
    {"P10", 6334,    0, 6334, 6333, 5800, 0, 0, "exactly one revolution; a sector crossing word 0 (the seam edge inside)"},
    {"P11", 6334,    0, 6334,  480,  481, 1, 1, "6,815-word stream; a sector starting just after wspan_last"},
    {"P12", 6392,    0, 6392,  422, 6272, 0, 1, "NTSC: the last sector of a 6,815-word stream"},
    {"P13", 6392,    0, 6391, 6390, 6391, 0, 0, "NTSC unsaturated 6,391-word run; a span at the one unwritten position"},
};

static int call(unsigned len, unsigned first, unsigned wlen, unsigned last, unsigned start)
{
    memset(&g_drive, 0, sizeof g_drive);
    g_drive.trk_len = (uint16_t)len;
    g_drive.wspan_first = (uint16_t)first;
    g_drive.wspan_len = (uint16_t)wlen;
    g_drive.wspan_last = (uint16_t)last;
    return span_inside_run(&g_drive, start, SECTOR_DECODE_WORDS);
}

/* the formal statement of A2.D1 (the model) */
static int model(unsigned len, unsigned first, unsigned wlen, unsigned last, unsigned start)
{
    unsigned offset = (start + len - first) % len;
    int c1 = (wlen == len) || (offset + SECTOR_DECODE_WORDS <= wlen);
    int c2 = (((last + len - start) % len) + 1u) >= SECTOR_DECODE_WORDS;
    return c1 && c2;
}

int main(int argc, char **argv)
{
    int expect_old = (argc > 1 && strcmp(argv[1], "--expect-old") == 0);
    size_t i;
    unsigned fi, wi, s, n = 0;

    printf("R0531 T-PRED: span_inside_run (%s), expecting the %s column\n", R0531_DRIVE_C, expect_old ? "OLD (unfixed)" : "NEW (corrected)");
    CHECK(SECTOR_DECODE_WORDS == 542u, "SECTOR_DECODE_WORDS is %u, the truth table is written for 542", (unsigned)SECTOR_DECODE_WORDS);
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        const row_t *r = &rows[i];
        int got = call(r->len, r->first, r->wlen, r->last, r->start);
        int want = expect_old ? r->old_v : r->new_v;
        CHECK(got == want, "%s (%s): span_inside_run = %d, the %s column says %d", r->id, r->what, got, expect_old ? "old" : "new", want);
        /* the table itself agrees with the model in the corrected column (a check on the table) */
        CHECK(model(r->len, r->first, r->wlen, r->last, r->start) == r->new_v, "%s: the table's new column disagrees with the A2.D1 model", r->id);
    }
    /* the grid: PAL and NTSC, runs of every shape the machine makes (shorter, one word short, exactly one revolution), first positions
     * including those that make the run cross word 0, every start position - against the model. */
    {
        static const unsigned lens[2] = {6334u, 6392u};
        static const unsigned firsts[6] = {0u, 100u, 480u, 5862u, 6000u, 6333u};
        unsigned li;
        for (li = 0; li < 2; li++) {
            unsigned len = lens[li];
            /* the stream's length: shorter than a revolution, one word short, exactly one, and longer (the saturated overrun: wspan_last
             * is then NOT wspan_first - 1, which is where the linear clause and the seam clause part company) */
            unsigned slens[9] = {541u, 542u, 3000u, len - 1u, len, len + 1u, 6815u, 7000u, 2u * len - 1u};
            for (fi = 0; fi < 6; fi++) {
                for (wi = 0; wi < 9; wi++) {
                    unsigned first = firsts[fi] % len, wlen = slens[wi] < len ? slens[wi] : len, last = (first + slens[wi] - 1u) % len;
                    int bad = 0;
                    for (s = 0; s < len; s++) {
                        int got = call(len, first, wlen, last, s), want = model(len, first, wlen, last, s);
                        n++;
                        if (got != want) { bad++; if (bad <= 3) printf("    len=%u first=%u wlen=%u last=%u start=%u: got %d, model %d\n", len, first, wlen, last, s, got, want); }
                    }
                    if (expect_old) { CHECK(wlen < len ? bad == 0 : 1, "grid (old column) len=%u first=%u wlen=%u: an unsaturated run must agree with the model in the old code too", len, first, wlen); }
                    else { CHECK(bad == 0, "grid len=%u first=%u wlen=%u last=%u: %d starts differ from the model", len, first, wlen, last, bad); }
                }
            }
        }
    }
    printf("R0531 T-PRED: %d checks (%u grid evaluations), %d failure(s)\n", g_checks, n, g_failures);
    return g_failures > 100 ? 100 : g_failures;
}
