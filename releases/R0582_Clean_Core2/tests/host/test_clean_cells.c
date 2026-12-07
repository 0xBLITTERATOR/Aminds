/*
 * test_clean_cells.c - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule
 * "L1: parte appena pulito (Recommended)"; releases/R0582_Clean_Core2/specs/clean_core2.md revision 3, CC-6, CC-7, CC-11, CC-15.2, CC-15.14).
 * Model in force: Opus 5.5 (gate-new-mechanism-implementation). WRITTEN BEFORE THE CODE (run RED against the unchanged tree: it does not build there).
 * THE PURE HELPERS OF THE CLEAN ON CORE 2, on the REAL header src/hal/rpi4/smp_flip_cells.h and the REAL driver header am_fb_rpi4.h (its clean-range
 * helper am_fb_rpi4_clean_rows), host-built with -fsanitize=undefined (a shift of 1u by an index >= 32 is caught, CC-7.3 N-5 (a)):
 *   T-LAYOUT  ctl 96 of 128 bytes (fb_base @72, clean_len @80, clean_stride @88), stat 16 + 46 x 8 = 384 = FC_STAT_SPAN, FS_NV 46, FC_STATE_SPAN_FAULT 3
 *             (a new value of the existing word FS_STATE, whose values were 0-2), FC_REFUSED outside every index (CC-7.1, CC-7.2, CC-7.3);
 *   T-RANGE   (CC-15.2) every geometry the driver can grant - the tall 784 x 572 and the 512 forms 784 / 672 / 640 wide, the firmware's pitch and a
 *             padded one, nbuf 5 and 6, every idx, strides 32 / 64 / 128 - through fc_ctl_fill_clean (the helper fc_start calls) and then
 *             fc2_clean_span (core 2's): (addr, len) equal the driver's own base + idx x height x pitch (= the post's y = idx x height, times the
 *             pitch) and am_fb_rpi4_clean_rows(fb) x pitch; the span never reaches the tall frame's black rows 568..571 nor the next buffer; a bad
 *             idx (nbuf, 7, 31, 32, 0xFFFFFFFF), a misaligned base, height x pitch or clean_len, clean_len > height x pitch, a stride 0 and nbuf above
 *             FC_MAXBUF are refused by the filling (which then writes nothing) or by the span; M-LEN-1, M-LEN-ROW, M-BASE, M-ALIGN, M-FILL die here;
 *   T-ACCT    (CC-15.14 (a)) the window accounting: cleans of 100, 300 and 200 us leave the window maximum at 300, the reset leaves 0 (M-FCMAX0); a
 *             take whose newest publication's sequence is not the clean mark adds one to the late count, a take after a clean that the target
 *             fell inside adds one too, a take of a clean publication adds none (FS_CLN_LATE, CC-11.1);
 *   T-MARK    (CC-6) the head check returns the NEWEST slot's span when the head differs from the mark, nothing when it equals it; a re-published
 *             buffer index under a new sequence is cleaned again (M-IDX); a batch of two cleans the newer only (M-OLD); a refused span sets the
 *             sticky fault and never marks (M-REFUSED);
 *   T-TAKE    (CC-4.5, CC-7.3, CC-8.2 L1) fc2_take_read_l1 is fc2_take_read's rule (tail = head, the older fdrop, busy) with the span checked
 *             BEFORE the busy mark: a refused slot returns FC_REFUSED, is never marked busy, drops every unconsumed publication (fdrop),
 *             counts a repeat (frep) and moves tail to head (its reservation released by the caller's commit); fc2_needs_clean says whether
 *             the taken publication still needs its clean (M-TAKE).
 * Usage: built and run by run_clean_cells.sh; exit 0 iff every check passes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

_Static_assert(sizeof(fc_ctl_t) == 96u, "R0582 CC-7.1: ctl 96 of 128");
_Static_assert(offsetof(fc_ctl_t, fb_base) == 72u && offsetof(fc_ctl_t, clean_len) == 80u && offsetof(fc_ctl_t, clean_stride) == 88u, "R0582 CC-7.1: the order");
_Static_assert(FS_NV == 46 && sizeof(fc_stat_t) == FC_STAT_SPAN, "R0582 CC-7.2: the stat span is full, 384 of 384");

typedef struct { uint32_t width, height, pitch, tall; } geo_t;

static uint64_t g_quiet;   /* a check line is printed for every geometry only once per (geometry, stride): the idx sweep is counted, not printed */

/* the driver's own numbers for one buffer, from the REAL header: the post's offset y = idx x height (smp_flip_worker_main.c fw_post's argument) times the pitch,
 * and the clean's length am_fb_rpi4_clean_rows(fb) x pitch (R0581's rule, ADR-0058 A6.D4) */
static void driver_span(const geo_t *g, uint64_t base, uint32_t idx, uint64_t *addr, uint64_t *len)
{
    am_fb_rpi4_t fb;
    memset(&fb, 0, sizeof fb);
    fb.height = g->height; fb.pitch = g->pitch; fb.width = g->width; fb.tall = g->tall;
    *addr = base + (uint64_t)(idx * fb.height) * fb.pitch;
    *len = (uint64_t)am_fb_rpi4_clean_rows(&fb) * fb.pitch;
}

static void fill_ctl(fc_ctl_t *c, const geo_t *g, uint32_t nbuf)
{
    memset(c, 0x5A, sizeof *c);   /* poison: the filling must write the three words, nothing must depend on zeroes */
    c->nbuf = nbuf; c->height = g->height; c->pitch_bytes = g->pitch;
}

static void t_layout(void)
{
    printf("--- T-LAYOUT\n");
    CHECK(sizeof(fc_ctl_t) == 96u && offsetof(fc_ctl_t, fb_base) == 72u && offsetof(fc_ctl_t, clean_len) == 80u && offsetof(fc_ctl_t, clean_stride) == 88u,
          "ctl: 96 of 128 bytes, fb_base @72, clean_len @80, clean_stride @88 (CC-7.1)");
    CHECK(FS_NV == 46 && FS_CLN_LATE == 44 && FS_CLN_MAX == 45 && sizeof(fc_stat_t) == 384u && FC_STAT_SPAN == 384u,
          "stat: FS_CLN_LATE 44, FS_CLN_MAX 45, FS_NV 46, 16 + 46 x 8 = 384 = FC_STAT_SPAN (the span full, CC-7.2)");
    CHECK(FC_STATE_SPAN_FAULT == 3u && FC_STATE_NONE == 0u && FC_STATE_ANCHORED == 1u && FC_STATE_UNANCHORED == 2u,
          "FS_STATE's values: 0, 1, 2 as before, and FC_STATE_SPAN_FAULT = 3 (CC-7.3, a new value of the existing word)");
    CHECK(FC_REFUSED != FC_NONE && FC_REFUSED >= FC_MAXBUF, "FC_REFUSED (0x%X) is neither FC_NONE nor a buffer index", FC_REFUSED);
}

static void t_range(void)
{
    static const geo_t gs[] = {
        { 784u, 572u, 3136u, 1u }, { 784u, 572u, 3200u, 1u },            /* the tall frame (R0581), the firmware's pitch and a padded one */
        { 784u, 512u, 3136u, 0u }, { 784u, 512u, 3200u, 0u },            /* the shipped wide 512 frame (R0580) */
        { 672u, 512u, 2688u, 0u }, { 672u, 512u, 2752u, 0u },            /* A3's first fall-back */
        { 640u, 512u, 2560u, 0u }, { 640u, 512u, 2624u, 0u },            /* the standard window */
    };
    static const uint32_t strides[] = { 32u, 64u, 128u };
    static const uint64_t bases[] = { 0x3E876000ull, 0x3C100000ull, 0x100000000ull };   /* page-aligned grants; one above 4 GiB: the arithmetic is 64-bit */
    unsigned gi, si, bi, nb;
    printf("--- T-RANGE (fc_ctl_fill_clean, then fc2_clean_span, against the driver's own base + idx x height x pitch and clean_rows x pitch)\n");
    for (gi = 0; gi < sizeof gs / sizeof gs[0]; gi++) for (si = 0; si < 3u; si++) {
        const geo_t *g = &gs[gi]; const uint32_t st = strides[si];
        const uint64_t buf = (uint64_t)g->height * g->pitch;
        int aligned = (buf % st) == 0u;
        uint32_t nok = 0u, nall = 0u, black = 0u, next = 0u, refusedbad = 0u, fillok = 1u;
        for (bi = 0; bi < 3u; bi++) for (nb = 5u; nb <= 6u; nb++) {
            fc_ctl_t c; uint32_t idx; uint64_t a0, l0;
            fill_ctl(&c, g, nb);
            driver_span(g, bases[bi], 0u, &a0, &l0);
            {
                int r = fc_ctl_fill_clean(&c, bases[bi], l0, st, g->height, g->pitch, nb);
                int want = aligned && (l0 % st) == 0u;
                if (r != want) fillok = 0u;
                if (!r) { if (c.clean_stride != 0x5A5A5A5Au || c.fb_base != 0x5A5A5A5A5A5A5A5Aull || c.clean_len != 0x5A5A5A5A5A5A5A5Aull) fillok = 0u; continue; }
                if (c.fb_base != bases[bi] || c.clean_len != l0 || c.clean_stride != st) fillok = 0u;
            }
            for (idx = 0; idx < nb; idx++) {
                uint64_t a, l, da, dl;
                nall++;
                driver_span(g, bases[bi], idx, &da, &dl);
                if (!fc2_clean_span(&c, idx, &a, &l)) continue;
                if (a == da && l == dl) nok++;
                if (g->tall) {   /* the black rows 568..571 of this buffer: [a + 568 x pitch, a + 572 x pitch) must lie outside [a, a + l) */
                    if (a + l > a + 568u * (uint64_t)g->pitch) black++;
                }
                if (a + l > da + buf) next++;   /* never past this buffer's end into the next */
            }
            {   static const uint32_t bad[] = { 5u, 6u, 7u, 31u, 32u, 33u, 0xFFFFFFFFu };
                unsigned i; uint64_t a = 0x1234u, l = 0x5678u;
                for (i = 0; i < sizeof bad / sizeof bad[0]; i++) {
                    if (bad[i] < nb) continue;
                    if (fc2_clean_span(&c, bad[i], &a, &l) != 0 || a != 0x1234u || l != 0x5678u) refusedbad++;
                }
            }
        }
        if (!aligned) {
            CHECK(fillok && nok == 0u, "%s %u x %u pitch %u, stride %u: height x pitch (%llu) is not a multiple of the stride: the filling refuses (writes nothing), nothing is cleaned",
                  g->tall ? "tall" : "512", g->width, g->height, g->pitch, st, (unsigned long long)buf);
            continue;
        }
        CHECK(fillok && nok == nall && black == 0u && next == 0u && refusedbad == 0u,
              "%s %u x %u pitch %u, stride %u: %u spans (3 bases x nbuf 5, 6 x every idx) equal the driver's base + idx x %u x %u and clean_rows x pitch = %u x %u; black rows 568.. never covered (%u); never past the buffer (%u); bad indexes refused (%u wrong)",
              g->tall ? "tall" : "512", g->width, g->height, g->pitch, st, nok, g->height, g->pitch, g->tall ? 568u : g->height, g->pitch, black, next, refusedbad);
    }
    {   /* the refusals of the filling (CC-7.4) and of the span (CC-7.3), one by one, on the tall frame at stride 64 */
        const geo_t *g = &gs[0]; fc_ctl_t c; uint64_t a, l, base = 0x3E876000ull, len = 568u * 3136ull, buf = 572u * 3136ull;
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base, len, 64u, 572u, 3136u, 5u) == 1 && c.fb_base == base && c.clean_len == len && c.clean_stride == 64u,
              "fill: the tall frame's numbers accepted: fb_base 0x%llx, clean_len %llu = 568 x 3,136, clean_stride 64", (unsigned long long)base, (unsigned long long)len);
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base + 4u, len, 64u, 572u, 3136u, 5u) == 0 && c.clean_stride == 0x5A5A5A5Au, "fill: a base 4 bytes off a line is refused, nothing written (M-ALIGN)");
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base + 32u, len, 64u, 572u, 3136u, 5u) == 0 && c.fb_base == 0x5A5A5A5A5A5A5A5Aull, "fill: a base half a line off is refused, nothing written (M-ALIGN)");
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base, len - 4u, 64u, 572u, 3136u, 5u) == 0, "fill: a clean_len that is not a multiple of the stride is refused (M-ALIGN)");
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base, len, 64u, 572u, 3136u - 4u, 5u) == 0, "fill: a height x pitch that is not a multiple of the stride is refused (M-ALIGN)");
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base, buf + 64u, 64u, 572u, 3136u, 5u) == 0, "fill: clean_len > height x pitch is refused (M-ALIGN)");
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base, buf, 64u, 572u, 3136u, 5u) == 1, "fill: clean_len = height x pitch (a 512 frame's rule) is accepted at the limit");
        fill_ctl(&c, g, 5u);
        CHECK(fc_ctl_fill_clean(&c, base, len, 0u, 572u, 3136u, 5u) == 0, "fill: a stride of 0 is refused (no division by zero, Gate 3's addition: notes F-G3-2)");
        fill_ctl(&c, g, 7u);
        CHECK(fc_ctl_fill_clean(&c, base, len, 64u, 572u, 3136u, 7u) == 0, "fill: nbuf above FC_MAXBUF (7) is refused, so the span's idx < nbuf keeps 1u << idx defined (Gate 3's addition: notes F-G3-2)");
        /* the span's own refusals: a ctl that the filling would refuse, written by hand (the run-time path never sees one: CC-7.3) */
        fill_ctl(&c, g, 5u); c.fb_base = base + 64u; c.clean_len = len; c.clean_stride = 64u;
        CHECK(fc2_clean_span(&c, 4u, &a, &l) == 1 && a == base + 64u + 4u * buf && l == len, "span: idx 4 of 5 at a shifted (still aligned) base: base + 4 x 572 x 3,136");
        c.fb_base = base + 8u;
        CHECK(fc2_clean_span(&c, 0u, &a, &l) == 0, "span: a misaligned fb_base refused");
        c.fb_base = base; c.clean_len = len + 8u;
        CHECK(fc2_clean_span(&c, 0u, &a, &l) == 0, "span: a misaligned clean_len refused");
        c.clean_len = buf + 64u;
        CHECK(fc2_clean_span(&c, 0u, &a, &l) == 0, "span: clean_len > height x pitch refused");
        c.clean_len = len; c.clean_stride = 0u;
        CHECK(fc2_clean_span(&c, 0u, &a, &l) == 0, "span: a stride of 0 refused");
        c.clean_stride = 64u; c.height = 572u; c.pitch_bytes = 3136u + 4u;
        CHECK(fc2_clean_span(&c, 1u, &a, &l) == 0, "span: idx 1 at a pitch that puts the buffer's start off a line (3,140 x 572) refused");
    }
}

static void t_acct(void)
{
    fc2k_t k;
    printf("--- T-ACCT (CC-15.14 (a): the window's longest clean, the late count)\n");
    fc2k_init(&k);
    CHECK(k.clean_seq == 0u && k.late == 0u && k.max_us == 0u && k.span_fault == 0u && k.tgt_in_clean == 0u, "fc2k_init: the mark 0 (= head and tail at start), late 0, max 0, no fault, no target inside a clean");
    fc2_clean_time(&k, 100u); fc2_clean_time(&k, 300u); fc2_clean_time(&k, 200u);
    CHECK(k.max_us == 300u, "cleans of 100, 300 and 200 us: the window maximum is 300 (M-FCMAX0: %llu)", (unsigned long long)k.max_us);
    fc2_clean_win_reset(&k);
    CHECK(k.max_us == 0u, "the window reset: the maximum is 0");
    fc2_clean_time(&k, 50u);
    CHECK(k.max_us == 50u, "after the reset a clean of 50 us: the maximum is 50 (the window's own, not the boot's)");
    fc2_clean_after(&k, 1000u, 2000u);
    CHECK(k.tgt_in_clean == 0u, "a clean that ends (t 1000) before the target (2000): the target did not fall inside it");
    fc2_clean_after(&k, 2000u, 2000u);
    CHECK(k.tgt_in_clean == 1u, "a clean that ends at the target: the target fell inside it (it is served at the clean's end)");
    k.tgt_in_clean = 0u; fc2_clean_after(&k, (uint64_t)-5, 3u);
    CHECK(k.tgt_in_clean == 0u, "the comparison is on the difference (a counter just before its wrap, the target just after): not inside");
}

static void publish(fc_pub_t *P, uint64_t *head, uint32_t idx)
{
    P->slot_idx[*head % FC_Q] = idx; P->slot_t[*head % FC_Q] = 0u; (*head)++;
    atomic_store_explicit(&P->head, *head, memory_order_release);
}

static void t_mark_take(void)
{
    static fc_pub_t P; fc2_t s; fc2k_t k; fc_ctl_t c; uint64_t head = 0u, h, a, l, h2; uint32_t idx;
    const geo_t g = { 784u, 572u, 3136u, 1u };
    const uint64_t base = 0x3E876000ull, buf = 572u * 3136ull, len = 568u * 3136ull;
    printf("--- T-MARK and T-TAKE (CC-4.5, CC-6, CC-7.3, CC-8.2 L1)\n");
    memset(&P, 0, sizeof P); fill_ctl(&c, &g, 5u);
    (void)fc_ctl_fill_clean(&c, base, len, 64u, 572u, 3136u, 5u);
    memset(&s, 0, sizeof s); s.nbuf = 5u; s.busy = 1u; fc2k_init(&k);
    h = 99u;
    CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 0 && h == 0u, "the head check at start: head 0 = the mark 0, nothing to clean (and the head seen is reported: 0)");
    publish(&P, &head, 2u);
    CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 1 && h == 1u && a == base + 2u * buf && l == len, "one publication of buffer 2: the head check returns sequence 1 and buffer 2's span");
    fc2_clean_mark(&k, h);
    CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 0 && k.clean_seq == 1u, "after the mark (1) the same head needs nothing");
    idx = fc2_take_read_l1(&s, &k, &P, &c, &h2);
    CHECK(idx == 2u && h2 == 1u && s.tail == 1u && (s.busy & (1u << 2)) && s.fdrop == 0u && !fc2_needs_clean(&k, h2) && k.late == 0u,
          "the take of the cleaned publication: buffer 2, tail 1, busy, no fdrop, no clean needed, not late");
    publish(&P, &head, 3u); publish(&P, &head, 4u);
    CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 1 && h == 3u && a == base + 4u * buf, "a batch of two (3, 4): the head check cleans the NEWER (buffer 4, sequence 3), never the older (M-OLD)");
    fc2_clean_mark(&k, h);
    publish(&P, &head, 2u);   /* buffer 2 re-published under a new sequence */
    CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 1 && h == 4u && a == base + 2u * buf, "buffer 2 re-published (sequence 4): it is cleaned AGAIN - the mark is the sequence, not the index (M-IDX)");
    idx = fc2_take_read_l1(&s, &k, &P, &c, &h2);
    CHECK(idx == 2u && h2 == 4u && s.tail == 4u && s.fdrop == 2u && fc2_needs_clean(&k, h2) && k.late == 1u,
          "the target before that clean ran: the take is buffer 2 (sequence 4), the two older dropped (fdrop 2), it NEEDS its clean (L1: cleaned now, posted at its end), late +1 (M-TAKE)");
    fc2_clean_mark(&k, h2);
    CHECK(!fc2_needs_clean(&k, h2), "after the take-time clean's mark, nothing is needed");
    publish(&P, &head, 1u);
    CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 1 && h == 5u, "a publication of buffer 1 (sequence 5) seen in the spin");
    fc2_clean_mark(&k, h); fc2_clean_after(&k, 10u, 10u);
    idx = fc2_take_read_l1(&s, &k, &P, &c, &h2);
    CHECK(idx == 1u && !fc2_needs_clean(&k, h2) && k.late == 2u && k.tgt_in_clean == 0u,
          "the target fell inside that clean: the take (its end) finds it clean, needs nothing, but counts late (+1) and clears the flag");
    idx = fc2_take_read_l1(&s, &k, &P, &c, &h2);
    CHECK(idx == FC_NONE && s.frep == 1u && k.late == 2u, "the next target with nothing new: a repeat (frep 1), not late");
    /* the refused span (CC-7.3): an index outside the grant in a slot */
    {
        uint32_t busy0, f0 = (uint32_t)s.fdrop, r0 = (uint32_t)s.frep; uint64_t seq0 = k.clean_seq;
        publish(&P, &head, 40u);   /* idx 40 >= 32: 1u << 40 would be undefined; UBSan watches */
        CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 0 && k.span_fault == 1u && k.clean_seq == seq0 && h == 6u,
              "a slot holding index 40 (outside the grant): the head check refuses, the fault is set, the mark is NOT advanced (stays %llu) (M-REFUSED)", (unsigned long long)seq0);
        busy0 = s.busy;
        idx = fc2_take_read_l1(&s, &k, &P, &c, &h2);
        CHECK(idx == FC_REFUSED && s.busy == busy0 && s.tail == 6u && s.fdrop == f0 + 1u && s.frep == r0 + 1u && k.clean_seq == seq0 && k.late == 2u,
              "its take: FC_REFUSED, never marked busy (busy 0x%x), tail 6 (the reservation released by the caller's commit), fdrop +1, frep +1, not marked, not late", busy0);
        publish(&P, &head, 0u); publish(&P, &head, 7u);
        idx = fc2_take_read_l1(&s, &k, &P, &c, &h2);
        CHECK(idx == FC_REFUSED && s.busy == busy0 && s.tail == 8u && s.fdrop == f0 + 3u, "a valid publication followed by a refused one: the newest is refused, both dropped (fdrop +2), nothing busy");
        publish(&P, &head, 3u);
        CHECK(fc2_clean_next(&k, &P, &c, &h, &a, &l) == 1 && h == 9u && a == base + 3u * buf && k.span_fault == 1u, "the next valid publication is cleaned as usual; the fault stays (sticky)");
    }
}

int main(void)
{
    printf("=== R0582 test_clean_cells: the clean on core 2's pure helpers, on the real header (ADR-0084 A-4; CC-6, CC-7, CC-11, CC-15.2, CC-15.14) ===\n");
    t_layout();
    t_range();
    t_acct();
    t_mark_take();
    (void)g_quiet;
    printf("test_clean_cells: %s (%d checks, %d failed)\n", fails ? "FAILURES" : "every case as declared", checks, fails);
    return fails ? 1 : 0;
}
