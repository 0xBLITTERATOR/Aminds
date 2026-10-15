/*
 * smp_flip_worker_main.c - R0546 Gate 1 revision 4 PROTOTYPE (non-normative; Gate 3 writes the real unit).  It carries the instrument of SPEC 4.2: the anchor with its gate,
 * the target loop with the hold of 2P + m, the echo check, the exact extremes and the 4 us / 100 us histograms (in the unit's own .bss symbol `fw_hist`, written and read by core 2 only,
 * so the stack bound survives), the re-anchor schedule, the health query timed on the product schedule, the seqlock publication, and the calibration program of SPEC 9.2 (step 0, then Phase A
 * with two posts a period; Phase B is gone: Francesco's F-2 (b)).  Shape only: the F-rules (ADR-0084 D2) are tested against this unit's code as linked.  It includes the C library's two headers and its own
 * cells header; it reads cntpct_el0 and cntfrq_el0; it touches the mailbox through ONE noinline function holding the three register addresses; it calls nothing else.
 */
#include <stdint.h>
#include <stddef.h>
#include "smp_flip_cells.h"

#define MMIO32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define FW_MBOX_READ   0xFE00B880u
#define FW_MBOX_STATUS 0xFE00B898u
#define FW_MBOX_WRITE  0xFE00B8A0u
#define FW_TAG_SET_VIRT_OFFSET 0x00048009u
#define FW_TAG_SET_VSYNC       0x0004800Eu
#define FW_TAG_GET_TEMP        0x00030006u
#define FW_TAG_GET_THROTTLED   0x00030046u
#define SK_BINS 300u      /* fskew: 4 us bins over [-200, +1000) us */
#define RT_BINS 300u      /* frt:   4 us bins over [0, 1200) us */
#define PH_BINS 200u      /* fph:   100 us bins over [0, 20000) us */

static volatile uint32_t fw_mbox[48] __attribute__((aligned(64)));   /* Gate 2 attempt 3 N1: whole 64-byte lines only (dc civac covers lines other cores may write) */
_Static_assert(sizeof(fw_mbox) % 64u == 0u, "fw_mbox must be a whole number of 64-byte cache lines");
/* the unit's own statistics arrays: core 2 writes and reads them, nothing else does; F10 allow-lists this symbol (ADR-0084 D2) */
static struct { uint32_t sk[SK_BINS]; uint32_t rt[RT_BINS]; uint32_t ph[PH_BINS]; } fw_hist;

static inline __attribute__((always_inline)) uint64_t fw_now(void) { uint64_t t; __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t) :: "memory"); return t; }
static inline __attribute__((always_inline)) uint64_t fw_freq(void) { uint64_t t; __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(t)); return t; }
static inline __attribute__((always_inline)) void fw_clean_inval(void)
{
    uintptr_t p = (uintptr_t)fw_mbox, end = p + sizeof(fw_mbox);
    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += 64u) __asm__ volatile("dc civac, %0" :: "r"(p) : "memory");
    __asm__ volatile("dsb sy\n\tisb" ::: "memory");
}

__attribute__((noinline)) static int fw_mbox_call(void)
{
    uint32_t addr = (((uint32_t)(uintptr_t)fw_mbox) & 0x3FFFFFFFu) | 0xC0000000u;
    uint32_t msg = (addr & ~0xFu) | 8u, got;
    fw_clean_inval();
    while (MMIO32(FW_MBOX_STATUS) & 0x80000000u) { }
    MMIO32(FW_MBOX_WRITE) = msg;
    for (;;) {
        while (MMIO32(FW_MBOX_STATUS) & 0x40000000u) { }
        got = MMIO32(FW_MBOX_READ);
        if ((got & 0xFu) == 8u) break;
    }
    fw_clean_inval();
    return fw_mbox[1] == 0x80000000u;
}

/* "set virtual offset": returns the echoed y, or 0xFFFFFFFF if the call failed.  The wiki: "The response may not be the same as the request so it must be checked. May be the previous offset or 0 for unsupported." */
static inline __attribute__((always_inline)) uint32_t fw_set_offset(uint32_t y)
{
    fw_mbox[1] = 0; fw_mbox[2] = FW_TAG_SET_VIRT_OFFSET; fw_mbox[3] = 8; fw_mbox[4] = 0; fw_mbox[5] = 0; fw_mbox[6] = y; fw_mbox[7] = 0;
    fw_mbox[0] = 8u * 4u;
    return fw_mbox_call() ? fw_mbox[6] : 0xFFFFFFFFu;
}
static inline __attribute__((always_inline)) int fw_tag_vsync(uint64_t *ret)
{
    int ok;
    fw_mbox[1] = 0; fw_mbox[2] = FW_TAG_SET_VSYNC; fw_mbox[3] = 4; fw_mbox[4] = 0; fw_mbox[5] = 0; fw_mbox[6] = 0;
    fw_mbox[0] = 7u * 4u;
    ok = fw_mbox_call();
    *ret = fw_now();
    return ok;
}
static inline __attribute__((always_inline)) int fw_health(uint32_t *temp, uint32_t *thr)
{
    int ok;
    fw_mbox[1] = 0; fw_mbox[2] = FW_TAG_GET_TEMP; fw_mbox[3] = 8; fw_mbox[4] = 0; fw_mbox[5] = 0; fw_mbox[6] = 0;
    fw_mbox[7] = FW_TAG_GET_THROTTLED; fw_mbox[8] = 4; fw_mbox[9] = 0; fw_mbox[10] = 0; fw_mbox[11] = 0;
    fw_mbox[0] = 12u * 4u;
    ok = fw_mbox_call();
    *temp = fw_mbox[6]; *thr = fw_mbox[10];
    return ok;
}

/* ---- statistics ---- */
typedef struct {
    uint64_t fl, fskip, fsync, fmis, late, early, win_no, hfail, fancbad, fage_sum, fage_n, fage_max, sp_n, sp_sum_unused, sp_max, sp_last;
    int64_t sk_min, sk_max, fanc_max; uint64_t rt_min, rt_max, hrt_min, hrt_max, n_sk, n_rt, n_ph;
} fw_win_t;

static inline __attribute__((always_inline)) void fw_win_reset(fw_win_t *w)
{
    uint32_t i;
    w->fage_sum = 0; w->fage_n = 0; w->fage_max = 0; w->sp_n = 0; w->sp_max = 0;
    w->sk_min = INT64_MAX; w->sk_max = INT64_MIN; w->rt_min = UINT64_MAX; w->rt_max = 0; w->hrt_min = UINT64_MAX; w->hrt_max = 0;
    w->fanc_max = 0; w->n_sk = 0; w->n_rt = 0; w->n_ph = 0;
    for (i = 0; i < SK_BINS; i++) fw_hist.sk[i] = 0;   /* plain loops: the build at -O3 emits no memset (F4 would refuse one); checked without any barrier */
    for (i = 0; i < RT_BINS; i++) fw_hist.rt[i] = 0;
    for (i = 0; i < PH_BINS; i++) fw_hist.ph[i] = 0;
}
/* the bin (by cumulative count) holding the num/den quantile of total samples */
static inline __attribute__((always_inline)) uint32_t fw_pct(const uint32_t *h, uint32_t n, uint64_t total, uint32_t num, uint32_t den)
{
    uint64_t want = (total * num + den - 1u) / den, acc = 0; uint32_t i, res = n - 1u, found = 0;
    for (i = 0; i < n; i++) { acc += h[i]; if (!found && acc >= want) { res = i; found = 1; } }
    return res;
}
static inline __attribute__((always_inline)) void fw_add_hist(uint32_t *h, uint32_t n, int64_t bin)
{
    if (bin < 0) bin = 0;
    if (bin >= (int64_t)n) bin = (int64_t)n - 1;
    h[bin]++;
}

/* publish the window under the seqlock: odd sequence while writing (plain load, plain store: no read-modify-write, ADR-0081 D4 rule 7), a release fence before the data */
static inline __attribute__((always_inline)) void fw_publish(fc_stat_t *st, const fw_win_t *w, uint64_t mf, uint64_t state, uint64_t step, uint64_t period_us, uint64_t r12,
                                                                  uint64_t temp, uint64_t thr, uint64_t tread, uint64_t sp_med)
{
    uint64_t s = atomic_load_explicit(&st->seq, memory_order_relaxed);
    atomic_store_explicit(&st->seq, s + 1u, memory_order_relaxed);
    atomic_thread_fence(memory_order_release);
    st->v[FS_STATE] = state; st->v[FS_FL] = w->fl; st->v[FS_FSKIP] = w->fskip; st->v[FS_FSYNC] = w->fsync; st->v[FS_FMIS] = w->fmis; st->v[FS_LATE] = w->late; st->v[FS_EARLY] = w->early;
    st->v[FS_WIN] = w->win_no; st->v[FS_STEP] = step;
    st->v[FS_FAGE_MEAN] = w->fage_n ? w->fage_sum / w->fage_n : 0; st->v[FS_FAGE_MAX] = w->fage_max;
    st->v[FS_PH5] = 100u * fw_pct(fw_hist.ph, PH_BINS, w->n_ph, 5, 100); st->v[FS_PH50] = 100u * fw_pct(fw_hist.ph, PH_BINS, w->n_ph, 50, 100); st->v[FS_PH95] = 100u * fw_pct(fw_hist.ph, PH_BINS, w->n_ph, 95, 100);
    st->v[FS_SK_MIN] = (uint64_t)w->sk_min; st->v[FS_SK_MAX] = (uint64_t)w->sk_max;
    st->v[FS_SK_P50] = (uint64_t)((int64_t)(4u * fw_pct(fw_hist.sk, SK_BINS, w->n_sk, 50, 100)) - 200); st->v[FS_SK_P99] = (uint64_t)((int64_t)(4u * fw_pct(fw_hist.sk, SK_BINS, w->n_sk, 99, 100)) - 200);
    st->v[FS_RT_MIN] = w->rt_min; st->v[FS_RT_MAX] = w->rt_max;
    st->v[FS_RT_P50] = 4u * fw_pct(fw_hist.rt, RT_BINS, w->n_rt, 50, 100); st->v[FS_RT_P99] = 4u * fw_pct(fw_hist.rt, RT_BINS, w->n_rt, 99, 100);
    st->v[FS_HRT_MIN] = w->hrt_min; st->v[FS_HRT_MAX] = w->hrt_max; st->v[FS_FANC_MAX] = (uint64_t)w->fanc_max;
    st->v[FS_HFAIL] = w->hfail; st->v[FS_FANCBAD] = w->fancbad; st->v[FS_TEMP] = temp; st->v[FS_THR] = thr; st->v[FS_TREAD] = tread; st->v[FS_SP_MED] = sp_med; st->v[FS_SP_MAX] = w->sp_max; st->v[FS_PERIOD_US] = period_us; st->v[FS_R12] = r12;
    (void)mf;
    atomic_store_explicit(&st->seq, s + 2u, memory_order_release);
}

/* ONE post of buffer `idx` at the target: the timing record, the echo check (the wiki: the response may be the previous offset or 0 for unsupported), the hold or the release.
 * Returns the reply instant.  `cur` is the buffer the screen shows (S); on a mismatch S stays, the taken buffer is released at once (it never reached the screen), fmis counts (N1). */
static inline __attribute__((always_inline)) uint64_t fw_post(fc2_t *s2, fc_shared_t *S, fw_win_t *w, uint32_t idx, uint32_t *cur, uint64_t target, uint64_t slot_t,
                                                                  uint64_t mf, uint64_t period, uint64_t margin_ticks, uint32_t l_late_us, int hold_it)
{
    uint64_t ti, tr; int64_t sk; uint32_t echoed;
    ti = fw_now();
    sk = ((int64_t)(ti - target)) / (int64_t)mf;                      /* fskew, microseconds (issue minus target) */
    if (sk < w->sk_min) w->sk_min = sk;
    if (sk > w->sk_max) w->sk_max = sk;
    w->n_sk++; fw_add_hist(fw_hist.sk, SK_BINS, (sk + 200) / 4);
    if (sk > (int64_t)l_late_us) w->late++;
    if (sk < 0) w->early++;
    echoed = fw_set_offset(idx * S->ctl.height);
    tr = fw_now();                                                   /* the reply */
    {
        uint64_t rt = (tr - ti) / mf;                                /* frt, microseconds */
        if (rt < w->rt_min) w->rt_min = rt;
        if (rt > w->rt_max) w->rt_max = rt;
        w->n_rt++; fw_add_hist(fw_hist.rt, RT_BINS, (int64_t)(rt / 4));
    }
    if (slot_t) { uint64_t age = (ti - slot_t) / mf; w->fage_sum += age; w->fage_n++; if (age > w->fage_max) w->fage_max = age; }
    if (echoed != idx * S->ctl.height) {                              /* N1: the firmware did not take it: S stays, the taken buffer is released at once */
        w->fmis++;
        if (hold_it) fc2_release(s2, &S->back, idx);
        return tr;
    }
    if (hold_it) {
        if (*cur != idx) fc2_hold(s2, *cur, tr + 2u * period + margin_ticks);    /* THE HOLD, one definition: reply + 2P + m (ADR-0084 rev 3 D4.5) */
        *cur = idx;
    }
    w->fl++;
    return tr;
}

void smp_flip_worker_main(fc_shared_t *S)
{
    fc2_t s2; fw_win_t w;
    uint64_t freq = fw_freq(), mf = freq / 1000000u, period, p0, r[13], next, base, win_end, health_next, health_ms_t;
    uint64_t margin = (uint64_t)S->ctl.hold_margin_us * mf, state = 0, temp = 0, thr = 0, tread = 0, step = 0, step_end = 0, nfields = 0, next_re;
    uint32_t cur = S->ctl.shown, i, refused = 0, mode = S->ctl.mode;   /* N2: the buffer on the screen at start, written by core 0 before ctl.start */
    int64_t phi = (int64_t)(int32_t)S->ctl.phase_us * (int64_t)mf;
    s2.tail = 0u; s2.busy = 1u << S->ctl.shown; s2.nbuf = S->ctl.nbuf; s2.nheld = 0u; s2.fl = 0u; s2.fdrop = 0u; s2.frep = 0u;   /* explicit: a struct initialiser would call memset (F4 caught it) */
    w.fl = 0; w.fskip = 0; w.fsync = 0; w.fmis = 0; w.late = 0; w.early = 0; w.win_no = 0; w.sp_last = 0; w.hfail = 0; w.fancbad = 0;
    fw_win_reset(&w);

    /* ANCHOR (D5.2): twelve blocking tag calls; the period from r_2..r_12; the gate [19.5, 20.5] ms.  A refusal does NOT stop the worker (Gate 2 attempt 3, C1: no hand-back of the mailbox exists):
     * it keeps flipping on the configured period (50 Hz, 20,000 us) from the last return instant, state 2 = unanchored, and core 0 prints WARNING flip-anchor once. */
    for (i = 1; i <= 12; i++) { int ok = fw_tag_vsync(&r[i]); if (!ok) refused = 1; }
    p0 = (r[12] - r[2]) / 10u; period = p0;
    if (refused || period < 19500u * mf || period > 20500u * mf) { state = 2; period = 20000u * mf; } else state = 1;
    base = r[12]; next = base + period + (uint64_t)phi; nfields = 0;
    next_re = (uint64_t)S->ctl.reanchor0;
    win_end = fw_now() + (uint64_t)S->ctl.win_ms * 1000u * mf;
    health_ms_t = (uint64_t)S->ctl.health_ms * 1000u * mf; health_next = fw_now() + health_ms_t;
    fw_publish(&S->stat, &w, mf, state, 0, period / mf, r[12], temp, thr, tread, w.sp_n ? w.sp_last : 0);

    if (mode == FC_MODE_CAL) { step = 0; step_end = fw_now(); }
    while (atomic_load_explicit(&S->ctl.stop, memory_order_acquire) == 0) {
        uint64_t t;
        for (;;) {                                               /* spin to the target; release the holds that fall due on the way; the health query and the window */
            t = fw_now();
            if ((int64_t)(t - next) >= 0) break;
            if (fc2_next_due(&s2) <= t) (void)fc2_release_due(&s2, &S->back, t);
            if ((int64_t)(t - health_next) >= 0 && (int64_t)(next - t) > (int64_t)((uint64_t)S->ctl.h_guard_us * mf)) {
                uint32_t tp, th; uint64_t h0 = fw_now(), h1;
                if (fw_health(&tp, &th)) { temp = tp; thr = th; tread = fw_now(); } else w.hfail++;   /* C4: a failed query keeps the last reading; hfail and the reading's age (hage_ms) are published */
                h1 = fw_now() - h0; h1 /= mf;
                if (h1 < w.hrt_min) w.hrt_min = h1;
                if (h1 > w.hrt_max) w.hrt_max = h1;
                health_next = fw_now() + health_ms_t;
            }
            if (mode == FC_MODE_PRODUCT && (int64_t)(t - win_end) >= 0) {
                w.win_no++;
                fw_publish(&S->stat, &w, mf, state, 0, period / mf, r[12], temp, thr, tread, w.sp_n ? w.sp_last : 0);
                fw_win_reset(&w); win_end = t + (uint64_t)S->ctl.win_ms * 1000u * mf;
            }
        }
        (void)fc2_release_due(&s2, &S->back, t);
        if (mode == FC_MODE_PRODUCT) {
            uint32_t idx = fc2_take_read(&s2, &S->pub);
            if (idx != FC_NONE) {
                uint64_t st_ = S->pub.slot_t[(s2.tail - 1u) % FC_Q];
                fc2_commit(&s2, &S->back);                        /* the reservation BEFORE the request is posted */
                (void)fw_post(&s2, S, &w, idx, &cur, next, st_, mf, period, margin, S->ctl.l_late_us, 1);
                { int64_t ph = (int64_t)((st_ - next + 4u * period) % period) / (int64_t)mf; w.n_ph++; fw_add_hist(fw_hist.ph, PH_BINS, ph / 100); }
            }
        } else {
            /* CALIBRATION (SPEC 9.2): step 0 shows the offsets in turn; Phase A (steps 1-20) posts buffer 0 at the target and buffer 1 two milliseconds later, every period.
             * The step ends by the counter; the window of the step is published with its number.  The health query runs only in the spin BEFORE an A target (above), so it cannot sit between the two posts. */
            if ((int64_t)(t - step_end) >= 0) {
                if (step > 0 || nfields > 0) { w.win_no++; fw_publish(&S->stat, &w, mf, state, step, period / mf, r[12], temp, thr, tread, w.sp_n ? w.sp_last : 0); fw_win_reset(&w); }
                step = (step >= 20u) ? 1u : step + 1u;
                if (step == 1u && nfields) { /* the sweep restarts */ }
                {
                    uint64_t secs = 6u;
                    int64_t ph_us = -10000 + 1000 * (int64_t)(step - 1u);
                    phi = ph_us * (int64_t)mf;
                    { uint64_t rr; if (fw_tag_vsync(&rr)) { base = rr; next = rr + period + (uint64_t)phi; } }       /* each step begins with a re-anchor */
                    step_end = fw_now() + secs * 1000000u * mf;
                    nfields = 0;
                    continue;
                }
            }
            {
                uint64_t t2 = next + 2000u * mf, i1, i2;
                i1 = fw_now();
                (void)fw_post(&s2, S, &w, 0u, &cur, next, 0, mf, period, margin, S->ctl.l_late_us, 0);
                while ((int64_t)(fw_now() - t2) < 0) { }
                i2 = fw_now();
                (void)fw_post(&s2, S, &w, 1u, &cur, t2, 0, mf, period, margin, S->ctl.l_late_us, 0);
                { uint64_t sp = (i2 - i1) / mf; w.sp_n++; if (sp > w.sp_max) w.sp_max = sp; w.sp_last = sp; }
            }
        }
        nfields++;
        next += period;
        /* the re-anchor schedule (D5.3): at fields n_1, 4 n_1, 12 n_1 and every 12 n_1 after; one blocking tag call made right after the period's flip reply (no offset delta: Gate 2 attempt 3, N5) */
        if (mode == FC_MODE_PRODUCT && next_re && nfields >= next_re) {
            uint64_t rr, pred; uint64_t nper;
            if (fw_tag_vsync(&rr)) {
                nper = (rr - r[12] + period / 2u) / period;
                pred = r[12] + nper * period;
                { int64_t fa = ((int64_t)(pred - rr)) / (int64_t)mf; int64_t afa = fa < 0 ? -fa : fa; if (afa > w.fanc_max) w.fanc_max = afa; }
                if (rr - r[12] > 0 && nper) { uint64_t np = (rr - r[12]) / nper; if (np >= 19500u * mf && np <= 20500u * mf) { period = np; w.fsync++; } else w.fancbad++; }
                else w.fancbad++;
                next = rr + period + (uint64_t)phi;
                if (phi < 0) w.fskip++;
            } else w.fancbad++;                           /* C1: a re-anchor outside the gate is not used; the last good period and anchor stay; core 0 prints WARNING flip-anchor once */
            next_re = (next_re < (uint64_t)S->ctl.reanchor0 * 4u) ? (uint64_t)S->ctl.reanchor0 * 4u : (next_re < (uint64_t)S->ctl.reanchor0 * 12u ? (uint64_t)S->ctl.reanchor0 * 12u : next_re + (uint64_t)S->ctl.reanchor0 * 12u);
        }
    }
    atomic_store_explicit(&S->stat.ack, 1u, memory_order_release);
}
