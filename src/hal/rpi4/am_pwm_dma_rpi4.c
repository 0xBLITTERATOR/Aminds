/*
 * am_pwm_dma_rpi4.c - R0454 (ADR-0056 D1-D5, D7): the DREQ-paced DMA chain
 * that feeds PWM1's FIFO. See am_pwm_dma_rpi4.h for the design, the split
 * and the sources; every constant below cites its table.
 *
 * NOT HARDWARE-VALIDATED (Manifest 34.5): part 1 is proven host-side by
 * releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c (in
 * `verify`), against an adversarial simulated engine and cache; part 2 is
 * Francesco's Bare-Metal Target Validation (ADR-0056 D8).
 */
#include "am_pwm_dma_rpi4.h"
#include <stddef.h>
#ifdef AM_CORES_FLIP_DIAG_HOOK
/* R0546 GATE 4 FINDING B1-HANG, DIAGNOSTIC kernels D10 and D10R only (-DAMINDS_FLIP_DIAG=D10|D10R; Francesco, 2026-10-17: "R0546: D10.";
 * releases/R0546_Flip_Core/docs/gate4_diag5_kernels.md): the chain's crumbs - around every DMA register read of the producer's path (D10, D10R), and the append, the cache cleans, the barriers, the fallback and its register writes (D10) (flip_diag_watch.h). The recorder writes only its area outside .data/.bss and
 * calls nothing. Never a product. */
#include "flip_diag_watch.h"
#endif

/* =====================================================================
 * PART 1 - THE CHAIN LOGIC. No MMIO, no asm: the engine and the memory
 * system are reached only through ch->port.
 * ===================================================================== */

/* Where CONBLK_AD points, mapped (D4: "maps it to (e, in-segment or
 * in-hold)"). */
enum { POS_UNKNOWN = 0, POS_HINIT, POS_SEG, POS_HOLD };

typedef struct {
    int      kind;    /* POS_* */
    uint32_t slot;    /* the segment, for POS_SEG / POS_HOLD */
    uint32_t seq_e;   /* the engine's seq: 0 in H_init */
} pos_t;

/* The hold index of a slot's hold (h_i, H_i) or of H_init (-1). */
static uint32_t hold_index(int slot)
{
    return (slot < 0) ? 0u : 1u + (uint32_t)slot;
}

static uint32_t cb_bus(const am_pwm_dma_chain_t *ch, uint32_t idx)
{
    return AM_PWM_DMA_BUS(&ch->st->cb[idx]);
}

/*
 * CONBLK_AD -> position. The CBs are one array with a 64-byte stride, so a
 * known address is base + 64 x index. Anything else - 0 after a stop,
 * another alias, a misaligned word, a CB of a slot never linked - is
 * unknown (D4: "counted as an error and triggers the fallback").
 */
static pos_t map_conblk(const am_pwm_dma_chain_t *ch, uint32_t conblk)
{
    pos_t p;
    uint32_t base = cb_bus(ch, 0u);
    uint32_t off;
    uint32_t idx;

    p.kind = POS_UNKNOWN;
    p.slot = 0u;
    p.seq_e = 0u;
    if (conblk < base) {
        return p;
    }
    off = conblk - base;
    if ((off % (uint32_t)sizeof(am_pwm_dma_cb_t)) != 0u) {
        return p;
    }
    idx = off / (uint32_t)sizeof(am_pwm_dma_cb_t);
    if (idx == AM_PWM_DMA_CB_HINIT) {
        p.kind = POS_HINIT;
        return p;
    }
    if (idx > 2u * ch->nseg) {
        return p;
    }
    p.slot = (idx - 1u) / 2u;
    if (ch->seq[p.slot] == 0u) {
        return p;   /* a CB of a slot never appended: not in the chain */
    }
    p.kind = ((idx - 1u) % 2u == 0u) ? POS_SEG : POS_HOLD;
    p.seq_e = ch->seq[p.slot];
    return p;
}

/* Appended segments ahead of the engine: every seq above the engine's
 * (D4: the engine's position, never the producer's belief). */
static uint32_t queued_ahead(const am_pwm_dma_chain_t *ch, const pos_t *p)
{
    return (ch->next_seq - 1u) - p->seq_e;
}

/* Write one CB (D1's fields; words 4, 6, 7 zero). */
static void write_cb(am_pwm_dma_cb_t *cb, uint32_t src_bus, uint32_t bytes,
                     uint32_t next_bus)
{
    cb->ti = AM_PWM_DMA_TI;
    cb->source_ad = src_bus;
    cb->dest_ad = AM_PWM_DMA_FIF1_BUS;
    cb->txfr_len = bytes;
    cb->word4 = 0u;
    cb->nextconbk = next_bus;
    cb->word6 = 0u;
    cb->word7 = 0u;
}

/* Fill a hold buffer with one pair, 16 times. */
static void fill_hold(uint32_t *h, uint32_t r, uint32_t l)
{
    uint32_t j;

    for (j = 0u; j < AM_PWM_DMA_HOLD_PAIRS; j++) {
        h[2u * j] = r;
        h[2u * j + 1u] = l;
    }
}

/*
 * D7's fallback, from inside part 1: record, count, quiesce (steps 1-3),
 * FAILED. The caller (the audio producer) performs step 4 and switches to
 * the polled drain.
 */
static void chain_fail(am_pwm_dma_chain_t *ch, int reason, uint32_t word)
{
    ch->reason = reason;
    ch->reason_word = word;
    if (reason == AM_PWM_DMA_REASON_CS_ERROR
            || reason == AM_PWM_DMA_REASON_UNKNOWN_CB) {
        ch->cnt.errors++;
    } else if (reason == AM_PWM_DMA_REASON_STALL_HOLD
            || reason == AM_PWM_DMA_REASON_STALL_SEGMENT) {
        ch->cnt.stalls++;
    }
    ch->cnt.fallbacks++;
    if (ch->port != NULL && ch->port->quiesce != NULL) {
        ch->port->quiesce(ch->port->ctx);
    }
    ch->state = AM_PWM_DMA_FAILED;
}

void am_pwm_dma_counters_reset(am_pwm_dma_chain_t *ch)
{
    if (ch == NULL) {
        return;
    }
    ch->cnt.hold_episodes = 0u;
    ch->cnt.late_links = 0u;
    ch->cnt.min_fresh = 0xFFFFFFFFu;
    ch->cnt.ring_short = 0u;
    ch->cnt.errors = 0u;
    ch->cnt.stalls = 0u;
    ch->cnt.fallbacks = 0u;
    ch->cnt.appends = 0u;
    /* A hold in progress at the window's start is counted if it is seen
     * inside the window: over-reporting, never hiding (ANNEX A.3: "every
     * underrun is counted"). */
    ch->ep_seq = 0xFFFFFFFFu;
}

void am_pwm_dma_chain_bind(am_pwm_dma_chain_t *ch, am_pwm_dma_store_t *st,
                           const am_pwm_dma_port_t *port,
                           uint32_t nseg, uint32_t spairs,
                           uint64_t lap_ticks, uint64_t ms_ticks,
                           uint32_t hold_r, uint32_t hold_l)
{
    uint32_t i;

    if (ch == NULL) {
        return;
    }
    ch->st = st;
    ch->port = port;
    ch->nseg = (nseg < 2u) ? 2u : (nseg > AM_PWM_DMA_NSEG ? AM_PWM_DMA_NSEG : nseg);
    ch->spairs = (spairs < 1u) ? 1u
               : (spairs > AM_PWM_DMA_SEG_PAIRS ? AM_PWM_DMA_SEG_PAIRS : spairs);
    ch->lap_ticks = lap_ticks;
    ch->ms_ticks = ms_ticks;
    ch->hold_r = hold_r;
    ch->hold_l = hold_l;
    ch->state = AM_PWM_DMA_OFF;
    ch->mask = 0u;
    ch->channel = -1;
    ch->lite = 0;
    ch->debug_lite = -1;
    ch->pacing = 0;
    ch->refetch = 0;
    ch->reason = AM_PWM_DMA_REASON_NONE;
    ch->reason_word = 0u;
    ch->quiesce_timeouts = 0u;
    for (i = 0u; i < AM_PWM_DMA_NSEG; i++) {
        ch->seq[i] = 0u;
    }
    for (i = 0u; i < 1u + AM_PWM_DMA_NSEG; i++) {
        ch->linked[i] = 0;
        ch->t_link[i] = 0u;
        ch->seen[i] = 0;
        ch->t_seen[i] = 0u;
    }
    ch->next_seq = 1u;
    ch->tail = -1;
    ch->r2_valid = 0;
    ch->r2_conblk = 0u;
    ch->r2_txfr = 0u;
    ch->r2_since = 0u;
    am_pwm_dma_counters_reset(ch);
}

int am_pwm_dma_failed(const am_pwm_dma_chain_t *ch)
{
    return (ch != NULL && ch->state == AM_PWM_DMA_FAILED) ? 1 : 0;
}

void am_pwm_dma_chain_stop(am_pwm_dma_chain_t *ch)
{
    if (ch == NULL) {
        return;
    }
    if (ch->state == AM_PWM_DMA_PREFILL || ch->state == AM_PWM_DMA_RUNNING) {
        ch->port->quiesce(ch->port->ctx);   /* D7 steps 1-3 */
        ch->state = AM_PWM_DMA_OFF;
    }
}

int am_pwm_dma_chain_arm(am_pwm_dma_chain_t *ch)
{
    const am_pwm_dma_port_t *pt;
    am_pwm_dma_store_t *st;
    uint32_t i;
    uint64_t t0;
    uint32_t first;

    if (ch == NULL || ch->st == NULL || ch->port == NULL) {
        return -1;
    }
    if (ch->state == AM_PWM_DMA_FAILED) {
        return -1;   /* D7: a fallback is sticky for the rest of the boot */
    }
    pt = ch->port;
    st = ch->st;
    /* Re-init step 2 (steps 1-3) if the caller did not already stop a live
     * chain: nothing below may be rewritten while the engine can reach it. */
    am_pwm_dma_chain_stop(ch);

    /*
     * Re-init step 3: rewrite the segments, CBs and holds. Every segment
     * and hold buffer holds H_init's pair and every C_i/H_i is well formed
     * and self-consistent, so no word the engine could ever fetch is
     * undefined - none of them is reachable until an append links it.
     */
    for (i = 0u; i < ch->nseg; i++) {
        uint32_t w;

        for (w = 0u; w < 2u * ch->spairs; w += 2u) {
            st->seg[i][w] = ch->hold_r;
            st->seg[i][w + 1u] = ch->hold_l;
        }
        fill_hold(st->hold[1u + i], ch->hold_r, ch->hold_l);
        write_cb(&st->cb[AM_PWM_DMA_CB_C(i)], AM_PWM_DMA_BUS(st->seg[i]),
                 ch->spairs * 8u, cb_bus(ch, AM_PWM_DMA_CB_H(i)));
        write_cb(&st->cb[AM_PWM_DMA_CB_H(i)], AM_PWM_DMA_BUS(st->hold[1u + i]),
                 AM_PWM_DMA_HOLD_PAIRS * 8u, cb_bus(ch, AM_PWM_DMA_CB_H(i)));
        ch->seq[i] = 0u;
        ch->linked[1u + i] = 0;
    }
    /* D2: the arming hold - h_init is sample_to_pwm(0) pairs, the polled
     * path's initial `last = 0`; H_init links to itself. */
    fill_hold(st->hold[0], ch->hold_r, ch->hold_l);
    write_cb(&st->cb[AM_PWM_DMA_CB_HINIT], AM_PWM_DMA_BUS(st->hold[0]),
             AM_PWM_DMA_HOLD_PAIRS * 8u, cb_bus(ch, AM_PWM_DMA_CB_HINIT));
    ch->linked[0] = 0;
    pt->clean(pt->ctx, st, (uint32_t)sizeof(*st));
    pt->barrier(pt->ctx);

    ch->next_seq = 1u;
    ch->tail = -1;
    ch->r2_valid = 0;
    ch->ep_seq = 0xFFFFFFFFu;
    ch->pacing = 0;
    ch->refetch = 0;

    /* Re-init step 4: arm on H_init. */
    pt->arm(pt->ctx, cb_bus(ch, AM_PWM_DMA_CB_HINIT));

    /*
     * The pacing self-test (D7 stage 1): at least two distinct TXFR_LEN
     * values within 5 ms, a bounded busy-wait on the generic timer (about
     * 17 laps of H_init). JUDGEMENT CALL (gate3_notes): 0 is not counted as
     * a value - it is TXFR_LEN's reset value (Table 43/48), read before the
     * engine has loaded H_init, so "0 then 128" would pass an engine that
     * never moved. Two distinct NON-ZERO values mean the engine loaded H_init
     * and transferred at least one word (or completed a lap).
     */
    t0 = pt->now(pt->ctx);
    first = 0u;
    for (;;) {
        /* The time is sampled BEFORE the register, so the value judged is
         * never older than the time it is judged against (R0454 Gate 3: the
         * host unit's adversarial engine caught the inverted order). */
        uint64_t t = pt->now(pt->ctx);
        uint32_t v = pt->txfr_len(pt->ctx);

        if (v != 0u) {
            if (first == 0u) {
                first = v;
            } else if (v != first) {
                ch->pacing = 1;
                break;
            }
        }
        if (t - t0 > 5u * ch->ms_ticks) {
            ch->pacing = -1;
            chain_fail(ch, AM_PWM_DMA_REASON_PACING, v);
            return -1;
        }
    }
    /* Re-init step 5: the prefill - the first link waits for TARGET_FILL. */
    ch->state = AM_PWM_DMA_PREFILL;
    return 0;
}

/*
 * D4: append segment `k`. 1. Publish before linking: the 256 pairs (filled
 * by the source), h_k (k's last pair x16), C_k -> H_k and H_k -> H_k, all
 * cleaned to the PoC, then dsb - nothing that makes k reachable is stored
 * before that barrier completes (a Normal-WB store can reach DRAM by
 * eviction ahead of its clean). 2. Link in both places the engine may load
 * from: C_tail and H_tail (only H_init for the first), cleaned, dsb; the
 * completion of that dsb is the re-fetch self-test's origin (D7 stage 2),
 * and it opens a new generation of the tail's hold for watchdog rule 1,
 * whose origin is the first later sighting (ADR-0056 A1). 3. tail = k, seq.
 */
static void append_segment(am_pwm_dma_chain_t *ch, uint32_t k,
                           const am_pwm_dma_source_t *src)
{
    const am_pwm_dma_port_t *pt = ch->port;
    am_pwm_dma_store_t *st = ch->st;
    uint32_t *words = st->seg[k];
    uint32_t *h = st->hold[1u + k];
    am_pwm_dma_cb_t *ck = &st->cb[AM_PWM_DMA_CB_C(k)];
    am_pwm_dma_cb_t *hk = &st->cb[AM_PWM_DMA_CB_H(k)];
    am_pwm_dma_cb_t *hold_tail;
    uint32_t link = cb_bus(ch, AM_PWM_DMA_CB_C(k));
    uint32_t last = 2u * ch->spairs - 2u;
    uint32_t th = hold_index(ch->tail);

#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPCV(k);   /* R0546 B1-HANG, D10: an append, its slot, before the source's fill (dma_fill) */
#endif
    /* 1. Publish. */
    src->fill(src->ctx, words, ch->spairs);
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: the fill returned */
#endif
    fill_hold(h, words[last], words[last + 1u]);
    write_cb(ck, AM_PWM_DMA_BUS(words), ch->spairs * 8u,
             cb_bus(ch, AM_PWM_DMA_CB_H(k)));
    write_cb(hk, AM_PWM_DMA_BUS(h), AM_PWM_DMA_HOLD_PAIRS * 8u,
             cb_bus(ch, AM_PWM_DMA_CB_H(k)));
    pt->clean(pt->ctx, words, ch->spairs * 8u);
    pt->clean(pt->ctx, h, AM_PWM_DMA_HOLD_PAIRS * 8u);
    pt->clean(pt->ctx, ck, (uint32_t)sizeof(*ck));
    pt->clean(pt->ctx, hk, (uint32_t)sizeof(*hk));
    pt->barrier(pt->ctx);

    /* 2. Link, in memory, in both places. */
    if (ch->tail >= 0) {
        am_pwm_dma_cb_t *ct = &st->cb[AM_PWM_DMA_CB_C(ch->tail)];

        hold_tail = &st->cb[AM_PWM_DMA_CB_H(ch->tail)];
        ct->nextconbk = link;
        hold_tail->nextconbk = link;
        pt->clean(pt->ctx, ct, (uint32_t)sizeof(*ct));
        pt->clean(pt->ctx, hold_tail, (uint32_t)sizeof(*hold_tail));
    } else {
        hold_tail = &st->cb[AM_PWM_DMA_CB_HINIT];
        hold_tail->nextconbk = link;
        pt->clean(pt->ctx, hold_tail, (uint32_t)sizeof(*hold_tail));
    }
    pt->barrier(pt->ctx);
    ch->linked[th] = 1;
    ch->seen[th] = 0;          /* A1 P3: reset exactly where linked rises */
    ch->t_link[th] = pt->now(pt->ctx);

    /* 3. The bookkeeping. H_k is self-linked again (a fresh tail). */
    ch->linked[1u + k] = 0;
    ch->tail = (int)k;
    ch->seq[k] = ch->next_seq++;
    ch->cnt.appends++;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: the append's end */
#endif
}

void am_pwm_dma_service(am_pwm_dma_chain_t *ch, const am_pwm_dma_source_t *src,
                        uint64_t now)
{
    const am_pwm_dma_port_t *pt;
    uint32_t cs;
    uint32_t conblk;
    pos_t e;
    uint32_t queued;
    int first_link;
    uint32_t appended;

    if (ch == NULL || src == NULL
            || (ch->state != AM_PWM_DMA_PREFILL && ch->state != AM_PWM_DMA_RUNNING)) {
        return;
    }
    pt = ch->port;

    /* Runtime detection (D7): CS.ERROR - section 4.4 clears ACTIVE, so the
     * engine has stopped. */
    cs = pt->cs(pt->ctx);
    if ((cs & AM_PWM_DMA_CS_ERROR) != 0u) {
        chain_fail(ch, AM_PWM_DMA_REASON_CS_ERROR, cs);
        return;
    }
    /* D4: CONBLK_AD read ONCE per call, and mapped. */
    conblk = pt->conblk_ad(pt->ctx);
    e = map_conblk(ch, conblk);
    if (e.kind == POS_UNKNOWN) {
        chain_fail(ch, AM_PWM_DMA_REASON_UNKNOWN_CB, conblk);
        return;
    }
    queued = queued_ahead(ch, &e);

    /* The stall watchdog (D7). */
    if (e.kind == POS_SEG) {
        /* Rule 2, only while CONBLK_AD maps to a segment CB: TXFR_LEN falls
         * monotonically there, so the same (CONBLK_AD, TXFR_LEN) across
         * calls spanning more than 2 ms is a real stall. */
        uint32_t txfr = pt->txfr_len(pt->ctx);

        if (ch->r2_valid && conblk == ch->r2_conblk && txfr == ch->r2_txfr) {
            if (now - ch->r2_since > 2u * ch->ms_ticks) {
                chain_fail(ch, AM_PWM_DMA_REASON_STALL_SEGMENT, txfr);
                return;
            }
        } else {
            ch->r2_valid = 1;
            ch->r2_conblk = conblk;
            ch->r2_txfr = txfr;
            ch->r2_since = now;
        }
    } else {
        /* Rule 1 (ADR-0056 D7 as amended by A1): in a hold whose in-memory
         * link is NOT self for more than three laps (0.87 ms), counted from
         * the first call that sees the engine in that hold after the link.
         * The sighting call records its time AFTER this call's CONBLK_AD
         * read (program order) and does not judge. A healthy engine leaves
         * within two laps of the first sighting (D4); the third lap is the
         * margin (CB-fetch latency, bus contention, timer-read reordering).
         * The premises (A1.2): the watchdog runs before the appends in a
         * call; seen[] is reset only where linked[] rises; a slot is freed
         * only past the engine; the timer is monotonic and this call is not
         * re-entrant. In a self-linked hold rule 2 does not apply (TXFR_LEN
         * cycles through 32 values). */
        uint32_t hi = (e.kind == POS_HINIT) ? 0u : 1u + e.slot;
        int starving;

        ch->r2_valid = 0;
        if (ch->linked[hi] && !ch->seen[hi]) {
            ch->seen[hi] = 1;                     /* the first sighting */
            ch->t_seen[hi] = pt->now(pt->ctx);    /* after the position read */
        } else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {
            chain_fail(ch, AM_PWM_DMA_REASON_STALL_HOLD, conblk);
            return;
        }
        /* D8 dma_hold_episodes: the engine in the TAIL's hold, its link
         * still self - a starvation hold; one per episode. An episode is
         * keyed by the hold's seq: a tail hold starves at most once (once an
         * append links it, it is no longer the tail), so a new seq is a new
         * episode even if no call saw the engine in a segment in between. */
        starving = (e.kind == POS_HINIT) ? (ch->tail < 0)
                                         : (ch->tail == (int)e.slot);
        if (starving && ch->ep_seq != e.seq_e) {
            ch->cnt.hold_episodes++;
            ch->ep_seq = e.seq_e;
        }
    }

    /* D8 min_fresh_segments: the pre-append count. */
    if (queued < ch->cnt.min_fresh) {
        ch->cnt.min_fresh = queued;
    }

    /* D3: in the prefill the first link waits for TARGET_FILL. */
    first_link = (ch->state == AM_PWM_DMA_PREFILL);
    if (first_link && !src->prefill_ready(src->ctx)) {
        return;
    }

    /*
     * The append loop. A slot is free only if never assigned or its seq is
     * below the engine's (D4: the engine observed past both it and its
     * hold). Slots are taken in seq order, so the one to fill next is the
     * slot of seq next_seq; it is free exactly when fewer than N-1 are
     * queued ahead of a segment or a hold (D2: "the chain holds 6-7
     * segments"). The explicit `queued < N-1` bound adds one case only: in
     * H_init every slot is unassigned, and D3 fills SEVEN (N-1), "leaving
     * about 512 samples in the ring".
     */
    appended = 0u;
    while (queued < ch->nseg - 1u) {
        uint32_t k = (ch->next_seq - 1u) % ch->nseg;
        int late;

        if (!(ch->seq[k] == 0u || ch->seq[k] < e.seq_e)) {
            break;
        }
        if (!src->can_fill(src->ctx, ch->spairs)) {
            ch->cnt.ring_short++;   /* D8: a free segment, < N-1 queued, the ring short */
            break;
        }
        /* D8 dma_late_links: the tail was the engine's current CB or its
         * hold at this call's CONBLK_AD read. */
        late = (ch->tail < 0) ? (e.kind == POS_HINIT)
                              : ((e.kind == POS_SEG || e.kind == POS_HOLD)
                                 && (int)e.slot == ch->tail);
        append_segment(ch, k, src);
        if (late) {
            ch->cnt.late_links++;
        }
        queued++;
        appended++;
    }

    if (first_link && appended > 0u) {
        /*
         * The re-fetch self-test (D7 stage 2), once per stage, inside the
         * call that made the first link: CONBLK_AD must leave H_init within
         * three laps (0.87 ms) counted from the completion of that link's
         * dsb - D4's two-lap maximum plus one lap. A bounded busy-wait on
         * the generic timer: a HAL-owned wait. It reads the silicon premise
         * that a self-linked CB is fetched from memory at every transfer
         * start (D4, D8.9).
         */
        uint64_t t_l = ch->t_link[0];

        ch->state = AM_PWM_DMA_RUNNING;
        for (;;) {
            /* Time first, then the position (see the pacing self-test). */
            uint64_t t = pt->now(pt->ctx);
            uint32_t c = pt->conblk_ad(pt->ctx);

            if (c != cb_bus(ch, AM_PWM_DMA_CB_HINIT)) {
                ch->refetch = 1;
                break;
            }
            if (t - t_l > 3u * ch->lap_ticks) {
                ch->refetch = -1;
                chain_fail(ch, AM_PWM_DMA_REASON_REFETCH, c);
                return;
            }
        }
    }
}

uint32_t am_pwm_dma_queued_pairs(am_pwm_dma_chain_t *ch)
{
    const am_pwm_dma_port_t *pt;
    uint32_t a = 0u;
    uint32_t t = 0u;
    uint32_t b = 0u;
    uint32_t tries;
    uint32_t rem;
    pos_t e;

    if (ch == NULL
            || (ch->state != AM_PWM_DMA_PREFILL && ch->state != AM_PWM_DMA_RUNNING)) {
        return 0u;
    }
    pt = ch->port;
    /*
     * D6's read protocol: CONBLK_AD, TXFR_LEN, CONBLK_AD again, retried on
     * a change, so a segment boundary crossed between the two reads cannot
     * add a one-field 256-sample spike. A boundary is crossed once per
     * 0.29 ms at the fastest (a hold lap) and the three reads take well
     * under a microsecond, so the bound of eight tries is never reached in
     * practice; if it were, the last CONBLK_AD is used without a remainder.
     */
    pt->barrier(pt->ctx);
    for (tries = 0u; tries < 8u; tries++) {
        a = pt->conblk_ad(pt->ctx);
        t = pt->txfr_len(pt->ctx);
        b = pt->conblk_ad(pt->ctx);
        if (a == b) {
            break;
        }
    }
    pt->barrier(pt->ctx);
    e = map_conblk(ch, b);
    if (e.kind == POS_UNKNOWN) {
        return 0u;   /* the producer's next call records it and falls back */
    }
    rem = 0u;
    if (e.kind == POS_SEG && a == b) {
        rem = t / 8u;   /* bytes left / 8 bytes per pair; 0 in a hold */
        if (rem > ch->spairs) {
            rem = ch->spairs;
        }
    }
    return queued_ahead(ch, &e) * ch->spairs + rem;
}

const char *am_pwm_dma_reason_name(int reason)
{
    switch (reason) {
    case AM_PWM_DMA_REASON_NONE:          return "none";
    case AM_PWM_DMA_REASON_NO_CHANNEL:    return "no-usable-channel";
    case AM_PWM_DMA_REASON_RANGE:         return "storage-above-1GB";
    case AM_PWM_DMA_REASON_PACING:        return "self-test-1-pacing";
    case AM_PWM_DMA_REASON_REFETCH:       return "self-test-2-refetch";
    case AM_PWM_DMA_REASON_CS_ERROR:      return "CS.ERROR";
    case AM_PWM_DMA_REASON_STALL_HOLD:    return "stall-rule-1-hold";
    case AM_PWM_DMA_REASON_STALL_SEGMENT: return "stall-rule-2-segment";
    case AM_PWM_DMA_REASON_UNKNOWN_CB:    return "unknown-CONBLK_AD";
    default:                              return "?";
    }
}

/* =====================================================================
 * PART 2 - THE MMIO PORT (target only; compiled on the host by the unit's
 * #include, never called there).
 * ===================================================================== */

#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

/* BCM2711 low-peripheral mode: legacy 0x7Enn_nnnn is ARM 0xFEnn_nnnn
 * (section 1.2.4), the base every other driver in this directory uses. */
#define PERIPHERAL_BASE 0xFE000000u

/* The DMA controller, legacy 0x7E007000; channel n at + 0x100 x n (section
 * 4.2, Table 33); channels 0-14 share that block (15 is the VPU's). Register
 * offsets from Table 37. */
#define DMA_BASE         (PERIPHERAL_BASE + 0x7000u)
#define DMA_CH_STRIDE    0x100u
#define DMA_CS           0x00u
#define DMA_CONBLK_AD    0x04u
#define DMA_TXFR_LEN     0x14u
#define DMA_DEBUG        0x20u
#define DMA_ENABLE       (DMA_BASE + 0xFF0u)   /* Table 62 */

/* DEBUG (Tables 46/49). */
#define DMA_DEBUG_LITE             (1u << 28)
#define DMA_DEBUG_OUTSTANDING(v)   (((v) >> 4) & 0xFu)
#define DMA_DEBUG_ERR_MASK         0x7u   /* READ_ERROR, FIFO_ERROR, READ_LAST_NOT_SET_ERROR: W1C */

/* TXFR_LEN's length field: XLENGTH 15:0 on a Lite channel (Table 48); on a
 * full channel in linear mode YLENGTH (29:16) "becomes the top bits of the
 * XLENGTH" (Table 43), so 29:0. */
#define DMA_TXFR_MASK_LITE  0x0000FFFFu
#define DMA_TXFR_MASK_FULL  0x3FFFFFFFu

/* PACTL_CS, legacy 0x7E204E00: bit 23 DMA_CNTRL_MUX_2 selects DREQ 1's
 * source, "1 selects PWM1" (reset 1). "Other bits in this register should
 * be treated as reserved, and only written back with the previously read
 * value" (section 4.2.1.3). */
#define PACTL_CS             (PERIPHERAL_BASE + 0x204E00u)
#define PACTL_DMA_CNTRL_MUX_2 (1u << 23)

/* PWM1's DMA configuration (chapter 8.6, Table 152 offset 0x08, Table 155):
 * ENAB bit 31, PANIC 15:8, DREQ 7:0, both thresholds resetting to 7. */
#define PWM1_BASE      (PERIPHERAL_BASE + 0x20C800u)
#define PWM_DMAC       (PWM1_BASE + 0x08u)
#define PWM_DMAC_ENAB  (1u << 31)
#define PWM_DMAC_PANIC(v) (((uint32_t)(v) & 0xFFu) << 8)
#define PWM_DMAC_DREQ(v)  ((uint32_t)(v) & 0xFFu)
/* D1: the datasheet's reset thresholds, written explicitly (whether they
 * compare against the fill level or the free space is unstated in 8.6;
 * D8's fifo_full_seen records it). */
#define PWM_DMAC_THRESHOLDS (PWM_DMAC_PANIC(7u) | PWM_DMAC_DREQ(7u))

/* A bound, not a latency claim (6.4), R0440's DMA_RESET_SPINS: CS.RESET
 * self-clears and no source states how long it takes. */
#define DMA_RESET_SPINS 1000u

/* D7 step 2's bound: 1 ms of the generic timer (R0440's DMA_WAIT_DIVISOR
 * precedent). A write granted before ENAB fell lands within one word
 * period (9 us); the bound only keeps a wedged engine from hanging the
 * boot. An expiry is counted (quiesce_timeouts) and the sequence goes on:
 * step 3's reset is unconditional. */
#define QUIESCE_WAIT_DIVISOR 1000u

/* The one chain, its storage and its channel (D2: static .bss). */
static am_pwm_dma_store_t g_store;
static am_pwm_dma_chain_t g_chain;
static int g_bound;

static uintptr_t ch_reg(uint32_t off)
{
    return (uintptr_t)DMA_BASE + (uintptr_t)((uint32_t)g_chain.channel * DMA_CH_STRIDE)
           + (uintptr_t)off;
}

static uint64_t timer_now(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v));
    return v;
}

static uint64_t timer_hz(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

/* Space consecutive PWM register writes across the clock-domain boundary:
 * "at least 2 PWM clock cycles" - am_audio_rpi4.c's pwm_delay, the same
 * bound for the same reason (R0438 boot 3's BERR). */
static void pwm_space(void)
{
    volatile uint32_t d;

    for (d = 0u; d < 300u; d++) {
        /* spin */
    }
}

static uint32_t mmio_conblk_ad(void *ctx)
{
    (void)ctx;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    return FDW_RD32(ch_reg(DMA_CONBLK_AD));   /* R0546 B1-HANG, D10/D10R: the same read, its site before and its value after */
#else
    return MMIO32(ch_reg(DMA_CONBLK_AD));
#endif
}

static uint32_t mmio_txfr_len(void *ctx)
{
    (void)ctx;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    return FDW_RD32(ch_reg(DMA_TXFR_LEN))   /* R0546 B1-HANG, D10/D10R */
           & (g_chain.lite ? DMA_TXFR_MASK_LITE : DMA_TXFR_MASK_FULL);
#else
    return MMIO32(ch_reg(DMA_TXFR_LEN))
           & (g_chain.lite ? DMA_TXFR_MASK_LITE : DMA_TXFR_MASK_FULL);
#endif
}

static uint32_t mmio_cs(void *ctx)
{
    (void)ctx;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    return FDW_RD32(ch_reg(DMA_CS));   /* R0546 B1-HANG, D10/D10R */
#else
    return MMIO32(ch_reg(DMA_CS));
#endif
}

static uint64_t mmio_now(void *ctx)
{
    (void)ctx;
    return timer_now();
}

/* dc cvac by virtual address, line by line: to the Point of Coherency (DDI
 * 0487; the 64-byte Cortex-A72 line R0436 and R0440 verified). Every object
 * cleaned here is 64-byte aligned (D2). */
static void mmio_clean(void *ctx, const void *p, uint32_t bytes)
{
    uintptr_t a = (uintptr_t)p & ~(uintptr_t)63u;
    uintptr_t end = (uintptr_t)p + bytes;

    (void)ctx;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPCV(a);   /* R0546 B1-HANG, D10: a cache clean (control block, segment or hold), its first line */
#endif
    for (; a < end; a += 64u) {
        __asm__ volatile("dc cvac, %0" :: "r"(a) : "memory");
    }
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: the clean issued */
#endif
}

static void mmio_barrier(void *ctx)
{
    (void)ctx;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: before the barrier (the publication's or the link's dsb sy) */
#endif
    __asm__ volatile("dsb sy" ::: "memory");
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: the barrier completed */
#endif
}

static void dma_reset_channel(void)
{
    uint32_t i;

#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: before the CS write (RESET) */
#endif
    MMIO32(ch_reg(DMA_CS)) = AM_PWM_DMA_CS_RESET;
    for (i = 0u; i < DMA_RESET_SPINS; i++) {
#ifdef AM_CORES_FLIP_DIAG_HOOK
        if ((FDW_RD32(ch_reg(DMA_CS)) & AM_PWM_DMA_CS_ACTIVE) == 0u) {   /* R0546 B1-HANG, D10/D10R */
#else
        if ((MMIO32(ch_reg(DMA_CS)) & AM_PWM_DMA_CS_ACTIVE) == 0u) {
#endif

            break;
        }
    }
}

/*
 * D1's arming, on `cb_bus` (H_init). Section 1.3: a barrier before the first
 * peripheral write. PACTL_CS bit 23 and the channel's ENABLE bit are set by
 * read-modify-write (ENABLE's PAGE/PAGELITE and the other channels' bits are
 * written back as read: "Disabling whilst the DMA is operating will be
 * fatal"). The channel is reset (bounded), DEBUG's three latched errors
 * cleared (W1C), then the datasheet's start: "writing the address of a CB
 * structure into the CONBLK_AD register ... and then setting the ACTIVE
 * bit"; END and INT are W1C and cleared with it; PRIORITY, PANIC_PRIORITY,
 * WAIT_FOR_OUTSTANDING_WRITES and DISDEBUG stay 0 (R0440). Last, the PWM's
 * DREQ is enabled: PWM_DMAC = ENAB | PANIC 7 | DREQ 7.
 */
static void mmio_arm(void *ctx, uint32_t cb)
{
    (void)ctx;
    __asm__ volatile("dsb sy" ::: "memory");
    MMIO32(PACTL_CS) = MMIO32(PACTL_CS) | PACTL_DMA_CNTRL_MUX_2;
    MMIO32(DMA_ENABLE) = MMIO32(DMA_ENABLE) | (1u << (uint32_t)g_chain.channel);
    dma_reset_channel();
    MMIO32(ch_reg(DMA_DEBUG)) = DMA_DEBUG_ERR_MASK;
    __asm__ volatile("dsb sy" ::: "memory");
    MMIO32(ch_reg(DMA_CONBLK_AD)) = cb;
    MMIO32(ch_reg(DMA_CS)) = AM_PWM_DMA_CS_ACTIVE | AM_PWM_DMA_CS_END
                           | AM_PWM_DMA_CS_INT;
    pwm_space();
    MMIO32(PWM_DMAC) = PWM_DMAC_ENAB | PWM_DMAC_THRESHOLDS;
    pwm_space();
    g_chain.debug_lite = (MMIO32(ch_reg(DMA_DEBUG)) & DMA_DEBUG_LITE) ? 1 : 0;
    __asm__ volatile("dsb sy" ::: "memory");
}

/*
 * D7's fallback sequence, steps 1-3. 1: PWM_DMAC.ENAB = 0 (thresholds kept).
 * 2: a bounded wait for BOTH CS.DREQ_STOPS_DMA = 1 ("paused and not
 * transferring data due to the DREQ being inactive", Table 38) and
 * DEBUG.OUTSTANDING_WRITES = 0 (Table 49) - the race of a write granted by a
 * DREQ sampled before ENAB fell. 3: CS.RESET (bounded), then the PWM
 * spacing before the caller's step 4 (PWM_CTL.CLRF).
 */
static void mmio_quiesce(void *ctx)
{
    uint64_t deadline;

    (void)ctx;
    __asm__ volatile("dsb sy" ::: "memory");
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: the quiesce entered, before the PWM_DMAC write (ENAB off) */
#endif
    MMIO32(PWM_DMAC) = PWM_DMAC_THRESHOLDS;
    deadline = timer_now() + timer_hz() / QUIESCE_WAIT_DIVISOR;
    for (;;) {
#ifdef AM_CORES_FLIP_DIAG_HOOK
        uint32_t cs = FDW_RD32(ch_reg(DMA_CS));        /* R0546 B1-HANG, D10/D10R */
        uint32_t dbg = FDW_RD32(ch_reg(DMA_DEBUG));    /* R0546 B1-HANG, D10/D10R */
#else
        uint32_t cs = MMIO32(ch_reg(DMA_CS));
        uint32_t dbg = MMIO32(ch_reg(DMA_DEBUG));
#endif

        if ((cs & AM_PWM_DMA_CS_DREQ_STOPS_DMA) != 0u
                && DMA_DEBUG_OUTSTANDING(dbg) == 0u) {
            break;
        }
        if (timer_now() >= deadline) {
            g_chain.quiesce_timeouts++;
            break;
        }
    }
    dma_reset_channel();
    pwm_space();
    __asm__ volatile("dsb sy" ::: "memory");
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();     /* R0546 B1-HANG, D10: the quiesce done */
#endif
}

static const am_pwm_dma_port_t g_mmio_port = {
    mmio_conblk_ad, mmio_txfr_len, mmio_cs, mmio_now,
    mmio_clean, mmio_barrier, mmio_arm, mmio_quiesce, NULL
};

/* D1: the lowest usable DMA-Lite channel (7-10), else the lowest usable
 * full channel (0-6), else none. Bits 11-14 are DMA4 channels (a different
 * CB, Table 36) and 15 the VPU's: never taken. */
static int pick_channel(uint32_t mask, int *lite)
{
    int ch;

    for (ch = 7; ch <= 10; ch++) {
        if ((mask & (1u << (uint32_t)ch)) != 0u) {
            *lite = 1;
            return ch;
        }
    }
    for (ch = 0; ch <= 6; ch++) {
        if ((mask & (1u << (uint32_t)ch)) != 0u) {
            *lite = 0;
            return ch;
        }
    }
    *lite = 0;
    return -1;
}

am_pwm_dma_chain_t *am_pwm_dma_rpi4_open(uint32_t mask, uint64_t lap_ticks,
                                         uint64_t ms_ticks,
                                         uint32_t hold_r, uint32_t hold_l)
{
    int lite = 0;
    int ch;
    uintptr_t last;

    if (g_bound) {
        return &g_chain;
    }
    g_bound = 1;
    am_pwm_dma_chain_bind(&g_chain, &g_store, &g_mmio_port,
                          AM_PWM_DMA_NSEG, AM_PWM_DMA_SEG_PAIRS,
                          lap_ticks, ms_ticks, hold_r, hold_l);
    g_chain.mask = mask;
    ch = pick_channel(mask, &lite);
    if (ch < 0) {
        g_chain.reason = AM_PWM_DMA_REASON_NO_CHANNEL;
        g_chain.reason_word = mask;
        g_chain.state = AM_PWM_DMA_FAILED;
        return &g_chain;
    }
    g_chain.channel = ch;
    g_chain.lite = lite;
    /* F-AD15: PAGE/PAGELITE are 0, so the engine reaches the first GB only. */
    last = (uintptr_t)&g_store + sizeof(g_store) - 1u;
    if (last >= (uintptr_t)AM_PWM_DMA_RAM_LIMIT) {
        g_chain.reason = AM_PWM_DMA_REASON_RANGE;
        g_chain.reason_word = (uint32_t)last;
        g_chain.state = AM_PWM_DMA_FAILED;
    }
    return &g_chain;
}

void am_pwm_dma_rpi4_dreq_disable(void)
{
    __asm__ volatile("dsb sy" ::: "memory");
    MMIO32(PWM_DMAC) = PWM_DMAC_THRESHOLDS;
    pwm_space();
}
