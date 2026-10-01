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
