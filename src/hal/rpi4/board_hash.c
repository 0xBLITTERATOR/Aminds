/*
 * board_hash.c - R0522 (ADR-0070 D2, D4): the hash image's RAM buffer, the
 * [BK] rule and the [BH] partition. The contract is in board_hash.h.
 *
 * Compiled only with AMINDS_BOARD_HASH=ON, and on the host by R0522's
 * test_board_method (T3, T6), which supplies the four uart0 functions.
 */
#include <stddef.h>
#include "board_hash.h"
#include "uart0.h"

static char     g_buf[BH_CAPACITY];   /* a byte ring of whole lines, each ending '\n' */
static uint32_t g_head;               /* next byte written (free-running)  */
static uint32_t g_tail;               /* next byte drained (free-running)  */

static void   (*g_wait)(void *);
static void    *g_wait_ctx;
static void   (*g_reprime)(void);
static uint64_t (*g_now_us)(void *);
static uint64_t g_reprime_after_us;

static uint32_t g_waits;              /* bh_waits= */
static uint64_t g_max_us;             /* bh_max=   */
static uint32_t g_drops;              /* bh_drops= */

/* the span: the lines generated since the previous [BH] (ADR-0070 D4) */
static uint64_t g_span_bi;
static uint64_t g_span_digest = AM_INREC_FNV_INIT;
static uint64_t g_span_bk;
static uint64_t g_span_drops;

/* the boundary key's previous value (ADR-0070 D4: initially (0, 0)) */
static uint64_t g_prev_field;
static uint16_t g_prev_line;

/* the field partition and the [BH] lines closed during one barriers call */
typedef struct { uint32_t frame; uint64_t first_serial, barriers, fold; } bh_part_t;
static int       g_part_open;
static bh_part_t g_part;
static uint64_t  g_bh_index;
/* At most 4,096 barriers per call (the closed-record FIFO) and a field is
 * 312 or 313 lines, so one call closes at most 15 partitions; 64 is headroom.
 * A partition that still did not fit is lost - counted in bh_drops, and its
 * index's absence is damage to the tool. */
#define BH_PENDING 64u
static bh_part_t g_pending[BH_PENDING];
static unsigned  g_npending;
static unsigned  g_nlost;             /* partitions past the pending array in this call */

void bh_set_hooks(void (*wait)(void *), void *wait_ctx, void (*reprime)(void),
                  uint64_t (*now_us)(void *), uint64_t reprime_after_us)
{
    g_wait = wait;
    g_wait_ctx = wait_ctx;
    g_reprime = reprime;
    g_now_us = now_us;
    g_reprime_after_us = reprime_after_us;
}

uint32_t bh_fill(void)
{
    return g_head - g_tail;
}

static int put_line(const char *line)
{
    uint32_t len = 0u;
    uint32_t i;

    while (line[len] != '\0') {
        len++;
    }
    if (BH_CAPACITY - bh_fill() < len + 1u) {
        return 0;
    }
    for (i = 0u; i < len; i++) {
        g_buf[(g_head + i) % BH_CAPACITY] = line[i];
    }
    g_buf[(g_head + len) % BH_CAPACITY] = '\n';
    g_head += len + 1u;
    return 1;
}

static int starts(const char *s, const char *p)
{
    while (*p != '\0') {
        if (*s++ != *p++) {
            return 0;
        }
    }
    return 1;
}

void bh_append(const char *line)
{
    if (starts(line, "[BI] ")) {
        g_span_bi++;
        g_span_digest = am_inrec_line_digest(g_span_digest, line);
        if (BH_CAPACITY - bh_fill() < BH_RESERVE) {
            g_span_drops++;   /* the [BH] carries it: damaged, not divergent */
            g_drops++;
            return;
        }
    } else if (starts(line, "[BK] ")) {
        g_span_bk++;          /* every [BK] generated, written or not */
        g_span_digest = am_inrec_line_digest(g_span_digest, line);
    }
    if (!put_line(line)) {
        g_drops++;            /* outside D4's bound: the tool sees the gap */
    }
}

void bh_drain(void)
{
    while (g_tail != g_head) {
        uint32_t len = 0u;
        uint32_t i;

        while (g_buf[(g_tail + len) % BH_CAPACITY] != '\n') {
            len++;
        }
        /* the line, the '\r' uart0 adds before its '\n', and the '\n' */
        if (uart0_tx_room() < len + 2u) {
            return;
        }
        for (i = 0u; i < len; i++) {
            uart0_putc(g_buf[(g_tail + i) % BH_CAPACITY]);
        }
        uart0_putc('\r');
        uart0_putc('\n');
        g_tail += len + 1u;
    }
}

void bh_wait(void)
{
    uint64_t t0;
    uint64_t dt;

    if (bh_fill() <= BH_CAPACITY - BH_WAIT_W) {
        return;
    }
    t0 = (g_now_us != NULL) ? g_now_us(NULL) : 0u;
    g_waits++;
    while (bh_fill() > BH_CAPACITY - BH_WAIT_W) {
        if (g_wait != NULL) {
            g_wait(g_wait_ctx);     /* the audio producer and the input decode */
        }
        (void)uart0_tx_drain();
        bh_drain();
    }
    dt = (g_now_us != NULL) ? g_now_us(NULL) - t0 : 0u;
    if (dt > g_max_us) {
        g_max_us = dt;
    }
    if (dt >= g_reprime_after_us && g_reprime != NULL) {
        g_reprime();                /* a stop of a field or more re-anchors the governor */
    }
}

void bh_flush(void)
{
    while (g_tail != g_head) {
        char c = g_buf[g_tail % BH_CAPACITY];

        if (c == '\n') {
            uart0_putc('\r');       /* the ring stalls synchronously when full: a halt may wait */
        }
        uart0_putc(c);
        g_tail++;
    }
    uart0_tx_flush();
}

void bh_boundary_key(uint64_t field, uint16_t line)
{
    char buf[AM_INREC_LINE_MAX];

    if (field < g_prev_field
            || (field == g_prev_field && line <= g_prev_line)   /* a rewind: /KBRST at vpos > 0, case (a) */
            || field > g_prev_field + 1u) {                     /* a step across two field wraps */
        if (am_inrec_bk_format(buf, sizeof buf, field, line) > 0) {
            bh_append(buf);
        }
    }
    g_prev_field = field;
    g_prev_line = line;
}

void bh_barrier(uint32_t frame, uint64_t line_index, uint64_t hash)
{
    if (g_part_open && frame != g_part.frame) {
        if (g_npending < BH_PENDING) {
            g_pending[g_npending++] = g_part;
        } else {
            g_nlost++;              /* lost: its index is skipped, the tool reports damage */
            g_drops++;
        }
        g_part_open = 0;
    }
    if (!g_part_open) {
        g_part_open = 1;
        g_part.frame = frame;
        g_part.first_serial = line_index;
        g_part.barriers = 0u;
        g_part.fold = AM_INREC_FNV_INIT;
    }
    g_part.fold = am_inrec_bh_fold(g_part.fold, hash);
    g_part.barriers++;
}

void bh_barriers_done(void)
{
    unsigned i;
    char buf[AM_INREC_LINE_MAX];

    for (i = 0u; i < g_npending; i++) {
        am_bh_t f;

        f.index = g_bh_index++;
        f.frame = g_pending[i].frame;
        f.first_serial = g_pending[i].first_serial;
        f.barriers = g_pending[i].barriers;
        f.bi_count = g_span_bi;
        f.bi_digest = g_span_digest;
        f.bk_count = g_span_bk;
        f.drops = g_span_drops;
        f.fold = g_pending[i].fold;
        g_span_bi = 0u;
        g_span_digest = AM_INREC_FNV_INIT;
        g_span_bk = 0u;
        g_span_drops = 0u;
        if (am_inrec_bh_format(buf, sizeof buf, &f) > 0) {
            bh_append(buf);
        }
    }
    g_npending = 0u;
    g_bh_index += g_nlost;          /* the lost ones come after every pending one */
    g_nlost = 0u;
}

void bh_counters(uint32_t *waits, uint64_t *max_us, uint32_t *drops)
{
    *waits = g_waits;
    *max_us = g_max_us;
    *drops = g_drops;
}
