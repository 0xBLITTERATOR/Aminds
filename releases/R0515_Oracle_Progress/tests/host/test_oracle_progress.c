/*
 * test_oracle_progress.c - R0515's suite on synthetic streams (30 fields,
 * three stages anchored at 0, 10, 20; the anchor frames distinct from their
 * neighbours; the last 5 fields identical for the quiescence rule):
 *   T1 self: every stage drift 0 within bound 0, frames exact, quiescent OK, PASS.
 *   T2 the stream one field early everywhere (the RX_FAULT=4 shape): every
 *      stage drift -1 against bound 0 -> FAIL; with epsilon 0.1 (bound 1 at
 *      field 10, 2 at 20) the first stage is still bound 0 -> still FAIL at
 *      stage 0; shifting only from field 10 on -> stage b drift -1 within
 *      bound 1 -> PASS, and the frame rule pairs stage b at drift -1.
 *   T3 a stage whose anchor frame never appears: NOT REACHED, FAIL.
 *   T4 quiescence: last field changed -> Q FAIL.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "oracle.h"
static int g_fail = 0, g_pass = 0;
#define CHECK(c, msg) do { if (c) { g_pass++; printf("  [PASS] %s\n", msg); } else { g_fail++; printf("  [FAIL] *** %s\n", msg); } } while (0)
#define FIELDS 30
static uint64_t rowv(unsigned field, unsigned line) { unsigned content = field >= 25 ? 25 : field; return 0x9E3779B97F4A7C15ULL * (content + 1u) + 0x100000001B3ULL * (line + 7u); }
/* content(field): the picture shown at that field; shift_from: fields >= shift_from show content(field+1) (one early); kill: content never shown */
static void write_stream(const char *path, unsigned shift_from, int kill_anchor, int break_last) {
    FILE *o = fopen(path, "wb"); unsigned f, l; fwrite("AMROWS1\0", 1, 8, o);
    for (f = 0; f < FIELDS; f++) { uint32_t fi = f; uint16_t n = 312; unsigned c = (f >= shift_from) ? f + 1 : f; if (c >= FIELDS) c = FIELDS - 1; if (kill_anchor && c == 10) c = 11; fwrite(&fi, 4, 1, o); fwrite(&n, 2, 1, o);
        for (l = 0; l < 312; l++) { uint64_t v = rowv(c, l); if (break_last && f == FIELDS - 1 && l == 5) v ^= 1u; fwrite(&v, 8, 1, o); } }
    fclose(o);
}
static void write_manifest(const char *path) { FILE *o = fopen(path, "w"); fputs("# synthetic\nS a 0 0\nS b 10 0\nS c 20 0\n", o); fclose(o); }
static int run(const char *m, const char *r, const char *n, double eps, unsigned q, ao_progress_report_t *rep) { FILE *o = tmpfile(); int rc = ao_progress_run(m, r, n, NULL, eps, q, o, rep); fclose(o); return rc; }
int main(void) {
    char R[] = "/tmp/aop_ref_XXXXXX", N[] = "/tmp/aop_new_XXXXXX", M[] = "/tmp/aop_man_XXXXXX"; ao_progress_report_t rep; int rc;
    close(mkstemp(R)); close(mkstemp(N)); close(mkstemp(M));
    write_stream(R, 99, 0, 0); write_manifest(M);
    printf("T1 self\n"); write_stream(N, 99, 0, 0); rc = run(M, R, N, 0.0, 5, &rep);
    CHECK(rc == 0 && rep.nstages == 3 && rep.stage[0].drift == 0 && rep.stage[1].drift == 0 && rep.stage[2].drift == 0, "three stages found at drift 0");
    CHECK(rep.frames.fields_compared == 30 && rep.frames.fields_exact == 30 && rep.quiescent_ok, "30 fields exact per stage, quiescence OK, PASS");
    printf("T2 one field early\n"); write_stream(N, 0, 0, 0); rc = run(M, R, N, 0.0, 0, &rep);
    CHECK(rc == 1 && rep.stages_failed >= 1 && rep.stage[0].reached == 0, "everything one field early, epsilon 0: stage a not found at drift 0 (bound 0): FAIL");
    rc = run(M, R, N, 0.1, 0, &rep);
    CHECK(rc == 1 && rep.stage[0].reached == 0, "epsilon 0.1 leaves stage a's bound at 0 (no length yet): still FAIL");
    write_stream(N, 9, 0, 0); rc = run(M, R, N, 0.1, 0, &rep);
    CHECK(rc == 0 && rep.stage[1].reached && rep.stage[1].drift == -1 && rep.stage[1].bound == 1 && rep.stage[2].drift == -1, "stage b one field early (field 9 shows its anchor): drift -1 within bound ceil(0.1*10)=1, c keeps it: PASS");
    CHECK(rep.frames.fields_failed == 0 && rep.fields_lost == 1 && rep.frames.fields_compared == 29, "stage a loses its last field to b's earlier start (1 lost, not failed); b and c paired at drift -1: no field failed");
    rc = run(M, R, N, 0.0, 0, &rep);
    CHECK(rc == 1 && rep.stage[1].reached == 0, "the same stream at epsilon 0: stage b NOT REACHED (bound 0): FAIL - a stage a frame early is caught");
    printf("T3 unreachable stage\n"); write_stream(N, 99, 1, 0); rc = run(M, R, N, 0.5, 0, &rep);
    CHECK(rc == 1 && rep.stage[1].reached == 0 && rep.stage[2].reached == 1, "anchor b's frame never shown: NOT REACHED even with a wide bound; c still found");
    printf("T4 quiescence\n"); write_stream(N, 99, 0, 1); rc = run(M, R, N, 0.0, 5, &rep);
    CHECK(rc == 1 && rep.quiescent_checked && !rep.quiescent_ok, "last field differs: Q FAIL");
    unlink(R); unlink(N); unlink(M);
    printf("\n%d passed, %d failed\n", g_pass, g_fail); printf(g_fail ? "%d TEST(S) FAILED\n" : "ALL TESTS PASSED\n", g_fail); return g_fail ? 1 : 0;
}
