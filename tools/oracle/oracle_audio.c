/* oracle_audio.c - the Perceptual Oracle, audio (R0514). See oracle.h. */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* 1/12-octave band edges from 100 Hz: f_k = 100 * 2^(k/12), 96 bands reach 100*2^8 = 25.6 kHz (the last bands above 20 kHz are empty at this rate) */
static double band_lo(int k) { return 100.0 * pow(2.0, k / 12.0); }

void ao_band_spectrum(const int16_t *lr, uint32_t n, double *bands_db)
{
    /* mono = (L+R)/2, Hann window, naive DFT on the band-relevant bins only */
    static double x[4096]; double acc[AO_AUDIO_BANDS]; uint32_t i; int k;
    if (n > 4096u) n = 4096u;
    for (i = 0; i < n; i++) { double w = 0.5 - 0.5 * cos(2.0 * M_PI * (double)i / (double)(n ? n : 1)); x[i] = w * 0.5 * ((double)lr[2 * i] + (double)lr[2 * i + 1]) / 32768.0; }
    for (k = 0; k < AO_AUDIO_BANDS; k++) acc[k] = 0.0;
    {   /* bins b: f = b * rate / n; sum power into bands */
        double binhz = AO_TAP_HZ / (double)(n ? n : 1); uint32_t b, bmax = (uint32_t)(20000.0 / binhz);
        for (b = 1; b <= bmax && b < n / 2u; b++) {
            double f = b * binhz, re = 0, im = 0; int kb;
            if (f < 100.0) continue;
            kb = (int)floor(12.0 * log2(f / 100.0)); if (kb < 0 || kb >= AO_AUDIO_BANDS) continue;
            for (i = 0; i < n; i++) { double a = 2.0 * M_PI * (double)b * (double)i / (double)n; re += x[i] * cos(a); im -= x[i] * sin(a); }
            acc[kb] += (re * re + im * im) / ((double)n * (double)n);
        }
    }
    for (k = 0; k < AO_AUDIO_BANDS; k++) bands_db[k] = acc[k] > 0.0 ? 10.0 * log10(acc[k]) : -200.0;
}

typedef struct { uint32_t field; uint16_t line; } ao_aev_t;
static ao_aev_t g_aev[AO_MAX_TOTAL];
static int load_audio_events(const char *path, ao_aev_t *recs, int cap)
{
    FILE *f = fopen(path, "r"); char line[128]; int n = 0;
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) { unsigned fld, ln; if (line[0] == '#' || line[0] == '\n') continue; if (sscanf(line, "A %u %u", &fld, &ln) == 2 && n < cap) { recs[n].field = fld; recs[n].line = (uint16_t)ln; n++; } }
    fclose(f); return n;
}
static int load_counts(const char *manifest, uint32_t *counts, uint32_t cap, uint16_t *lines)
{
    FILE *f = fopen(manifest, "r"); char line[512]; uint32_t n = 0;
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) { unsigned fld, smp, ln; char a[32], b[32]; if (line[0] != 'F' || line[1] != ' ') continue; if (sscanf(line, "F %u %31s %31s %u %u", &fld, a, b, &smp, &ln) == 5 && n < cap) { counts[n] = smp; lines[n] = (uint16_t)ln; n++; } }
    fclose(f); return (int)n;
}
static uint32_t g_counts[20000]; static uint16_t g_lines[20000];

int ao_audio_run(const char *ref_pcm, const char *new_pcm, const char *ref_manifest, const char *events_path,
                 double tol_db, double floor_dbfs, int spectral, uint32_t max_fields, FILE *out, ao_audio_report_t *rep)
{
    FILE *fr, *fn; int nf, naev = 0, ai = 0; uint32_t fld; static int16_t br[2 * 4096], bn[2 * 4096]; static double sr[AO_AUDIO_BANDS], sn[AO_AUDIO_BANDS];
    memset(rep, 0, sizeof *rep); rep->worst_band_db = 0.0;
    nf = load_counts(ref_manifest, g_counts, 20000u, g_lines);
    if (nf <= 0) { fprintf(out, "ORACLE audio error: manifest %s has no F lines\n", ref_manifest); return 2; }
    fr = fopen(ref_pcm, "rb"); fn = fopen(new_pcm, "rb");
    if (!fr || !fn) { fprintf(out, "ORACLE audio error: cannot open streams\n"); if (fr) fclose(fr); if (fn) fclose(fn); return 2; }
    if (events_path) { naev = load_audio_events(events_path, g_aev, AO_MAX_TOTAL); if (naev < 0) { fprintf(out, "ORACLE audio error: events %s\n", events_path); fclose(fr); fclose(fn); return 2; } }
    fprintf(out, "# oracle audio v1: ref=%s new=%s manifest=%s events=%s tol_db=%.2f floor_dbfs=%.0f spectral=%d\n", ref_pcm, new_pcm, ref_manifest, events_path ? events_path : "-", tol_db, floor_dbfs, spectral);
    for (fld = 0; fld < (uint32_t)nf && fld < max_fields; fld++) {
        uint32_t n = g_counts[fld], i, diff = 0, adm = 0, rej = 0; int failed = 0; uint16_t lines = g_lines[fld] ? g_lines[fld] : 312u;
        if (n > 4096u) { fprintf(out, "ORACLE audio error: field %u has %u samples\n", fld, n); break; }
        if (fread(br, 4, n, fr) != n || fread(bn, 4, n, fn) != n) { fprintf(out, "ORACLE audio: streams end at field %u\n", fld); break; }
        /* admitted sample windows from events: lines [line, line+1] of this field */
        while (ai < naev && g_aev[ai].field < fld) ai++;
        for (i = 0; i < n; i++) {
            if (br[2 * i] == bn[2 * i] && br[2 * i + 1] == bn[2 * i + 1]) continue;
            diff++;
            { int ok = 0, j = ai; double line_of = (double)i * (double)lines / (double)n;
              while (j < naev && g_aev[j].field == fld) { if (line_of >= (double)g_aev[j].line && line_of < (double)g_aev[j].line + 2.0) { ok = 1; break; } j++; }
              if (ok) adm++; else rej++; }
        }
        rep->samples_compared += n; rep->samples_differing += diff; rep->samples_admitted += adm; rep->samples_rejected += rej;
        if (rej) { failed = 1; rep->fields_failed_exact++; if (rep->fields_failed_exact <= 10) fprintf(out, "A %u FAIL exact: %u samples rejected\n", fld, rej); }
        else if (diff) rep->fields_admitted++; else rep->fields_exact++;
        if (spectral) {
            int k; double worst = 0.0, worst_hz = 0.0;
            ao_band_spectrum(br, n, sr); ao_band_spectrum(bn, n, sn);
            for (k = 0; k < AO_AUDIO_BANDS; k++) {
                double a = sr[k], b = sn[k], d;
                if (a < floor_dbfs && b < floor_dbfs) continue;
                if (a < floor_dbfs) { a = floor_dbfs; }
                if (b < floor_dbfs) { b = floor_dbfs; }
                d = fabs(a - b); if (d > worst) { worst = d; worst_hz = band_lo(k); }
            }
            if (worst > rep->worst_band_db) { rep->worst_band_db = worst; rep->worst_field = fld; rep->worst_band_hz = worst_hz; }
            if (worst > tol_db) { rep->fields_failed_spectral++; failed = 1; if (rep->fields_failed_spectral <= 10) fprintf(out, "A %u FAIL spectral: %.2f dB at %.0f Hz\n", fld, worst, worst_hz); }
        }
        if (failed) rep->any_failed = 1;
        rep->fields++;
    }
    fclose(fr); fclose(fn);
    fprintf(out, "SUMMARY fields %u exact %u admitted %u failed_exact %u failed_spectral %u samples %llu differing %llu admitted %llu rejected %llu worst_band %.2f dB (field %u, %.0f Hz)\n",
            rep->fields, rep->fields_exact, rep->fields_admitted, rep->fields_failed_exact, rep->fields_failed_spectral,
            (unsigned long long)rep->samples_compared, (unsigned long long)rep->samples_differing, (unsigned long long)rep->samples_admitted, (unsigned long long)rep->samples_rejected,
            rep->worst_band_db, rep->worst_field, rep->worst_band_hz);
    fprintf(out, "VERDICT %s\n", rep->any_failed ? "FAIL" : (rep->fields ? "PASS" : "EMPTY"));
    return rep->any_failed ? 1 : (rep->fields ? 0 : 2);
}
