/*
 * am_denise.h - Denise's process: the per-clock line record, the private
 * register image replayed one line behind, the collision delta, the row
 * ring (ADR-0066, R0518, ratified 2026-10-03; Manifest v2.1 §17.3).
 */
#ifndef AMINDS_AM_DENISE_H
#define AMINDS_AM_DENISE_H

#include <stdint.h>
#include <stddef.h>
#include "aminds/am_status.h"
#include "aminds/am_chipset.h"   /* am_display_line_t, the register selects */
#include "aminds/am_paula.h"     /* R0519: am_pa_entry_t, Paula's list in the record */

#define AM_DEN_PERIODS   912u
#define AM_DEN_REG_CAP   256u    /* 227 slot-bound + 29 headroom (ADR-0066 D1, R-DN1) */
#define AM_DEN_LAND_CAP  64u     /* the fetch-cell bound (49 in a hires line)       */
#define AM_DEN_ENTRY_CAP (AM_DEN_REG_CAP + AM_DEN_LAND_CAP)
#define AM_DEN_WORDS_CAP (AM_DEN_REG_CAP + AM_DEN_LAND_CAP)
#define AM_DEN_RING      2u      /* host: the replay and the hook share one clock  */
_Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u, "the free-running ring counters index ring[i % AM_DEN_RING]: a power of two keeps the slot continuous across the 2^32 wrap (ADR-0066 A1.D2)");

enum { AM_DEN_PHASE_ENGINE = 0u, AM_DEN_PHASE_TICK = 1u, AM_DEN_PHASE_CPU = 2u };
enum { AM_DEN_KIND_REG = 0u, AM_DEN_KIND_LANDING = 1u, AM_DEN_KIND_RESET_INSTR = 2u, AM_DEN_KIND_RESET_MACHINE = 3u };

/* The order key (serial, hpos, phase): a plain integer, so "later" is ">". */
typedef uint64_t am_den_key_t;
#define AM_DEN_KEY(serial, hpos, phase) ((((am_den_key_t)(serial)) << 16) | (((am_den_key_t)(hpos) & 0xFFu) << 8) | ((am_den_key_t)(phase) & 0xFu))

typedef struct am_den_entry {
    uint8_t  hpos;
    uint8_t  phase;    /* ENGINE or CPU                                */
    uint8_t  kind;     /* REG, LANDING, RESET_INSTR, RESET_MACHINE      */
    uint8_t  select;   /* AM_CHIPSET_CUSTOM_* for REG                   */
    uint16_t value;
    uint16_t words;    /* index into am_den_record_t.words, or 0xFFFF   */
} am_den_entry_t;

typedef struct am_den_record {
    uint64_t serial;
    uint32_t frame;
    uint16_t vpos;
    uint8_t  first_hpos;   /* 1 for the line that starts at the timing's origin */
    uint8_t  closed;
    uint8_t  reset_only;
    uint16_t n;            /* entries, in append (= key) order               */
    uint16_t n_reg;        /* REG + RESET entries, bounded by AM_DEN_REG_CAP */
    uint16_t n_land;       /* LANDING entries, bounded by AM_DEN_LAND_CAP    */
    uint16_t n_words;
    uint64_t digest;          /* FNV-1a over the entries by named field, at close  */
    uint64_t pa_digest;       /* R0519 (ADR-0067 D4): Paula's list, finalised by the bus at every close */
    am_den_entry_t e[AM_DEN_ENTRY_CAP];
    uint16_t words[AM_DEN_WORDS_CAP][6];
    /* R0519 (ADR-0067 D2): Paula's entry list, a second list in the same
     * record - TAP at every cadence clock, RESET at the machine's two calls
     * of am_chipset_reset; cleared by am_den_record_open */
    uint16_t pa_n;
    am_pa_entry_t pa[AM_PA_ENTRY_CAP];
} am_den_record_t;

typedef struct am_den_row {
    uint16_t units;
    uint16_t vpos;
    uint32_t frame;
    uint64_t serial;
    /* R0532 A2.D1: 16-byte aligned so that the board's memcpy takes its 16-byte ldp/stp path; a performance contract, not a semantic one (R-ROW-ALIGN) */
    _Alignas(16) uint16_t colour[AM_DEN_PERIODS];
    _Alignas(16) uint8_t  code[AM_DEN_PERIODS];
    _Alignas(16) uint8_t  spr[AM_DEN_PERIODS];
    uint8_t  flags;              /* R0528 (ADR-0072 D7): bit 0 = a RESET instruction executed in this line; written only by the replay */
} am_den_row_t;

typedef struct am_denise {
    int initialized;
    /* --- the private image of Denise's inputs (ADR-0066 D2) --- */
    uint16_t bplcon0, bplcon1, bplcon2;
    uint16_t diwstrt, diwstop;
    uint16_t colour[32];
    uint16_t clxcon;
    uint16_t spr_pos[8], spr_ctl[8], spr_data[8], spr_datb[8];
    uint8_t  spr_armed[8];
    /* --- own state, the Reference's fields by name --- */
    uint64_t den_hist[6];
    uint8_t  clx_cpf_lut[64];
    uint8_t  clx_sp_lut[256];
    uint16_t den_sr[6];
    uint16_t den_hold;
    uint16_t den_line_vpos;
    uint16_t den_units;
    uint16_t den_done_vpos;      /* den_tick(0)'s rotation bookkeeping, as in the Reference */
    uint16_t den_done_units;
    /* R0532 A2.D1: 16-byte aligned so that the board's memcpy takes its 16-byte ldp/stp path; a performance contract, not a semantic one (R-ROW-ALIGN) */
    _Alignas(16) uint16_t den_line[2][AM_DEN_PERIODS];
    _Alignas(16) uint8_t  den_code[2][AM_DEN_PERIODS];
    _Alignas(16) uint8_t  den_spr[2][AM_DEN_PERIODS];
    uint8_t  den_sr_left;
    uint8_t  den_out;
    uint8_t  den_cur;
    uint8_t  den_pf_quiet;
    uint8_t  den_spr_quiet;
    uint16_t spr_sr_a[8], spr_sr_b[8];
    uint8_t  spr_sr_left[8];
    uint8_t  spr_out[8];
    /* --- collisions: the working delta and the two accumulators (D4) --- */
    am_den_key_t cur_key;        /* the key of the clock under replay (TICK phase) */
    uint16_t clx_work;  am_den_key_t work_key[16];
    uint16_t clx_due;   am_den_key_t due_key[16];
    uint16_t clx_last;  am_den_key_t last_key[16]; uint64_t last_serial;
    uint64_t replayed_serial;    /* the last serial whose replay (or reset-only processing) ended */
    /* --- the row ring (D3): Denise owns the slots and the write index --- */
    am_den_row_t ring[AM_DEN_RING];
    unsigned ring_w;             /* rows produced, free-running: written only by the replay */
    unsigned ring_r;             /* rows released, free-running: the bus's read index (its single owner,
                                  * A1.D2 (a)); written only by the release function, which only am_bus.c calls */
    uint64_t rows_produced, rows_dropped;
    uint8_t  ring_overflow;      /* sticky, Denise-owned, zeroed by init only: a full ring at a replay (A1.D2 (d)) */
    /* R0528 (ADR-0072 D7), R-0069-STAMP: the replay's LATCH - a RESET_INSTR entry was applied in the record under replay.
     * Set by den_apply_entry (RESET_INSTR only, not RESET_MACHINE), copied into the row, cleared at the replay's end whether
     * or not a row was produced; NOT reset by am_denise_reset (a RESET entry calls that in the middle of a replay, like the
     * cursor below). Not hashed: output, not state. */
    uint8_t  reset_instr_seen;
    /* --- the TEST-ONLY continuation's cursor (A1.D1 (b)): keyed by the record's serial, outside
     * the record; cont_serial == 0 means none; not cleared by am_denise_reset --- */
    uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;
} am_denise_t;

/* R0532 A2.D1 (R-ROW-ALIGN): the declarations above are a performance contract, and a member added or reordered so that one of
 * them stops being 16-aligned is SILENT (the compiler then takes a slower tier of memcpy). These asserts make it loud. The
 * _Alignof pair is what kills a weaker declaration (_Alignas(8)): every offset below is a multiple of 16 for the 8-byte
 * declarations too, by coincidence of the member sizes, so only the type's own alignment tells them apart. */
_Static_assert(offsetof(am_den_row_t, colour) % 16u == 0u && offsetof(am_den_row_t, code) % 16u == 0u &&
               offsetof(am_den_row_t, spr) % 16u == 0u, "R0532 A2.D1: am_den_row_t's three arrays must stay 16-byte aligned (R-ROW-ALIGN)");
_Static_assert(offsetof(am_denise_t, den_line) % 16u == 0u && offsetof(am_denise_t, den_code) % 16u == 0u &&
               offsetof(am_denise_t, den_spr) % 16u == 0u, "R0532 A2.D1: Denise's three line buffers must stay 16-byte aligned (R-ROW-ALIGN)");
_Static_assert(sizeof(am_den_row_t) % 16u == 0u && sizeof(((am_denise_t *)0)->den_line[0]) % 16u == 0u &&
               sizeof(((am_denise_t *)0)->den_code[0]) % 16u == 0u && sizeof(((am_denise_t *)0)->den_spr[0]) % 16u == 0u,
               "R0532 A2.D1: the ring's stride and the line buffers' half-stride must be multiples of 16, or the second half is not aligned (R-ROW-ALIGN)");
_Static_assert(_Alignof(am_den_row_t) % 16u == 0u && _Alignof(am_denise_t) % 16u == 0u,
               "R0532 A2.D1: the types' own alignment must be 16 (R-ROW-ALIGN; kills an _Alignas(8) declaration)");

/* The vertical window, one spelling for Agnus's fetch gate and Denise (ADR-0066 D2, check 6). */
static inline int am_den_vertical_open(uint16_t diwstrt, uint16_t diwstop, uint16_t vpos)
{
    uint16_t vstart = (uint16_t)((diwstrt >> 8) & 0x00FFu);
    uint16_t vstop = (uint16_t)((diwstop >> 8) & 0x00FFu);
    vstop = (uint16_t)(vstop | (uint16_t)(((~(diwstop >> 15)) & 1u) << 8));
    return vpos >= vstart && vpos < vstop;
}

/* records */
void am_den_record_open(am_den_record_t *rec, uint64_t serial, uint32_t frame, uint16_t vpos, uint8_t first_hpos);
am_status_t am_den_record_append(am_den_record_t *rec, uint8_t hpos, uint8_t phase, uint8_t kind, uint8_t select, uint16_t value, const uint16_t *words6);
void am_den_record_close(am_den_record_t *rec);
int am_den_input_select(uint8_t reg);   /* the whitelist (ADR-0054 D1 + ADR-0066 D1) */

/* the process */
am_status_t am_denise_init(am_denise_t *den);
void am_denise_reset(am_denise_t *den);           /* every field but the ring, its indices and flag, and the continuation's cursor */
am_status_t am_denise_replay(am_denise_t *den, const am_den_record_t *rec);   /* a closed record: the rest of its clocks, the row into the ring, the fold */
am_status_t am_denise_continue(am_denise_t *den, const am_den_record_t *rec, unsigned upto_hpos); /* TEST ONLY: replay the open record up to a clock, never twice */
void am_denise_process_reset_only(am_denise_t *den, const am_den_record_t *rec);
/* the merge takes due, plus last if last_serial <= upto_serial; returns the pre-filter mask and per-bit keys
 * (R0520, ADR-0068 D1: called at the boundary - the step's on the host schedule - not at the barrier) */
uint16_t am_denise_take_merge(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16]);
/* the bus delivers rows in serial order (A1.D2): peek writes nothing and returns the oldest
 * undelivered row's borrowed pointers (0 if none); the slot is the sink's until release; release is
 * the only writer of ring_r and a no-op on an empty ring */
int am_denise_ring_peek(const am_denise_t *den, am_display_line_t *out);
void am_denise_ring_release(am_denise_t *den);
/* TEST ONLY: the newest produced row, whether or not it was released */
int am_denise_last_row(const am_denise_t *den, am_display_line_t *out);

#endif
