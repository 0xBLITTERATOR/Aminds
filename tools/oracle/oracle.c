/* oracle.c - the Perceptual Oracle, frames (R0513). See oracle.h. */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>

int ao_rows_open(ao_rows_t *r, const char *path)
{
    char magic[8];
    r->f = fopen(path, "rb"); r->ok = 0;
    if (!r->f) return -1;
    if (fread(magic, 1, 8, r->f) != 8 || memcmp(magic, "AMROWS1\0", 8) != 0) { fclose(r->f); r->f = NULL; return -1; }
    r->ok = 1; return 0;
}
int ao_rows_next(ao_rows_t *r, ao_field_t *out)
{
    if (!r->f) return -1;
    if (fread(&out->field, 4, 1, r->f) != 1) return 0;
    if (fread(&out->lines, 2, 1, r->f) != 1 || out->lines > 320u) return -1;
    if (fread(out->row, 8, out->lines, r->f) != out->lines) return -1;
    return 1;
}
void ao_rows_close(ao_rows_t *r) { if (r->f) fclose(r->f); r->f = NULL; }

int ao_compare_field(const ao_field_t *ref, const ao_field_t *neu, const ao_event_t *ev, unsigned nev,
                     uint32_t *rows_differing, uint32_t *rows_admitted, uint32_t *rows_rejected)
{
    unsigned i, n = ref->lines < neu->lines ? ref->lines : neu->lines; unsigned diff = 0, adm = 0, rej = 0;
    unsigned char admit[320]; unsigned cap = 0; unsigned used = 0;
    memset(admit, 0, sizeof admit);
    for (i = 0; i < nev; i++) {           /* the admitted span of each event, and the cap */
        int lo = (int)ev[i].line - 1, hi = (int)ev[i].line + (int)ev[i].bound, k;
        cap += 1u + (unsigned)ev[i].bound + 1u;
        for (k = lo < 0 ? 0 : lo; k <= hi && k < 320; k++) admit[k] = 1u;
    }
    if (ref->lines != neu->lines) { rej += (ref->lines > neu->lines ? ref->lines - neu->lines : neu->lines - ref->lines); }
    for (i = 0; i < n; i++) {
        if (ref->row[i] == neu->row[i]) continue;
        diff++;
        if (admit[i] && used < cap) { adm++; used++; } else rej++;
    }
    *rows_differing += diff; *rows_admitted += adm; *rows_rejected += rej;
    return rej ? 2 : (diff ? 1 : 0);
}

int ao_events_load(const char *path, ao_event_rec_t *recs, int cap)
{
    FILE *f = fopen(path, "r"); char line[128]; int n = 0;
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) {
        unsigned fld, ln, bd;
        if (line[0] == '#' || line[0] == '\n') continue;
        if (sscanf(line, "F %u %u %u", &fld, &ln, &bd) != 3) { fclose(f); return -1; }
        if (n < cap) { recs[n].field = fld; recs[n].ev.line = (uint16_t)ln; recs[n].ev.bound = (uint16_t)bd; n++; }
    }
    fclose(f); return n;
}

static ao_event_rec_t g_recs[AO_MAX_TOTAL];

int ao_frames_run(const char *ref_path, const char *new_path, const char *events_path,
                  int32_t drift, uint32_t max_fields, FILE *out, ao_frames_report_t *rep)
{
    ao_rows_t R, N; static ao_field_t fr, fn; int nrec = 0, ri = 0; int32_t k;
    memset(rep, 0, sizeof *rep); rep->drift = (uint32_t)drift;
    if (ao_rows_open(&R, ref_path) != 0) { fprintf(out, "ORACLE error: cannot read reference rows %s\n", ref_path); return 2; }
    if (ao_rows_open(&N, new_path) != 0) { fprintf(out, "ORACLE error: cannot read compared rows %s\n", new_path); ao_rows_close(&R); return 2; }
    if (events_path) { nrec = ao_events_load(events_path, g_recs, AO_MAX_TOTAL); if (nrec < 0) { fprintf(out, "ORACLE error: events file %s\n", events_path); return 2; } }
    /* pairing: new field (ref.field + drift). Skip the leading fields of whichever stream is behind. */
    for (k = 0; k < drift; k++) if (ao_rows_next(&N, &fn) != 1) break;
    for (k = 0; k < -drift; k++) if (ao_rows_next(&R, &fr) != 1) break;
    fprintf(out, "# oracle frames v1: ref=%s new=%s events=%s drift=%d\n", ref_path, new_path, events_path ? events_path : "-", (int)drift);
    while (rep->fields_compared < max_fields) {
        int a = ao_rows_next(&R, &fr), b = ao_rows_next(&N, &fn); ao_event_t ev[AO_MAX_EVENTS]; unsigned nev = 0; int v;
        if (a != 1 || b != 1) break;
        while (ri < nrec && g_recs[ri].field < fr.field) ri++;
        { int j = ri; while (j < nrec && g_recs[j].field == fr.field && nev < AO_MAX_EVENTS) ev[nev++] = g_recs[j++].ev; }
        v = ao_compare_field(&fr, &fn, ev, nev, &rep->rows_differing, &rep->rows_admitted, &rep->rows_rejected);
        rep->fields_compared++;
        if (v == 0) rep->fields_exact++;
        else if (v == 1) { rep->fields_admitted++; fprintf(out, "F %u ADMITTED events=%u\n", fr.field, nev); }
        else { if (!rep->any_failed) { rep->any_failed = 1; rep->first_failed_field = fr.field; } rep->fields_failed++; if (rep->fields_failed <= 20) fprintf(out, "F %u FAIL\n", fr.field); }
    }
    ao_rows_close(&R); ao_rows_close(&N);
    fprintf(out, "SUMMARY fields %u exact %u admitted %u failed %u rows differing %u admitted %u rejected %u\n",
            rep->fields_compared, rep->fields_exact, rep->fields_admitted, rep->fields_failed, rep->rows_differing, rep->rows_admitted, rep->rows_rejected);
    fprintf(out, "VERDICT %s\n", rep->any_failed ? "FAIL" : (rep->fields_compared ? "PASS" : "EMPTY"));
    return rep->any_failed ? 1 : (rep->fields_compared ? 0 : 2);
}
