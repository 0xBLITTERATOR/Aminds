/*
 * am_paula.h - Paula's output process: the audio output stage (the volume
 * clamp, the side map, the mix and ADR-0045 Amendment A1's low-pass filter
 * with its state), fed by the TAP and RESET entries the bus process appends
 * to the line record, and the sample ring the bus delivers from (ADR-0067,
 * R0519, ratified 2026-10-03; Manifest v2.1 Sec 17.3).
 *
 * The channel state machines stay in the bus process (ADR-0063 D1 (4)); what
 * moved here is the stage that turns the four channels' output samples and
 * raw volumes into one stereo sample. The arithmetic is the Reference's,
 * moved and not rewritten (ADR-0067 D1).
 */
#ifndef AMINDS_AM_PAULA_H
#define AMINDS_AM_PAULA_H

#include <stdint.h>
#include "aminds/am_status.h"

/*
 * THE ENTRY LIST'S CAPACITY (ADR-0067 D2). A 227-clock record holds at most
 * four cadence clocks (ceil(227/64)); the RESET instruction takes 66 colour
 * clocks, so at most ceil(227/66) = 4 fall in one line; a machine reset adds
 * one. The bound is 4 + 4 + 1 = 9; the list holds 16. A full list raises the
 * record-overflow flag (R-DN1's rule: a status error, never a drop).
 */
#define AM_PA_ENTRY_CAP 16u
/*
 * THE SAMPLE RING'S DEPTH (ADR-0067 D3). Production and delivery alternate
 * per record, so at most one record's TAPs (four) are pending at any
 * delivery, eight on the error path (an hpos-0 failure between a close and
 * its delivery, then the next close). The ring holds 8.
 */
#define AM_PA_RING 8u

enum { AM_PA_KIND_TAP = 1u, AM_PA_KIND_RESET = 2u };

/* One entry of Paula's list in the line record: the eight raw values the
 * stage reads at a cadence clock (volumes unclamped), or a RESET (both
 * payloads zero). */
typedef struct am_pa_entry {
    uint8_t  kind;          /* AM_PA_KIND_TAP or AM_PA_KIND_RESET */
    uint8_t  hpos;
    int8_t   outsample[4];  /* aud_outsample[x] at the tap clock   */
    uint16_t vol[4];        /* aud_vol[x], raw, at the tap clock   */
} am_pa_entry_t;

/* One produced stereo sample with its stamps (R-PA1: inside the process). */
typedef struct am_pa_sample {
    uint64_t serial;
    uint32_t frame;
    uint16_t vpos;
    int16_t  left, right;
    uint8_t  hpos;
} am_pa_sample_t;

/* Paula's cursor: the record serial and the entry index next to process. */
typedef struct am_pa_cursor {
    uint64_t serial;
    uint16_t entry;
} am_pa_cursor_t;

typedef struct am_paula {
    /*
     * ADR-0045 A1's filter state, moved from am_chipset_t (ADR-0067 D1):
     * aud_flt_bq[side][section][0..3] = x1, x2, y1, y2 of the two biquads
     * (Butterworth Q = 0.618 and Q = 1.618); aud_flt_op[side][0..1] = x1, y1
     * of the real pole. Side 0 = LEFT, 1 = RIGHT, ADR-0045 D4's map. Fixed
     * point: coefficients Q30, state Q12 (A1.D4). Zeroed by am_paula_init
     * and by the processing of a RESET entry, which the bus appends where the
     * machine calls am_chipset_reset. Outside the barrier hash (ADR-0063
     * D2 (e), ADR-0067 D4).
     */
    int32_t  aud_flt_bq[2][2][4];
    int32_t  aud_flt_op[2][2];
    /* the sample ring: Paula owns the slots, the write index and the
     * overflow flag; the bus owns the read index (am_bus_t.paula_ring_r) */
    am_pa_sample_t ring[AM_PA_RING];
    uint64_t samples_produced;   /* monotonic: the ring's write count       */
    am_pa_cursor_t cursor;       /* never in the digest (ADR-0067 D4)        */
    uint32_t ring_w;             /* the next slot written                    */
    uint32_t ring_cap;           /* AM_PA_RING; smaller only under the test-only shrink */
    uint8_t  ring_overflow;      /* sticky: a TAP found no free slot          */
    uint8_t  initialized;
} am_paula_t;

struct am_den_record;

/* Zeroes the filter, sets the cursor to (serial 1, entry 0), empties the ring. */
am_status_t am_paula_init(am_paula_t *p);

/*
 * From the cursor, the record's Paula entries in order, up to `upto` entries:
 * TAP -> the Reference's stage arithmetic, the mix, the filter, the sample
 * into the ring (or stop before the entry - cursor unadvanced, filter
 * untouched, ring_overflow set, AM_ERROR_CAPACITY - when `free_slots` is
 * exhausted); RESET -> the filter zeroed, nothing else. A closed record whose
 * entries are all processed moves the cursor to the next serial. A record
 * behind the cursor is already processed (AM_OK, nothing done); a record
 * ahead of the cursor is refused (AM_ERROR_INVALID_ARGUMENT). Reads only
 * am_paula_t, the const record and its arguments (ADR-0063 D5, ADR-0067 D3).
 */
am_status_t am_paula_process(am_paula_t *p, const struct am_den_record *rec,
                             unsigned upto, unsigned free_slots);

/* The filter state of two instances equal (the determinism suites, ADR-0067 D5). */
int am_paula_state_equal(const am_paula_t *a, const am_paula_t *b);

/* The ring as the bus reads it: the free slots given the bus's read count,
 * and the sample at a read count (0 when none has been produced there). */
unsigned am_paula_ring_free(const am_paula_t *p, uint64_t read_index);
int am_paula_sample_at(const am_paula_t *p, uint64_t read_index, am_pa_sample_t *out);

/* The BUS's duties on the record's Paula list (ADR-0067 D2, D4): append an
 * entry to an open record (AM_ERROR_CAPACITY when the list is full, never a
 * drop; a RESET's payloads are stored as zero), and finalise pa_digest at the
 * record's close. */
am_status_t am_pa_record_append(struct am_den_record *rec, uint8_t kind, uint8_t hpos,
                                const int8_t *outsample4, const uint16_t *vol4);
void am_pa_record_close(struct am_den_record *rec);

/* ---- TEST ONLY (ADR-0067 D5): confined to tests/ and releases/ by
 * tests/check_bus_discipline.sh check (8). ---- */
/* A TAP or RESET appended outside the bus's call sites. */
am_status_t am_paula_test_append(struct am_den_record *rec, uint8_t kind, uint8_t hpos,
                                 const int8_t outsample[4], const uint16_t vol[4]);
/* A ring smaller than AM_PA_RING (1..AM_PA_RING), before any sample is produced. */
am_status_t am_paula_test_shrink_ring(am_paula_t *p, unsigned cap);

#endif
