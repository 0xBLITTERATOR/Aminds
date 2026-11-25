/*
 * am_input_record.h - R0522 (ADR-0070 D3, D4, ratified 2026-10-04): THE
 * SHARED RECORD UNIT. One host-compilable unit, src/hal/am_input_record.c,
 * with no board header and no libc call, linked by the board's hash image,
 * the new-machine exporter, the Oracle and R0522's tests, so the board and the
 * host fold and print the same bytes by construction.
 *
 * It holds:
 *   - the record of one model call the input port made (ADR-0070 D3): the
 *     kind, its named fields and the entry point's result;
 *   - the publication fold, R0521's rendering R2 byte for byte (the exporter's
 *     former rx_pub_fold, refexport.c, moved here unchanged - T7 pins it);
 *   - the [BI] formatter (the exporter's script grammar, R0508's
 *     export_format.md extended by ADR-0069 D9), the [BK] and [BM] formatters;
 *   - the [BH] fold (FNV-1a 64 over each barrier hash as 8 little-endian
 *     bytes), the [BH] formatter with its own check, and the line digest.
 *
 * THE KIND CODES ARE THE EXPORTER'S. AM_INREC_KEY_MAKE (0) ... AM_INREC_PAD_STATUS
 * (10) are numerically equal to refexport.h's rx_event_kind_t, pinned by
 * _Static_asserts in tools/refexport/refexport.c (the one translation unit
 * that sees both). AM_INREC_OTHER marks a model call outside ADR-0070 D3's
 * domain (a key event of kind AM_KBD_EV_RESET through the key entry point);
 * no current producer emits one, it formats as "unsupported", and the
 * comparison tool reports a capture holding one as damaged.
 *
 * THE NAMED FIELDS (R0521 rendering R2):
 *   key make, key break, key status   a = the code (0..0x7F; status 0 or 1)
 *   mouse dx/dy, mouse btn, joy sw,   a = the pointing kind (AM_PTR_EV_*),
 *   pad status                        b = the argument byte the model received
 *   disk insert (exporter only)       a = medium_id low 32 bits, b = high 32
 *                                     (0 when the insert was refused, R3)
 *   key reset, disk eject             none (a = b = 0)
 * result: 0 when the entry point returned true or is void
 * (am_kbd_post_reset), 1 when it returned false (ADR-0070 D3).
 *
 * FLOATING POINT stays out of this unit (Manifest v2.1 Sec 17.8;
 * ADR-0070 D9's check).
 */
#ifndef AMINDS_AM_INPUT_RECORD_H
#define AMINDS_AM_INPUT_RECORD_H

#include <stddef.h>
#include <stdint.h>

#define AM_INREC_KEY_MAKE     0u
#define AM_INREC_KEY_BREAK    1u
#define AM_INREC_MOUSE_DX     2u
#define AM_INREC_MOUSE_DY     3u
#define AM_INREC_MOUSE_BTN    4u
#define AM_INREC_JOY          5u
#define AM_INREC_DISK_INSERT  6u
#define AM_INREC_DISK_EJECT   7u
#define AM_INREC_KEY_RESET    8u
#define AM_INREC_KEY_STATUS   9u
#define AM_INREC_PAD_STATUS  10u
#define AM_INREC_OTHER       0xFFFFFFFFu   /* outside D3's domain: "unsupported" */

typedef struct {
    uint32_t kind;      /* AM_INREC_*                                   */
    uint32_t a;         /* the first named field (see above)            */
    uint32_t b;         /* the second named field                       */
    uint32_t result;    /* 0 true or void, 1 false                      */
} am_input_record_t;

/* The longest line any formatter here writes, terminator included. */
#define AM_INREC_LINE_MAX 256u

#define AM_INREC_FNV_INIT 0xcbf29ce484222325ull

/* FNV-1a 64 over `n` bytes, from `h`. */
uint64_t am_inrec_fnv(uint64_t h, const void *p, size_t n);

/* The publication fold (ADR-0069 D5, R0521 rendering R2): the kind (uint32_t),
 * the named fields at their fixed widths, the result (uint32_t). */
uint64_t am_inrec_fold(uint64_t h, const am_input_record_t *r);

/* "[BI] <field>:<line> <event>" (no line end); returns the length, or -1 when
 * `n` is too small. A record outside D3's domain: "[BI] <field>:<line>
 * unsupported". */
int am_inrec_format(char *buf, size_t n, uint64_t field, uint16_t line, const am_input_record_t *r);

/* Whether the record is inside ADR-0070 D3's formatter domain. */
int am_inrec_in_domain(const am_input_record_t *r);

/* "[BK] <field>:<line>" (no line end); the length or -1. */
int am_inrec_bk_format(char *buf, size_t n, uint64_t field, uint16_t line);

/* "[BM] medium_id=<16 hex> insert_us=<n>" (no line end); the length or -1. */
int am_inrec_bm_format(char *buf, size_t n, uint64_t medium_id, uint32_t insert_us);
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D8.3; spec 7.6): "[BM] df<unit> medium_id=<16 hex> insert_us=<n>", the same rule, for DF1-DF3's power-on inserts */
int am_inrec_bm_format_unit(char *buf, size_t n, unsigned unit, uint64_t medium_id, uint32_t insert_us);
#endif

/* The [BH] fold: FNV-1a 64 over the barrier hash as 8 little-endian bytes. A
 * field's fold starts at AM_INREC_FNV_INIT. */
uint64_t am_inrec_bh_fold(uint64_t fold, uint64_t barrier_hash);

/* One field's [BH] line (ADR-0070 D4). */
typedef struct {
    uint64_t index;         /* 0, 1, ...: fields are compared by index      */
    uint32_t frame;         /* the partition's record-stamp frame           */
    uint64_t first_serial;  /* the first barrier's line_index               */
    uint64_t barriers;      /* barriers in the partition                    */
    uint64_t bi_count;      /* [BI] lines generated since the previous [BH] */
    uint64_t bi_digest;     /* FNV-1a over those lines and the [BK] lines   */
    uint64_t bk_count;      /* [BK] lines generated in the same span        */
    uint64_t drops;         /* [BI] lines the buffer dropped in the span    */
    uint64_t fold;          /* am_inrec_bh_fold over the partition          */
} am_bh_t;

/* "[BH] <index> <frame> <first serial> <barriers> <bi_count> <bi_digest>
 * <bk_count> <drops> <fold> <check>" (no line end): decimal for the counts,
 * the frame and the serial; %016llx for bi_digest, fold and check; check is
 * FNV-1a 64 over the line's bytes from '[' up to, not including, the space
 * before check. Returns the length or -1. */
int am_inrec_bh_format(char *buf, size_t n, const am_bh_t *f);

/* FNV-1a over a [BI]/[BK] line's bytes from '[' up to, not including, the
 * line end (a '\r', a '\n' or the terminator), from `h`. */
uint64_t am_inrec_line_digest(uint64_t h, const char *line);

#endif /* AMINDS_AM_INPUT_RECORD_H */
