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
#ifdef AM_CORES
#include <stdatomic.h>
#include "aminds/am_cores.h"     /* R0541 (ADR-0080): AM_DEN_POOL, the lock's functions */
#endif

#define AM_DEN_PERIODS   912u
#define AM_DEN_REG_CAP   256u    /* 227 slot-bound + 29 headroom (ADR-0066 D1, R-DN1) */
#define AM_DEN_LAND_CAP  64u     /* the fetch-cell bound (49 in a hires line)       */  /* R0565 (ADR-0026 A3): 50 at hires $18/$D8; 64 still covers it */
#define AM_DEN_ENTRY_CAP (AM_DEN_REG_CAP + AM_DEN_LAND_CAP)
#define AM_DEN_WORDS_CAP (AM_DEN_REG_CAP + AM_DEN_LAND_CAP)
#ifdef AM_CORES
/* R0541 (ADR-0080 D4.6, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the ring bound in its general form -
 * at most N - 1 rows produced and not released at any instant, so N + 1 = 257 rows never latch; the power-of-two assert below makes it
 * 512 (1,884,160 B), the assert untouched */
#define AM_DEN_RING      512u
#else
#define AM_DEN_RING      2u      /* host: the replay and the hook share one clock  */
#endif
_Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u, "the free-running ring counters index ring[i % AM_DEN_RING]: a power of two keeps the slot continuous across the 2^32 wrap (ADR-0066 A1.D2)");
#ifdef AM_CORES
_Static_assert(AM_DEN_RING >= AM_DEN_POOL + 1u, "R0541 (ADR-0080 D4.6): the ring holds N + 1 rows, N the record pool (the ring bound's general proof)");
#endif

/* R0551 (ADR-0037 Amendment A1, RATIFIED by Francesco 2026-11-02, "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì"): BPLCON1's scroll is a DELAYED
 * LOAD. A BPL1DAT landing queues a pending word; it is loaded into the serializers of plane parity P when its age, in hires periods from
 * the landing, equals 6 + 2*d_P modulo a whole word (C-DN10 as rewritten, C-DN11). The state replaces den_hist[6] IN PLACE (layout (a),
 * D7-A1): 48 bytes for 48 bytes, so no size and no later offset moves (sizeof(am_denise_t) 15,744 OFF / 1,892,992 ON, measured). */
#define AM_DEN_DL_DEPTH  3u   /* C-DN11: at most three words wait; a fourth landing discards the oldest (an invention, declared; D2-A1) */
#define AM_DEN_DL_OFFSET 6u   /* C-DN10 as rewritten: F-DN7's 1.5-colour-clock latency, the load's offset from the landing (D1-A1, D5-A1) */
#define AM_DEN_DL_STALE  68u  /* C-DN11: an entry is dropped at the end of the period in which its age is 68 = T_max (6 + 2*15) + W (32),
                               * the latest lores load of a word that missed its load point once (an invention, declared; D2-A1) */
typedef struct am_den_dl {
    uint16_t w[AM_DEN_DL_DEPTH][6];   /* the pending words, OLDEST FIRST: the six planes' words of one landing, plane 1 at index 0 */
    uint8_t  age[AM_DEN_DL_DEPTH];    /* hires periods since the landing (0 in the landing's first period); at most 68 when stored */
    uint8_t  pend[AM_DEN_DL_DEPTH];   /* bit P set = still pending for parity P (P 0: planes 1, 3, 5, PF1H; P 1: planes 2, 4, 6, PF2H) */
    uint8_t  n;                       /* entries queued, 0..AM_DEN_DL_DEPTH */
    uint8_t  left[2];                 /* bits left in parity P's serializers, 16 at that parity's load, 0 = dry (C-DN5) */
    uint8_t  pad[3];                  /* to den_hist's 48 bytes, so nothing after it moves; always 0 */
} am_den_dl_t;
_Static_assert(sizeof(am_den_dl_t) == 48u, "R0551 (ADR-0037 D7-A1, layout (a)): the pending-load state takes den_hist[6]'s 48 bytes exactly");

/* R0580 (ADR-0037 Amendment A3, C-DN14, D-A3.3 and D-A3.9, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/right_edge.txt
 * 1.5, RE-3.3): THE PICTURE LINE'S END AND START, in lores positions p of row v+1 - the one frame-dependent constant of the release. A period of
 * row v+1 whose p is below it takes line v's latched vertical state (the picture line ends at blanking, node004C, not at the counter's wrap),
 * and at the first period whose p equals it the picture line's gate den_pgate is cleared. VALUE 15: R0579's ratified blanking start
 * (ADR-0058 A5, BLANK_START_PERIOD 938, VA-1.1/VA-1.2) minus the row's 908 periods, halved: (938 - 908) / 2 (R0579's B1, the blanking band in the
 * picture's own frame). The candidates measured (specs 1.3): 15; 30 (node004C's colour clock $0F read in the model's hpos - the frame mix-up
 * R0579's B1 corrected; a decomposition build only, RE-11.5); 36 (vAmiga's $12, dissent). The machine cannot include the HAL's constant
 * (Manifest 14.3): R0580's check_picture_end_coupling.sh holds (BLANK_START_PERIOD - 908) / 2 equal to this (R-DIW-PICEND-COUPLING). Defined ONCE
 * in this tree (T-SPELL); the #ifndef admits the variant builds the specification names and nothing else: the tests run for B = 15, 30 and 36
 * (RE-3.5) and the decomposition build R-B30 (RE-11.5) - every shipped and verified library takes 15. */
#ifndef AM_DEN_PICTURE_END_P
#define AM_DEN_PICTURE_END_P 15u
#endif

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
#ifdef AM_CORES
    uint8_t  eof;          /* R0541 (ADR-0080 D7.1): the end-of-field mark, in the pad byte - bit 0 end of field (the beam at (0,0) at the
                            * line's close), bit 1 lace, bit 2 lof; stored by the bus at the close, cleared at open; NOT in the digest */
#endif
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
#ifdef AM_CORES
    uint8_t  eof;                /* R0541 (ADR-0080 D7.2): the record's mark, copied by the replay; in the tail padding (sizeof unchanged) */
#endif
} am_den_row_t;

#ifdef AM_CORES
/* R0541 (ADR-0080 D3.1, D3.3, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the cores layout. The private
 * image first (written by core 1; by core 0 only at init, in an S field and behind a drain), padded to a multiple of 128 by the cell that
 * follows; then cell D (core 1 writes; replayed_serial its LAST store of a replay, release), cell R (core 0 writes ring_r, release), cell A
 * (the accumulators under the collision lock, the named exception of one writer per cell: 3 x 128 B) and the ring, each 128-aligned and
 * a multiple of 128 bytes, so that no 64-byte line holds words of two owners (D3.3 (2); T-LAYOUT). Member names are the base's. */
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
    am_den_dl_t den_dl;          /* R0551 (ADR-0037 A1, D7-A1): replaces den_hist[6] in place; the Reference keeps den_hist unwritten (R-DNHIST-REF) */
    uint8_t  clx_cpf_lut[64];
    uint8_t  clx_sp_lut[256];
    uint16_t den_sr[6];
    uint16_t den_hold;
    uint16_t den_line_vpos;
    uint16_t den_units;
    uint16_t den_done_vpos;
    uint16_t den_done_units;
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
    am_den_key_t cur_key;
    uint16_t clx_work;  am_den_key_t work_key[16];   /* the working delta: the replay's alone */
    uint64_t rows_produced, rows_dropped;
    uint8_t  reset_instr_seen;
    uint8_t  lock_me;            /* the holder this core names when it takes the lock: 2 while the worker replays, 0 (= 1, core 0) otherwise */
    uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;
    /* --- R0580 (ADR-0037 A3, D-A3.2/D-A3.3/D-A3.9; ADR-0066 annotation N1, N3): Denise's own window state, four bytes, written only by the replay
     * (core 1), reset to 0 by am_denise_reset: den_hdiw the horizontal window flip-flop; den_vlast the vertical state at the last colour clock;
     * den_vprev line v's vertical state, taken at the row rotation; den_pgate the picture line's gate. In the private image's tail slack before
     * cell D (specs RE-8.4: 8,076 of 8,192 bytes used before them): sizeof(am_denise_t), every cell offset and every earlier member offset unchanged. */
    uint8_t  den_hdiw, den_vlast, den_vprev, den_pgate;
    /* --- cell D (D3.1): core 1 writes; core 0 reads with acquire --- */
    struct {
        _Alignas(128) _Atomic uint64_t replayed_serial;   /* the last serial replayed: the release store that ends every replay */
        _Atomic uint32_t ring_w;                          /* rows produced, free-running: release after the row */
        _Atomic uint8_t  ring_overflow;                   /* sticky: a full ring at a replay (A1.D2 (d)); read at the step's end (D4.7) */
    };
    /* --- cell R (D3.1): core 0 writes (am_denise_ring_release), core 1 reads in the overflow guard --- */
    struct {
        _Alignas(128) _Atomic uint32_t ring_r;
    };
    /* --- cell A (D3.1, D5): the accumulators, written by both under the collision lock (0 free, 1 core 0, 2 core 1) --- */
    struct {
        _Alignas(128) _Atomic uint32_t lock;
        uint16_t clx_due;   am_den_key_t due_key[16];
        uint16_t clx_last;  am_den_key_t last_key[16]; uint64_t last_serial;
    };
    /* --- the row ring (D3.1): core 1 writes a slot, core 0 copies it out and releases it through cell R --- */
    _Alignas(128) am_den_row_t ring[AM_DEN_RING];
} am_denise_t;
#else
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
    am_den_dl_t den_dl;          /* R0551 (ADR-0037 A1, D7-A1): replaces den_hist[6] in place; the Reference keeps den_hist unwritten (R-DNHIST-REF) */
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
    /* --- R0580 (ADR-0037 A3): Denise's own window state, the four bytes of the cores layout above; written only by the replay, reset to 0 by
     * am_denise_reset. Last, in the 16-byte tail padding (specs RE-8.4: 15,740 of 15,744 bytes used before them): sizeof and every offset unchanged. */
    uint8_t  den_hdiw, den_vlast, den_vprev, den_pgate;
} am_denise_t;
#endif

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

#ifdef AM_CORES
/* R0541 (ADR-0080 D3.3 (4), D7.1-D7.2): the layout, pinned (tests/check_cores_structure.sh CS8 greps for each; T-LAYOUT walks it) */
_Static_assert(sizeof(am_den_record_t) == 6680u && offsetof(am_den_record_t, digest) == 32u, "R0541 D7.1: the mark sits in the record's pad byte - size and offsets unchanged");
_Static_assert(sizeof(am_den_row_t) == 3680u, "R0541 D7.2: the row's mark sits in its tail padding - size unchanged");
_Static_assert(_Alignof(am_denise_t) == 128u && sizeof(am_denise_t) % 128u == 0u, "R0541 D3.3 (1): am_denise_t is 128-aligned and a multiple of 128 bytes");
_Static_assert(offsetof(am_denise_t, replayed_serial) % 128u == 0u && offsetof(am_denise_t, ring_r) - offsetof(am_denise_t, replayed_serial) == 128u,
               "R0541 D3.3 (2): cell D starts on a multiple of 128 and occupies 128 bytes");
_Static_assert(offsetof(am_denise_t, lock) - offsetof(am_denise_t, ring_r) == 128u, "R0541 D3.3 (2): cell R occupies 128 bytes");
_Static_assert(offsetof(am_denise_t, ring) - offsetof(am_denise_t, lock) == 384u && offsetof(am_denise_t, ring) % 128u == 0u,
               "R0541 D3.3 (2): cell A occupies 3 x 128 bytes; the ring starts on a multiple of 128");
_Static_assert(offsetof(am_denise_t, ring) + sizeof(((am_denise_t *)0)->ring) == sizeof(am_denise_t), "R0541 D3.3 (2): the ring is last");
#endif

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
/* R0562 (ADR-0066 Amendment A2, proposal A, RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"): the close with no digest. bus_rec_close (am_bus.c) computes the two digests
 * (am_den_record_close, am_pa_record_close) only while a line is attached; otherwise it seals the record through this function, whose whole body is `rec->closed = 1u;`. `closed`
 * keeps its one owner file: the digests are ABSENT (0, as am_den_record_open left them), not final, and the ordering ADR-0080 D4 needs is carried by `closed` alone. */
void am_den_record_seal(am_den_record_t *rec);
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
#ifdef AM_CORES
/* R0541 (ADR-0080 D7.2): peek's twin - the oldest undelivered row's mark (0 if none); the bus reads the log's marker from it (D7.3) */
int am_denise_ring_mark(const am_denise_t *den);
/* R0541 (ADR-0080 D5.1 (iii), D8.3): the merge's body for a caller that already holds the collision lock (core 0 on a cores machine,
 * which acquires under its deadline); am_denise_take_merge takes and drops the lock around the same body */
uint16_t am_denise_take_merge_locked(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16]);
#endif
/* TEST ONLY: the newest produced row, whether or not it was released */
int am_denise_last_row(const am_denise_t *den, am_display_line_t *out);

#endif
