/*
 * test_oracle_frames.c - R0513's suite. Synthetic AMROWS1 streams exercise the
 * frame rule without a machine:
 *   T1 a stream against itself: every field exact, PASS.
 *   T2 one row changed in one field, no events: FAIL at that field.
 *   T3 the same change with an event declared at that line: ADMITTED, PASS.
 *   T4 the change one row beyond the event's span: FAIL (the span is local).
 *   T5 two rows changed, one event of bound 0 (cap 2 rows: line-1, line):
 *      both inside the span -> PASS; a third differing row in span -> FAIL (cap).
 *   T6 a whole frame displaced by one line (every row moved): FAIL even with
 *      an event - the rule admits local displacement, not a shifted frame.
 *   T7 drift pairing: new stream = ref stream shifted by one field; drift 1 PASS, drift 0 FAIL.
 *   T8 a malformed stream is an error, not a verdict.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "oracle.h"
static int g_fail = 0, g_pass = 0;
#define CHECK(c, msg) do { if (c) { g_pass++; printf("  [PASS] %s\n", msg); } else { g_fail++; printf("  [FAIL] *** %s\n", msg); } } while (0)
static uint64_t rowv(unsigned field, unsigned line) { return 0x9E3779B97F4A7C15ULL * (field + 1u) + 0x100000001B3ULL * (line + 7u); }
static void write_stream(const char *path, unsigned fields, unsigned lines, int (*mut)(unsigned f, unsigned l, uint64_t *v), unsigned first_field) {
    FILE *o = fopen(path, "wb"); unsigned f, l; fwrite("AMROWS1\0", 1, 8, o);
    for (f = 0; f < fields; f++) { uint32_t fi = f + first_field; uint16_t n = (uint16_t)lines; fwrite(&fi, 4, 1, o); fwrite(&n, 2, 1, o);
        for (l = 0; l < lines; l++) { uint64_t v = rowv(f + first_field, l); if (mut) (void)mut(f + first_field, l, &v); fwrite(&v, 8, 1, o); } }
    fclose(o);
}
static int mut_one(unsigned f, unsigned l, uint64_t *v) { if (f == 5 && l == 100) { *v ^= 1u; return 1; } return 0; }
static int mut_two(unsigned f, unsigned l, uint64_t *v) { if (f == 5 && (l == 99 || l == 100)) { *v ^= 1u; return 1; } return 0; }
static int mut_three(unsigned f, unsigned l, uint64_t *v) { if (f == 5 && (l == 99 || l == 100 || l == 101)) { *v ^= 1u; return 1; } return 0; }
static int mut_shift(unsigned f, unsigned l, uint64_t *v) { if (f == 5) { *v = rowv(f, l + 1); return 1; } return 0; }
static void events(const char *path, const char *text) { FILE *o = fopen(path, "w"); fputs(text, o); fclose(o); }
static int run(const char *r, const char *n, const char *e, int drift, ao_frames_report_t *rep) { FILE *o = tmpfile(); int rc = ao_frames_run(r, n, e, drift, 0xFFFFFFFFu, o, rep); fclose(o); return rc; }
int main(void) {
    char R[] = "/tmp/ao_ref_XXXXXX", N[] = "/tmp/ao_new_XXXXXX", E[] = "/tmp/ao_ev_XXXXXX"; ao_frames_report_t rep; int rc;
    close(mkstemp(R)); close(mkstemp(N)); close(mkstemp(E));
    write_stream(R, 12, 312, NULL, 0);
    printf("T1 self\n"); write_stream(N, 12, 312, NULL, 0); rc = run(R, N, NULL, 0, &rep);
    CHECK(rc == 0 && rep.fields_exact == 12 && rep.rows_differing == 0, "a stream against itself: 12 exact fields, PASS");
    printf("T2 one row, no events\n"); write_stream(N, 12, 312, mut_one, 0); rc = run(R, N, NULL, 0, &rep);
    CHECK(rc == 1 && rep.fields_failed == 1 && rep.first_failed_field == 5 && rep.rows_rejected == 1, "one changed row without an event: FAIL at field 5");
    printf("T3 one row, event at its line\n"); events(E, "F 5 100 0\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 0 && rep.fields_admitted == 1 && rep.rows_admitted == 1, "the same row with an event at line 100: ADMITTED, PASS");
    events(E, "F 5 101 0\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 0 && rep.rows_admitted == 1, "an event at line 101 admits line 100 (its line-1)");
    printf("T4 beyond the span\n"); events(E, "F 5 97 0\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 1 && rep.rows_rejected == 1, "an event at line 97 (span 96..97) does not admit line 100: FAIL");
    events(E, "F 5 97 3\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 0, "the same event with error bound 3 (span 96..100) admits it");
    printf("T5 the cap\n"); write_stream(N, 12, 312, mut_two, 0); events(E, "F 5 100 0\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 0 && rep.rows_admitted == 2, "two rows (99,100) under one bound-0 event (cap 2): PASS");
    write_stream(N, 12, 312, mut_three, 0); events(E, "F 5 100 1\n");
    { /* precise: bound 1 -> span 99..101, cap 3 -> all three admitted -> PASS */ rc = run(R, N, E, 0, &rep); CHECK(rc == 0 && rep.rows_admitted == 3, "bound 1: span 99..101 and cap 3 admit all three: PASS"); }
    events(E, "F 5 100 0\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 1 && rep.rows_rejected >= 1, "bound 0: span 99..100, line 101 outside: FAIL");
    printf("T6 a shifted frame\n"); write_stream(N, 12, 312, mut_shift, 0); events(E, "F 5 100 0\n"); rc = run(R, N, E, 0, &rep);
    CHECK(rc == 1 && rep.rows_rejected > 300, "every row moved by one line: FAIL whatever the event (a shifted frame is not local displacement)");
    printf("T7 drift pairing\n"); write_stream(N, 12, 312, NULL, 0); { /* new stream = ref fields 1..11 relabelled 0..10 (one field early) */ FILE *o = fopen(N, "wb"); unsigned f, l; fwrite("AMROWS1\0", 1, 8, o); for (f = 1; f < 12; f++) { uint32_t fi = f - 1; uint16_t n = 312; fwrite(&fi, 4, 1, o); fwrite(&n, 2, 1, o); for (l = 0; l < 312; l++) { uint64_t v = rowv(f, l); fwrite(&v, 8, 1, o); } } fclose(o); }
    rc = run(R, N, NULL, -1, &rep); CHECK(rc == 0 && rep.fields_compared == 11 && rep.fields_exact == 11, "drift -1 (new is one field early): 11 exact fields, PASS");
    rc = run(R, N, NULL, 0, &rep); CHECK(rc == 1 && rep.fields_failed == 11, "drift 0 on the same streams: every field FAILS");
    printf("T8 malformed\n"); { FILE *o = fopen(N, "wb"); fputs("not a rows file", o); fclose(o); } rc = run(R, N, NULL, 0, &rep);
    CHECK(rc == 2, "a malformed stream is an error (2), not a verdict");
    unlink(R); unlink(N); unlink(E);
    printf("\n%d passed, %d failed\n", g_pass, g_fail); printf(g_fail ? "%d TEST(S) FAILED\n" : "ALL TESTS PASSED\n", g_fail); return g_fail ? 1 : 0;
}
