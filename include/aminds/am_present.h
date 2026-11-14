/*
 * R0528 (ADR-0072) - THE PRESENTATION LOG: the caller-owned hand-off between
 * the bus's delivery points and the sinks.
 *
 * WHAT IT IS. A machine given a log (am_machine_present_start) does not call
 * its display and audio sinks inside enter_one_cck. The bus APPENDS: each row
 * Denise produced (the colour words, copied; `code` and `sprites` are not
 * carried - no sink reads them) and each sample Paula's output process produced
 * (by value). The DRAIN, am_bus_present, calls the sinks from the log, in log
 * order - all samples, then all rows, each row's on_frame immediately after its
 * on_line when the row is the field's marker - at the end of every successful
 * am_machine_step, the end of am_machine_reset and the attach and detach of
 * either sink; and ONCE inside the clock when a ring is full (E-PRES-FULL, the
 * one named exception to "no sink runs in the bus's clock"; ADR-0072 D5).
 *
 * WHO WRITES WHAT (ADR-0072 D1; tests/check_component_observation.sh R17).
 * The producer (bus_pres_push_row, bus_pres_push_sample, bus_pres_make_room)
 * owns row_w, smp_w, the slots it fills, row_peak, smp_peak and inline_drains;
 * the drain (am_bus_present) owns row_r, smp_r, draining, field_lace and
 * field_lof; the attach (am_bus_present_start) zeroes the whole log;
 * am_bus_present_window owns win_line0, win_lines, win_per0 and win_pers. No word has
 * two writers and no counter ever rewinds. The counters are free-running 32-bit
 * words, so the capacities are powers of two (the slot stays continuous across
 * the 2^32 wrap).
 *
 * THE COPY RANGE (ADR-0072 A1). With a copy range declared (am_machine_present_window), colour[] is valid only for the declared periods of a row whose vpos lies in the declared lines; every other word of colour[], and all of it for a row outside the declared lines, is unspecified (the slot's earlier content). A machine with no range declared delivers the whole row.
 *
 * WHAT THE HAL MAY READ (ADR-0072 D6, the §14.2 reading Francesco ratified):
 * field_lace and field_lof (the parity of the field whose marker the drain is
 * delivering, set immediately before on_frame) and the three instrument words
 * the status line prints (inline_drains, row_peak, smp_peak). Nothing else.
 *
 * THE FIELD'S PARITY. The marker row carries lace/lof as the timing's flops
 * stand after the wrap tick - the NEW field's, what the board's governor read
 * at the end of the step (equal unless a LACE write falls between the wrap and
 * the step's end: ADR-0072 D6). Every other row's two bytes are zero.
 *
 * The log is STATIC STORAGE in the driver: it is about 1.94 MB since R0555 (1,024 rows; was 0.96 MB), and the machine
 * object cannot hold it (the tests' frame limit, ADR-0072 Context 7).
 */
#ifndef AMINDS_AM_PRESENT_H
#define AMINDS_AM_PRESENT_H

#include <stdint.h>
#include <stddef.h>
#ifndef AM_PRES_ROWS                      /* test-only override (T-FULL builds 64); the shipped value is 1,024 (R0555, ADR-0085 D4.7) */
#define AM_PRES_ROWS           1024u      /* a power of two above D4.7's bound of 857 rows under Denise behind by the queue (ADR-0072 D5 as
                                           * amended by ADR-0085 Amends row 8; was 512, twice the acceptance set's peak of 229) */
#endif
#define AM_PRES_MARKS          2048u      /* R0555 (ADR-0085 D4.1, D4.8): the mark ring, a power of two >= 4 P + 7 = 1,031 (asserted in am_bus.c) */
#define AM_PRES_SAMPLES        4096u      /* a power of two: the device ring's depth (am_audio_rpi4.h:54-55) */
_Static_assert((AM_PRES_ROWS & (AM_PRES_ROWS - 1u)) == 0u, "the counters are free-running: a power of two keeps the slot continuous across the 2^32 wrap");
_Static_assert((AM_PRES_SAMPLES & (AM_PRES_SAMPLES - 1u)) == 0u, "likewise");
_Static_assert((AM_PRES_MARKS & (AM_PRES_MARKS - 1u)) == 0u, "likewise (R0555, ADR-0085 D4.1)");
#define AM_PRES_F_END_OF_FIELD    1u      /* the marker: HEAD's on_frame guard held at the append */
#define AM_PRES_F_RESET_LINE      2u      /* a RESET instruction executed in this line (D7) */
typedef struct am_pres_row {
    uint64_t serial;
    uint32_t frame;
    uint16_t vpos, units;
    uint8_t  lace, lof;                   /* the marker's only: the new field's flops, as they stand after the wrap tick; zero in every other row */
    uint8_t  flags, pad;
    /* R0532 A2.D1: 16-byte aligned so that the board's memcpy takes its 16-byte ldp/stp path; a performance contract, not a semantic one (R-ROW-ALIGN) */
    _Alignas(16) uint16_t colour[912];
} am_pres_row_t;
typedef struct am_pres_sample { int16_t left, right; } am_pres_sample_t;
/* R0555 (ADR-0085 D4.1): a step-group's mark - the step's last close (den_serial - 1) and the samples logged by its end */
typedef struct am_pres_mark { uint64_t close; uint32_t smp; uint32_t pad; } am_pres_mark_t;
typedef struct am_present_log {
    am_pres_row_t    rows[AM_PRES_ROWS];
    am_pres_sample_t smp[AM_PRES_SAMPLES];
    uint32_t row_w, smp_w;                /* the producer's: written only by bus_pres_push_row / bus_pres_push_sample */
    uint32_t row_r, smp_r;                /* the drain's: written only by am_bus_present */
    uint32_t row_peak, smp_peak;          /* the producer's: the highest fill seen (instrument) */
    uint64_t inline_drains;               /* the producer's: bus_pres_make_room only */
    uint8_t  draining;                    /* the drain's */
    uint8_t  field_lace, field_lof;       /* the drain's: the marker's parity, set immediately before on_frame */
    uint16_t win_line0, win_lines, win_per0, win_pers;   /* the declared copy range (ADR-0072 A1.D1): written only by am_bus_present_window;
                                                            win_pers == 0: none declared, the whole row of every line */
    /* R0555 (ADR-0085 D4.1, RATIFIED 2026-11-09): THE DRAIN BEHIND DENISE's words, used only while a cores machine is started (D4.2).
     * Writers (ADR-0072 D1's rule kept: one writer each, no counter rewinds): marks' slots, mk_w, mk_last, mk_so - the producer's push,
     * am_bus_present_mark; mk_r, hold_at - am_bus_present; pulled - am_bus_deliver_rows (acquire of replayed_serial before its first peek);
     * entry_epoch - am_bus_pres_entry alone (the seven entry points, after their refusals); inline_req - bus_pres_make_room, set and
     * cleared around its call of am_bus_present; in_adv - am_machine_line_advance, set after its refusals, cleared on every return. */
    am_pres_mark_t   marks[AM_PRES_MARKS];
    uint32_t mk_w, mk_r;                  /* free-running: the producer's, the drain's */
    uint64_t mk_last;                     /* the last pushed mark's close */
    uint8_t  mk_so;                       /* the last pushed mark is samples-only (its close equals the one before) */
    uint8_t  inline_req;                  /* 1 while bus_pres_make_room's call of am_bus_present runs: the inline drain (D4.7) */
    uint8_t  in_adv;                      /* 1 inside am_machine_line_advance: its steps do not advance entry_epoch (D4.5) */
    uint64_t pulled;                      /* replayed_serial as am_bus_deliver_rows last read it, before its first peek (D4.4 (i')) */
    uint64_t hold_at, entry_epoch;        /* held iff hold_at == entry_epoch (D4.5) */
} am_present_log_t;

/* R0532 A2.D1 (R-ROW-ALIGN): see am_denise.h. The log's slots are 16-aligned only if the log is, and the log's alignment comes
 * from this type (the board's g_pres_log is an object of it), so the type's own alignment is asserted. */
_Static_assert(offsetof(am_pres_row_t, colour) % 16u == 0u && sizeof(am_pres_row_t) % 16u == 0u,
               "R0532 A2.D1: the log row's colour array and the row stride must stay 16-byte aligned (R-ROW-ALIGN)");
_Static_assert(_Alignof(am_pres_row_t) % 16u == 0u && _Alignof(am_present_log_t) % 16u == 0u,
               "R0532 A2.D1: the log's own alignment must be 16 (R-ROW-ALIGN; kills an _Alignas(8) declaration)");

#endif /* AMINDS_AM_PRESENT_H */
