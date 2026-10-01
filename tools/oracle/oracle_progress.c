/* oracle_progress.c - the Perceptual Oracle, Progress and the whole verdict (R0515). See oracle.h. */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* an AMROWS1 stream loaded whole: fields in order, index by position */
typedef struct { ao_field_t *f; uint32_t n; } ao_mem_t;
static int load_rows(const char *path, ao_mem_t *m)
{
    ao_rows_t r; uint32_t cap = 1024; int rc;
    m->f = NULL; m->n = 0;
    if (ao_rows_open(&r, path) != 0) return -1;
    m->f = (ao_field_t *)malloc(cap * sizeof *m->f);
    while ((rc = ao_rows_next(&r, &m->f[m->n])) == 1) { if (++m->n == cap) { cap *= 2; m->f = (ao_field_t *)realloc(m->f, cap * sizeof *m->f); } }
    ao_rows_close(&r);
    if (rc < 0) { free(m->f); m->f = NULL; return -1; }
    return 0;
}
static int rows_equal(const ao_field_t *a, const ao_field_t *b)
{
    return a->lines == b->lines && memcmp(a->row, b->row, (size_t)a->lines * sizeof(uint64_t)) == 0;
}
static int32_t find_in(const ao_mem_t *m, uint32_t field) { uint32_t i; for (i = 0; i < m->n; i++) if (m->f[i].field == field) return (int32_t)i; return -1; }

static int load_anchors(const char *manifest, ao_stage_t *st, unsigned cap)
{
    FILE *f = fopen(manifest, "r"); char line[512]; unsigned n = 0;
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) { char nm[64]; unsigned fld; if (line[0] == 'S' && line[1] == ' ' && sscanf(line, "S %63s %u", nm, &fld) == 2 && n < cap) { strcpy(st[n].name, nm); st[n].ref_field = fld; n++; } }
    fclose(f); return (int)n;
}

int ao_frames_run_range(const char *ref_path, const char *new_path, const char *events_path,
                        int32_t drift, uint32_t start_field, uint32_t count, FILE *out, ao_frames_report_t *rep)
{
    ao_rows_t R, N; static ao_field_t fr, fn; static ao_event_rec_t recs[AO_MAX_TOTAL]; int nrec = 0, ri = 0; int32_t k; uint32_t done = 0;
    memset(rep, 0, sizeof *rep); rep->drift = (uint32_t)drift;
    if (ao_rows_open(&R, ref_path) != 0 || ao_rows_open(&N, new_path) != 0) { fprintf(out, "ORACLE error: cannot read rows\n"); return 2; }
    if (events_path) { nrec = ao_events_load(events_path, recs, AO_MAX_TOTAL); if (nrec < 0) { fprintf(out, "ORACLE error: events\n"); return 2; } }
    /* position: ref at start_field, new at start_field + drift */
    while (ao_rows_next(&R, &fr) == 1 && fr.field < start_field) { }
    for (k = 0; (int64_t)k < (int64_t)start_field + drift; k++) if (ao_rows_next(&N, &fn) != 1) break;
    if (fr.field != start_field) { ao_rows_close(&R); ao_rows_close(&N); return 2; }
    if (ao_rows_next(&N, &fn) != 1) { ao_rows_close(&R); ao_rows_close(&N); return 2; }
    for (;;) {
        ao_event_t ev[AO_MAX_EVENTS]; unsigned nev = 0; int v;
        while (ri < nrec && recs[ri].field < fr.field) ri++;
        { int j = ri; while (j < nrec && recs[j].field == fr.field && nev < AO_MAX_EVENTS) ev[nev++] = recs[j++].ev; }
        v = ao_compare_field(&fr, &fn, ev, nev, &rep->rows_differing, &rep->rows_admitted, &rep->rows_rejected);
        rep->fields_compared++;
        if (v == 0) rep->fields_exact++; else if (v == 1) rep->fields_admitted++; else { if (!rep->any_failed) { rep->any_failed = 1; rep->first_failed_field = fr.field; } rep->fields_failed++; }
        if (++done >= count) break;
        if (ao_rows_next(&R, &fr) != 1 || ao_rows_next(&N, &fn) != 1) break;
    }
    ao_rows_close(&R); ao_rows_close(&N);
    return rep->any_failed ? 1 : 0;
}

int ao_progress_run(const char *ref_manifest, const char *ref_rows, const char *new_rows, const char *events_path,
                    double epsilon, uint32_t quiescent, FILE *out, ao_progress_report_t *rep)
{
    ao_mem_t R, N; int ns; unsigned k; int32_t prev_drift = 0; uint32_t search_from = 0;
    memset(rep, 0, sizeof *rep);
    ns = load_anchors(ref_manifest, rep->stage, AO_MAX_STAGES);
    if (ns <= 0) { fprintf(out, "ORACLE progress error: no S anchors in %s\n", ref_manifest); return 2; }
    rep->nstages = (unsigned)ns;
    if (load_rows(ref_rows, &R) != 0 || load_rows(new_rows, &N) != 0) { fprintf(out, "ORACLE progress error: rows\n"); return 2; }
    fprintf(out, "# oracle progress v1: manifest=%s ref=%s new=%s epsilon=%g quiescent=%u\n", ref_manifest, ref_rows, new_rows, epsilon, quiescent);
    for (k = 0; k < rep->nstages; k++) {
        ao_stage_t *s = &rep->stage[k]; int32_t ri = find_in(&R, s->ref_field); uint32_t bound; int64_t lo, hi, i;
        bound = (uint32_t)ceil(epsilon * (double)(s->ref_field - rep->stage[0].ref_field)); s->bound = bound; s->reached = 0; s->new_field = 0; s->drift = 0;
        if (ri < 0) { fprintf(out, "S %s NOT-IN-REFERENCE-STREAM field %u\n", s->name, s->ref_field); rep->any_failed = 1; rep->stages_failed++; continue; }
        /* search window in the new stream (by position = field index): the expected position +- bound, never before the previous anchor */
        lo = (int64_t)s->ref_field + prev_drift - (int64_t)bound; if (lo < (int64_t)search_from) lo = search_from;
        hi = (int64_t)s->ref_field + prev_drift + (int64_t)bound; if (hi >= (int64_t)N.n) hi = (int64_t)N.n - 1;
        for (i = lo; i <= hi; i++) if (rows_equal(&R.f[ri], &N.f[i])) { s->reached = 1; s->new_field = N.f[i].field; s->drift = (int32_t)N.f[i].field - (int32_t)s->ref_field; break; }
        if (!s->reached) { fprintf(out, "S %s NOT REACHED: expected field %u%+d, bound %u, no field in %lld..%lld equals it\n", s->name, s->ref_field, (int)prev_drift, bound, (long long)lo, (long long)hi); rep->any_failed = 1; rep->stages_failed++; continue; }
        fprintf(out, "S %s ref %u new %u drift %+d bound %u %s\n", s->name, s->ref_field, s->new_field, (int)s->drift, bound, (uint32_t)abs(s->drift) <= bound ? "OK" : "OUT-OF-BOUND");
        if ((uint32_t)abs(s->drift) > bound) { rep->any_failed = 1; rep->stages_failed++; }
        prev_drift = s->drift; search_from = (uint32_t)(s->new_field + 1u);
    }
    /* Workbench's quiescence: the last `quiescent` fields of both streams identical row for row */
    if (quiescent) {
        uint32_t q; int ok = (R.n >= quiescent && N.n >= quiescent);
        for (q = 1; ok && q <= quiescent; q++) { const ao_field_t *a = &R.f[R.n - q], *b = &N.f[N.n - q]; if (!rows_equal(a, b) || !rows_equal(a, &R.f[R.n - 1])) ok = 0; }
        rep->quiescent_checked = 1; rep->quiescent_ok = ok;
        fprintf(out, "Q last %u fields quiescent and identical: %s\n", quiescent, ok ? "OK" : "FAIL");
        if (!ok) rep->any_failed = 1;
    }
    /* the frame rule per stage, at the stage's drift */
    { ao_frames_report_t fr; unsigned ns2 = rep->nstages;
      for (k = 0; k < ns2; k++) {
          ao_stage_t *s = &rep->stage[k]; uint32_t end = (k + 1 < ns2) ? rep->stage[k + 1].ref_field : (R.n ? R.f[R.n - 1].field + 1u : s->ref_field); uint32_t cnt; int rc;
          if (!s->reached || end <= s->ref_field) continue;
          cnt = end - s->ref_field;
          /* a next stage that starts EARLY within its bound takes that many fields off this stage in the
           * compared stream: those fields were never shown there - LOST to the drift, not failed rows */
          if (k + 1 < ns2 && rep->stage[k + 1].reached && rep->stage[k + 1].drift < s->drift) {
              uint32_t lost = (uint32_t)(s->drift - rep->stage[k + 1].drift); if (lost >= cnt) lost = cnt - 1u; cnt -= lost; rep->fields_lost += lost;
              fprintf(out, "F-STAGE %s: %u field(s) lost to the next stage's earlier start\n", s->name, lost); }
          rc = ao_frames_run_range(ref_rows, new_rows, events_path, s->drift, s->ref_field, cnt, out, &fr);
          rep->frames.fields_compared += fr.fields_compared; rep->frames.fields_exact += fr.fields_exact; rep->frames.fields_admitted += fr.fields_admitted; rep->frames.fields_failed += fr.fields_failed;
          rep->frames.rows_differing += fr.rows_differing; rep->frames.rows_admitted += fr.rows_admitted; rep->frames.rows_rejected += fr.rows_rejected;
          if (rc == 1) { rep->any_failed = 1; if (!rep->frames.any_failed) { rep->frames.any_failed = 1; rep->frames.first_failed_field = fr.first_failed_field; } }
          fprintf(out, "F-STAGE %s drift %+d fields %u exact %u admitted %u failed %u\n", s->name, (int)s->drift, fr.fields_compared, fr.fields_exact, fr.fields_admitted, fr.fields_failed);
      } }
    free(R.f); free(N.f);
    fprintf(out, "SUMMARY stages %u failed %u; frames fields %u exact %u admitted %u failed %u lost %u; quiescence %s\n", rep->nstages, rep->stages_failed, rep->frames.fields_compared, rep->frames.fields_exact, rep->frames.fields_admitted, rep->frames.fields_failed, rep->fields_lost, rep->quiescent_checked ? (rep->quiescent_ok ? "OK" : "FAIL") : "-");
    fprintf(out, "VERDICT %s\n", rep->any_failed ? "FAIL" : "PASS");
    return rep->any_failed ? 1 : 0;
}
