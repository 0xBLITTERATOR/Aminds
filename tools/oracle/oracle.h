/*
 * oracle.h - the Perceptual Oracle, frames (R0513; Manifest Sec 17.8).
 *
 * Compares two AMROWS1 streams (per-field, per-row FNV-1a 64 hashes of the
 * display output, as tools/refexport --rows writes them) field by field
 * under the frame rule: every row must equal the Reference's row, except a
 * row within the admitted span of an ESTIMATED-POSITION EVENT the compared
 * machine's own trace declares for that field - a CPU write or a blit
 * completion whose line the machine estimated - and only as many such rows
 * per field as the events admit (the per-frame cap: the sum over the
 * field's events of each event's span, 1 + its stated error bound in lines).
 * No events declared, no rows admitted: the Reference against itself must
 * then match row for row.
 */
#ifndef AMINDS_ORACLE_H
#define AMINDS_ORACLE_H
#include <stdio.h>
#include <stdint.h>

typedef struct { uint32_t field; uint16_t lines; uint64_t row[320]; } ao_field_t;

/* An AMROWS1 reader. Returns 1 when a field was read, 0 at end, -1 on a malformed stream. */
typedef struct { FILE *f; int ok; } ao_rows_t;
int ao_rows_open(ao_rows_t *r, const char *path);
int ao_rows_next(ao_rows_t *r, ao_field_t *out);
void ao_rows_close(ao_rows_t *r);

/* The compared machine's estimated-position events for one field:
 * `line` where the effect is estimated to land, `bound` its stated error in
 * lines (>= 0); the admitted span is rows line-1 .. line+bound, clipped. */
typedef struct { uint16_t line; uint16_t bound; } ao_event_t;
#define AO_MAX_EVENTS 512

typedef struct {
    uint32_t fields_compared, fields_exact, fields_admitted, fields_failed;
    uint32_t rows_differing, rows_admitted, rows_rejected;
    uint32_t first_failed_field; int any_failed;
    uint32_t drift;              /* pairing offset applied (new = ref + drift) */
} ao_frames_report_t;

/* Compares one field pair. Returns 0 exact, 1 differences all admitted, 2 failed. */
int ao_compare_field(const ao_field_t *ref, const ao_field_t *neu,
                     const ao_event_t *ev, unsigned nev,
                     uint32_t *rows_differing, uint32_t *rows_admitted, uint32_t *rows_rejected);

/* Reads an events file (text: "F <field> <line> <bound>" lines) into a per-field lookup.
 * Returns the number of events, or -1. Events are kept in memory (cap AO_MAX_TOTAL). */
#define AO_MAX_TOTAL 200000
typedef struct { uint32_t field; ao_event_t ev; } ao_event_rec_t;
int ao_events_load(const char *path, ao_event_rec_t *recs, int cap);

/* The whole comparison: two streams, optional events, a fixed drift (fields the
 * new stream is offset by; the Progress rule supplies it per stage - R0515),
 * a report, verdict lines to `out`. Returns 0 pass, 1 fail, 2 error. */
int ao_frames_run(const char *ref_path, const char *new_path, const char *events_path,
                  int32_t drift, uint32_t max_fields, FILE *out, ao_frames_report_t *rep);
#endif

/* ---- R0514: audio ------------------------------------------------------
 * Streams are s16le stereo at the Reference's tap rate (one mixed sample
 * per 64 colour clocks, 3,546,895 / 64 = 55,420.2 Hz). Fields are cut by
 * the per-field sample counts of a manifest (the `F` lines' 5th column).
 * EXACT rule: every sample equal, except samples inside the admitted window
 * of a declared audio-register write event (`A <field> <line>` in the
 * events file): the line of the write and the next - the one-line latency
 * of the scanline machine's CPU writes (Manifest Sec 17.3/17.8).
 * SPECTRAL rule: per field, Hann window, magnitude spectrum folded into
 * 1/12-octave bands from 100 Hz to 20 kHz; a band compares in dB where
 * either stream is above the floor; |delta| <= tol_db. */
typedef struct {
    uint32_t fields, fields_exact, fields_admitted, fields_failed_exact, fields_failed_spectral;
    uint64_t samples_compared, samples_differing, samples_admitted, samples_rejected;
    double worst_band_db; uint32_t worst_field; double worst_band_hz;
    int any_failed;
} ao_audio_report_t;
#define AO_TAP_HZ (3546895.0 / 64.0)
#define AO_AUDIO_BANDS 96
int ao_audio_run(const char *ref_pcm, const char *new_pcm, const char *ref_manifest,
                 const char *events_path, double tol_db, double floor_dbfs, int spectral,
                 uint32_t max_fields, FILE *out, ao_audio_report_t *rep);
/* exposed for the suite: the band spectrum of one field (dBFS per band, -200 when empty) */
void ao_band_spectrum(const int16_t *lr, uint32_t n, double *bands_db);

/* ---- R0515: Progress, and the whole verdict ----------------------------
 * The Reference's stage anchors (`S name field hash` in its manifest) are
 * looked for in the compared stream BY ROW IDENTITY: the first field at or
 * after the previous found anchor whose rows equal the Reference's anchor
 * field's rows. drift_k = found_k - A_k. Bound on |drift_k|:
 * ceil(epsilon * (A_k - A_0)) - epsilon the scanline machine's stated
 * relative error of its per-line time estimate (Manifest Sec 17.3), 0 for
 * the Reference and until the Scanline Skeleton derives its own. A stage not
 * found within the bound (searching A_k + drift_{k-1} - bound .. + bound) is
 * NOT REACHED: fail. Workbench adds quiescence: the last `quiescent` fields
 * of both streams identical, row for row and to each other.
 * Then the frame rule runs per stage segment at that stage's drift. */
#define AO_MAX_STAGES 64
typedef struct { char name[64]; uint32_t ref_field; uint32_t new_field; int32_t drift; uint32_t bound; int reached; } ao_stage_t;
typedef struct {
    ao_stage_t stage[AO_MAX_STAGES]; unsigned nstages;
    int any_failed; unsigned stages_failed;
    int quiescent_checked, quiescent_ok;
    uint32_t fields_lost;           /* fields the compared stream never showed, to an early next stage */
    ao_frames_report_t frames;      /* the per-stage frame comparison, summed */
} ao_progress_report_t;
int ao_frames_run_range(const char *ref_path, const char *new_path, const char *events_path,
                        int32_t drift, uint32_t start_field, uint32_t count, FILE *out, ao_frames_report_t *rep);
int ao_progress_run(const char *ref_manifest, const char *ref_rows, const char *new_rows, const char *events_path,
                    double epsilon, uint32_t quiescent, FILE *out, ao_progress_report_t *rep);
