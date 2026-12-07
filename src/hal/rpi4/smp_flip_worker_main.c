/*
 * smp_flip_worker_main.c - R0546 (ADR-0084 D1-D5, D7, D9, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
 * A-Q6 b"; specs/flip_core.md 4.2, 4.3, 9.2): THE FLIP WORKER ON CORE 2. One C function (smp_flip_worker_main, the one target of the assembly's
 * bl) and its own mailbox transport (fw_mbox_call, noinline); every other function here is static inline __attribute__((always_inline)).
 * Compiled with -fno-lto (the F-rules read this unit's machine code in the linked ELF), -mgeneral-regs-only and -mno-outline-atomics (D1.2).
 *
 * WHAT IT DOES (SPEC 4.2): (1) configure from ctl after start; anchor on the firmware's vsync tag (12 blocking calls; the period from r2..r12,
 * gated to [19.5, 20.5] ms; a refusal does not stop it: the configured 20,000 us from r12, state UNANCHORED, D3.8); (2) loop to ctl.stop:
 * spin on the system counter to each target T = base + k P + phi, releasing the holds that fall due on the way; at T take the newest
 * publication, reserve it (store `back`), post "set virtual offset" (tag 0x00048009, y = index x height), check the echoed y (a mismatch: the
 * offset was not taken, the buffer is released at once, fmis), and hold the buffer that left the screen until t_reply + 2P + m (D4.5, the one
 * hold); (3) re-anchor at fields n_1, 4 n_1, 12 n_1 and every 12 n_1 (one tag call right after the flip's reply; a period outside the gate is
 * not used: fancbad); (4) query health once a second, only when the next target is more than H_guard away (in the calibration image only in the
 * spin before the first post of a period), and publish the reading AS IT IS READ (so the reading's age core 0 prints, hage_ms, is the age of
 * the read, not of a window); (5) publish the window statistics under the seqlock every 5 s of the counter (the product) or per step (the
 * calibration); (6) on ctl.stop store stat.ack and return. The calibration program (mode CAL, SPEC 9.2): step 0 shows the six offsets 0 ...
 * 2,560 for 2 s each, twice, publishing each echo; Phase A, steps 1-20 of 6 s, each begun by a re-anchor, posts buffer 0 at the target
 * (phi_1 = -10,000 + 1,000 (step - 1) us) and buffer 1 2,000 us after the FIRST POST'S ISSUE (a spin on the counter after the first reply),
 * every period, and loops until power-off.
 *
 * WHAT IT NEVER DOES (D1.3; rules F1-F10, tests/check_flip_worker.sh): print, touch the UART, clear .bss, enable the MMU, sev, unmask an
 * interrupt (DAIF stays all 1: no msr at all), allocate, take a lock, call memset/memcpy (state is initialised field by field and the
 * histograms cleared by plain loops), read anything core 0 writes but pub.head and its slots and ctl, or reach any data but its argument
 * block and its two allow-listed symbols fw_mbox and fw_hist. The mailbox registers appear only in fw_mbox_call.
 *
 * GATE 3 INSTRUMENT DEFINITIONS (no rule reads them; recorded in releases/R0546_Flip_Core/docs/gate3_part_a.md, open items):
 *   fL   the shortest call-to-return time, in microseconds, of the tag calls this worker made in the window (the anchor's in the first window,
 *        the re-anchors' after; 0 if none). ADR-0084 and the SPEC name `fL` "the tag's latency estimate" and give no estimator (Gate 0's binary
 *        search was not carried into D5); this is the raw quantity the worker can measure without adding calls.
 *   fsp  (calibration) the spacing of the two posts' issues: its exact maximum, and its median from a 4 us histogram over [2,000, 2,800) us held
 *        in fw_hist's phase array (unused in the calibration image, which takes no publication); a spacing at or above 2,800 us falls in the last
 *        bin and the exact maximum says so.
 *   fskew, late, early (calibration) of the A posts (the ones aimed at the target); frt of both posts.
 *
 * R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule "L1: parte appena pulito
 * (Recommended)"; releases/R0582_Clean_Core2/specs/clean_core2.md revision 3): THE PICTURE'S CLEAN IS HERE NOW, AT PUBLICATION (it was core 0's, D4.7).
 * ONE more noinline leaf, fw_clean (dsb sy; dc cvac per line over [addr, addr + len); dsb sy: CC-4.2, CC-5; rules F4, F6, F9, F11). In the product loop's
 * spin, AFTER the target check (first in every pass), the hold release, the health query and the window: the head check (fc2_clean_next: the acquire
 * load of head; a new head's NEWEST slot's span from ctl), the clean, the mark (the publication's sequence), the clean's time (the window's fcmax) and
 * whether the target fell inside it (CC-4.1, CC-4.5). At the target: fc2_take_read_l1 (the newest publication; a refused span is committed and
 * posts nothing, CC-7.3), and under L1, when the taken publication is not clean yet, ITS clean now; then back, then the post (CC-4.3: the clean is complete
 * before back and before the post). The clean is atomic: a target inside it is served at its end, late by at most C (2C when a newer publication
 * arrived during it: CC-4.5). fw_publish writes FS_CLN_LATE, FS_CLN_MAX and, once a span was refused, FS_STATE = FC_STATE_SPAN_FAULT. The calibration
 * program publishes nothing and cleans nothing (its FS_CLN_* stay 0).
 */
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#include "smp_flip_cells.h"

#define FW_MMIO32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define FW_MBOX_READ   0xFE00B880u     /* BCM2711 VideoCore mailbox 0 read (the datasheet's "Mailbox"; am_fb_rpi4.c:35-39's MBOX_*) */
#define FW_MBOX_STATUS 0xFE00B898u     /* status: bit 31 full, bit 30 empty */
#define FW_MBOX_WRITE  0xFE00B8A0u     /* mailbox 1 write */
#define FW_RESP_OK             0x80000000u   /* the property interface's success code (firmware wiki) */
#define FW_TAG_SET_VIRT_OFFSET 0x00048009u   /* "Set virtual offset" (firmware wiki): x, y; the response must be checked */
#define FW_TAG_SET_VSYNC       0x0004800Eu   /* the vsync tag (hypothesis-grade; measured to block about one period, ADR-0084 Context 3) */
#define FW_TAG_GET_TEMP        0x00030006u   /* "Get temperature" (firmware wiki) */
#define FW_TAG_GET_THROTTLED   0x00030046u   /* "Get throttled" (am_fb_rpi4.c's query, R-PO) */
#define SK_BINS 300u      /* fskew: 4 us bins over [-200, +1,000) us */
#define RT_BINS 300u      /* frt:   4 us bins over [0, 1,200) us */
#define PH_BINS 200u      /* fph:   100 us bins over [0, 20,000) us (the calibration: the spacing, 4 us bins over [2,000, 2,800) us) */
#define FW_GATE_LO_US 19500u   /* the anchor window [19.5, 20.5] ms (ADR-0084 D5.2: a gate against a 50 Hz mode, not a measurement) */
#define FW_GATE_HI_US 20500u
#define FW_PERIOD_US  20000u   /* the configured period, 50 Hz (config.txt), used when the anchor is refused (D3.8) */
#define FW_B_SPACING_US 2000u  /* Phase A: buffer 1 is posted this long after buffer 0's issue (SPEC 9.2) */
#define FW_STEP0_US   2000000u /* step 0: each offset shown 2 s (SPEC 9.2) */
#define FW_STEP_US    6000000u /* Phase A: 6 s a step (SPEC 9.2) */

/* the message buffer: whole 64-byte lines only (F10; dc civac cleans whole lines, and a line shared with another core's dirty data would be
 * written back over the VideoCore's reply). 48 words = 192 bytes, three lines (ADR-0084 D3.1: core 0's 144-byte g_mbox rounded up). */
static volatile uint32_t fw_mbox[48] __attribute__((aligned(64)));
_Static_assert(sizeof(fw_mbox) % 64u == 0u, "R0546 F10: fw_mbox must be a whole number of 64-byte cache lines");
/* the unit's own statistics arrays (3,200 bytes): core 2 writes and reads them, nothing else does; F10 allow-lists this symbol */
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

/* THE TRANSPORT (D3.1): am_fb_rpi4.c's mbox_call sequence without the audio wait hook - clean, wait for room, post on channel 8, wait for and
 * drain OUR channel's reply, clean again. The bus address is the uncached alias of fw_mbox (am_fb_rpi4.c's ARM_TO_VC_BUS). No time-out: a late
 * reply could be taken for the next transaction's (D3.8's last row). Returns 1 when the firmware set the success code. */
__attribute__((noinline)) static int fw_mbox_call(void)
{
    uint32_t addr = (((uint32_t)(uintptr_t)fw_mbox) & 0x3FFFFFFFu) | 0xC0000000u;
    uint32_t msg = (addr & ~0xFu) | 8u, got;
    fw_clean_inval();
    while (FW_MMIO32(FW_MBOX_STATUS) & 0x80000000u) { }
    FW_MMIO32(FW_MBOX_WRITE) = msg;
    for (;;) {
        while (FW_MMIO32(FW_MBOX_STATUS) & 0x40000000u) { }
        got = FW_MMIO32(FW_MBOX_READ);
        if ((got & 0xFu) == 8u) break;
    }
    fw_clean_inval();
    return fw_mbox[1] == FW_RESP_OK;
}

/* R0582 (ADR-0084 Amendment A-4.D2; specs/clean_core2.md CC-4.2, CC-5): THE CLEAN, the unit's one cache-maintenance function besides the mailbox's. A
 * noinline leaf: (1) dsb sy - the acquire load of head that observed the publication is complete before any line is cleaned (DDI 0487 D7.5.9.15: a dc by
 * VA may otherwise execute in any order with a load of another line; B2.6.9: the DSB waits for every earlier explicit memory effect); (2) one dc cvac a line
 * of `stride` bytes over [addr, addr + len), to the point of coherency; (3) dsb sy - the cleans complete and visible before back is stored and the offset
 * posted (D7.5.9.15, B2.4.1). No hook, no wfe, no other memory access (F11). Its operands come from ctl (CC-7): fb_base + idx x height x pitch, clean_len,
 * clean_stride. */
__attribute__((noinline)) static void fw_clean(uint64_t addr, uint64_t len, uint64_t stride)
{
    uint64_t p, end = addr + len;
    __asm__ volatile("dsb sy" ::: "memory");
    for (p = addr; p < end; p += stride) {
        __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

/* "set virtual offset" (x 0, y): returns the echoed y, or 0xFFFFFFFF if the call failed (the wiki: "The response may not be the same as the
 * request so it must be checked. May be the previous offset or 0 for unsupported.") */
static inline __attribute__((always_inline)) uint32_t fw_set_offset(uint32_t y)
{
    fw_mbox[1] = 0u; fw_mbox[2] = FW_TAG_SET_VIRT_OFFSET; fw_mbox[3] = 8u; fw_mbox[4] = 0u; fw_mbox[5] = 0u; fw_mbox[6] = y; fw_mbox[7] = 0u;
    fw_mbox[0] = 8u * 4u;
    return fw_mbox_call() ? fw_mbox[6] : 0xFFFFFFFFu;
}
/* the vsync tag: blocks until the firmware returns (about one period); *ret = the counter on return */
static inline __attribute__((always_inline)) int fw_tag_vsync(uint64_t *ret)
{
    int ok;
    fw_mbox[1] = 0u; fw_mbox[2] = FW_TAG_SET_VSYNC; fw_mbox[3] = 4u; fw_mbox[4] = 0u; fw_mbox[5] = 0u; fw_mbox[6] = 0u;
    fw_mbox[0] = 7u * 4u;
    ok = fw_mbox_call();
    *ret = fw_now();
    return ok;
}
/* temperature and throttle flags in one message (am_fb_rpi4_query_health's two tags) */
static inline __attribute__((always_inline)) int fw_health(uint32_t *temp, uint32_t *thr)
{
    int ok;
    fw_mbox[1] = 0u; fw_mbox[2] = FW_TAG_GET_TEMP; fw_mbox[3] = 8u; fw_mbox[4] = 0u; fw_mbox[5] = 0u; fw_mbox[6] = 0u;
    fw_mbox[7] = FW_TAG_GET_THROTTLED; fw_mbox[8] = 4u; fw_mbox[9] = 0u; fw_mbox[10] = 0u; fw_mbox[11] = 0u;
    fw_mbox[0] = 12u * 4u;
    ok = fw_mbox_call();
    *temp = fw_mbox[6]; *thr = fw_mbox[10];
    return ok;
}

/* ---- the worker's counters (cumulative) and its window (reset at each publication) ---- */
typedef struct {
    uint64_t fl, fskip, fsync, fmis, late, early, hfail, fancbad, win_no;                  /* cumulative */
    uint64_t fage_sum, fage_n, fage_max, n_sk, n_rt, n_ph, n_sp, sp_max, rt_min, rt_max, hrt_min, hrt_max, fl_min, fanc_max;
    int64_t sk_min, sk_max;                                                                 /* window */
} fw_win_t;

static inline __attribute__((always_inline)) void fw_win_reset(fw_win_t *w)
{
    uint32_t i;
    w->fage_sum = 0u; w->fage_n = 0u; w->fage_max = 0u; w->n_sk = 0u; w->n_rt = 0u; w->n_ph = 0u; w->n_sp = 0u; w->sp_max = 0u;
    w->rt_min = UINT64_MAX; w->rt_max = 0u; w->hrt_min = UINT64_MAX; w->hrt_max = 0u; w->fl_min = UINT64_MAX; w->fanc_max = 0u;
    w->sk_min = INT64_MAX; w->sk_max = INT64_MIN;
    for (i = 0u; i < SK_BINS; i++) fw_hist.sk[i] = 0u;     /* plain loops: no memset (rule F4 would refuse a call to it) */
    for (i = 0u; i < RT_BINS; i++) fw_hist.rt[i] = 0u;
    for (i = 0u; i < PH_BINS; i++) fw_hist.ph[i] = 0u;
}
/* the bin holding the num/den quantile of `total` samples (the lowest bin whose cumulative count reaches it) */
static inline __attribute__((always_inline)) uint32_t fw_pct(const uint32_t *h, uint32_t n, uint64_t total, uint32_t num, uint32_t den)
{
    uint64_t want = (total * num + den - 1u) / den, acc = 0u; uint32_t i, res = n - 1u, found = 0u;
    for (i = 0u; i < n; i++) { acc += h[i]; if (!found && acc >= want) { res = i; found = 1u; } }
    return res;
}
static inline __attribute__((always_inline)) void fw_add_hist(uint32_t *h, uint32_t n, int64_t bin)
{
    if (bin < 0) bin = 0;
    if (bin >= (int64_t)n) bin = (int64_t)n - 1;
    h[bin]++;
}

/* the seqlock's two halves (ADR-0081 D9's K cell): odd while writing, by a plain load and a plain store (ADR-0081 D4 rule 7 forbids seq++ on an
 * _Atomic), a release fence before the data, the even value release-stored after it */
static inline __attribute__((always_inline)) uint64_t fw_seq_open(fc_stat_t *st)
{
    uint64_t s = atomic_load_explicit(&st->seq, memory_order_relaxed);
    atomic_store_explicit(&st->seq, s + 1u, memory_order_relaxed);
    atomic_thread_fence(memory_order_release);
    return s;
}
static inline __attribute__((always_inline)) void fw_seq_close(fc_stat_t *st, uint64_t s) { atomic_store_explicit(&st->seq, s + 2u, memory_order_release); }

/* publish the health reading as it is read (temp, throttled, t_read, hfail) */
static inline __attribute__((always_inline)) void fw_publish_health(fc_stat_t *st, uint64_t temp, uint64_t thr, uint64_t tread, uint64_t hfail)
{
    uint64_t s = fw_seq_open(st);
    st->v[FS_TEMP] = temp; st->v[FS_THR] = thr; st->v[FS_TREAD] = tread; st->v[FS_HFAIL] = hfail;
    fw_seq_close(st, s);
}
/* publish a window: the cumulative counters, the window's statistics and its number; the histograms' percentiles are lower bin edges */
static inline __attribute__((always_inline)) void fw_publish(fc_stat_t *st, const fw_win_t *w, const fc2_t *s2, const fc2k_t *k, uint64_t state, uint64_t step,
                                                                  uint64_t period_us, uint64_t r12, int cal)
{
    uint64_t s = fw_seq_open(st);
    st->v[FS_STATE] = k->span_fault ? FC_STATE_SPAN_FAULT : state;   /* R0582 (CC-7.3): the span fault, sticky, in the existing word */
    st->v[FS_CLN_LATE] = k->late; st->v[FS_CLN_MAX] = k->max_us;   /* R0582 (CC-11.1): the clean's late takes; the window's longest clean */ st->v[FS_FL] = w->fl; st->v[FS_FDROP] = s2->fdrop; st->v[FS_FREP] = s2->frep; st->v[FS_FSKIP] = w->fskip;
    st->v[FS_FSYNC] = w->fsync; st->v[FS_FMIS] = w->fmis; st->v[FS_LATE] = w->late; st->v[FS_EARLY] = w->early; st->v[FS_WIN] = w->win_no;
    st->v[FS_STEP] = step; st->v[FS_HFAIL] = w->hfail; st->v[FS_FANCBAD] = w->fancbad; st->v[FS_PERIOD_US] = period_us; st->v[FS_R12] = r12;
    st->v[FS_FAGE_MEAN] = w->fage_n ? w->fage_sum / w->fage_n : 0u; st->v[FS_FAGE_MAX] = w->fage_max;
    if (!cal && w->n_ph) {
        st->v[FS_PH5] = 100u * fw_pct(fw_hist.ph, PH_BINS, w->n_ph, 5u, 100u);
        st->v[FS_PH50] = 100u * fw_pct(fw_hist.ph, PH_BINS, w->n_ph, 50u, 100u);
        st->v[FS_PH95] = 100u * fw_pct(fw_hist.ph, PH_BINS, w->n_ph, 95u, 100u);
    } else { st->v[FS_PH5] = 0u; st->v[FS_PH50] = 0u; st->v[FS_PH95] = 0u; }
    if (w->n_sk) {
        st->v[FS_SK_MIN] = (uint64_t)w->sk_min; st->v[FS_SK_MAX] = (uint64_t)w->sk_max;
        st->v[FS_SK_P50] = (uint64_t)((int64_t)(4u * fw_pct(fw_hist.sk, SK_BINS, w->n_sk, 50u, 100u)) - 200);
        st->v[FS_SK_P99] = (uint64_t)((int64_t)(4u * fw_pct(fw_hist.sk, SK_BINS, w->n_sk, 99u, 100u)) - 200);
    } else { st->v[FS_SK_MIN] = 0u; st->v[FS_SK_MAX] = 0u; st->v[FS_SK_P50] = 0u; st->v[FS_SK_P99] = 0u; }
    if (w->n_rt) {
        st->v[FS_RT_MIN] = w->rt_min; st->v[FS_RT_MAX] = w->rt_max;
        st->v[FS_RT_P50] = 4u * fw_pct(fw_hist.rt, RT_BINS, w->n_rt, 50u, 100u); st->v[FS_RT_P99] = 4u * fw_pct(fw_hist.rt, RT_BINS, w->n_rt, 99u, 100u);
    } else { st->v[FS_RT_MIN] = 0u; st->v[FS_RT_MAX] = 0u; st->v[FS_RT_P50] = 0u; st->v[FS_RT_P99] = 0u; }
    st->v[FS_HRT_MIN] = (w->hrt_min == UINT64_MAX) ? 0u : w->hrt_min; st->v[FS_HRT_MAX] = w->hrt_max;
    st->v[FS_FANC_MAX] = w->fanc_max; st->v[FS_FL_US] = (w->fl_min == UINT64_MAX) ? 0u : w->fl_min;
    if (cal && w->n_sp) { st->v[FS_SP_MED] = FW_B_SPACING_US + 4u * fw_pct(fw_hist.ph, PH_BINS, w->n_sp, 50u, 100u); st->v[FS_SP_MAX] = w->sp_max; }
    else { st->v[FS_SP_MED] = 0u; st->v[FS_SP_MAX] = 0u; }
    fw_seq_close(st, s);
}

/* one timed tag call: the return instant in *ret, the call-to-return time folded into the window's fL */
static inline __attribute__((always_inline)) int fw_tag_timed(fw_win_t *w, uint64_t mf, uint64_t *ret)
{
    uint64_t c = fw_now(), d; int ok = fw_tag_vsync(ret);
    d = (*ret - c) / mf;
    if (d < w->fl_min) w->fl_min = d;
    return ok;
}

/* ONE post of offset y at `target`: the issue time, fskew (if `aimed`), the round trip, the echo check. Returns 1 if the echo matched; *t_reply
 * is the counter on return. */
static inline __attribute__((always_inline)) int fw_post(fw_win_t *w, uint32_t y, uint64_t target, uint64_t mf, int64_t l_late_us, int aimed,
                                                         uint64_t *t_issue, uint64_t *t_reply)
{
    uint64_t ti, tr, rt; uint32_t echoed;
    ti = fw_now();
    if (aimed) {
        int64_t sk = ((int64_t)(ti - target)) / (int64_t)mf;           /* fskew: issue minus target, microseconds */
        if (sk < w->sk_min) w->sk_min = sk;
        if (sk > w->sk_max) w->sk_max = sk;
        w->n_sk++; fw_add_hist(fw_hist.sk, SK_BINS, (sk + 200) / 4);
        if (sk > l_late_us) w->late++;
        if (sk < 0) w->early++;
    }
    echoed = fw_set_offset(y);
    tr = fw_now();
    rt = (tr - ti) / mf;                                                 /* frt: the mailbox round trip of the offset */
    if (rt < w->rt_min) w->rt_min = rt;
    if (rt > w->rt_max) w->rt_max = rt;
    w->n_rt++; fw_add_hist(fw_hist.rt, RT_BINS, (int64_t)(rt / 4u));
    *t_issue = ti; *t_reply = tr;
    if (echoed != y) { w->fmis++; return 0; }                           /* D3.4: not taken */
    w->fl++;
    return 1;
}

/* the first target of the schedule base + k P + phi strictly after `now` */
static inline __attribute__((always_inline)) uint64_t fw_first_after(uint64_t base, uint64_t period, int64_t phi, uint64_t now)
{
    int64_t d = (int64_t)(now - base) - phi;                             /* now - (base + phi) */
    int64_t k = (d < 0) ? 0 : d / (int64_t)period + 1;
    uint64_t t = base + (uint64_t)(k * (int64_t)period + phi);
    while ((int64_t)(t - now) <= 0) t += period;
    return t;
}

void smp_flip_worker_main(fc_shared_t *S)
{
    fc2_t s2; fw_win_t w; fc2k_t k; uint64_t r[13];
    uint64_t freq, mf, period, r12, base, next, now, t, health_next, health_t, win_t, win_end, temp, thr, tread, state, nfields, next_re, re0;
    uint64_t margin, gate_lo, gate_hi, h_guard, cstride;
    int64_t phi, l_late;
    uint32_t cur, mode, i, refused;

    /* (1) configure, field by field (a struct initialiser would build a memset, which F4 refuses) */
    freq = fw_freq(); mf = freq / 1000000u; if (mf == 0u) mf = 1u;
    mode = S->ctl.mode; cur = S->ctl.shown;                              /* the buffer on the screen at start (D3.2), written before start */
    s2.tail = 0u; s2.busy = 1u << cur; s2.nbuf = S->ctl.nbuf; s2.nheld = 0u; s2.fl = 0u; s2.fdrop = 0u; s2.frep = 0u;
    w.fl = 0u; w.fskip = 0u; w.fsync = 0u; w.fmis = 0u; w.late = 0u; w.early = 0u; w.hfail = 0u; w.fancbad = 0u; w.win_no = 0u;
    fw_win_reset(&w);
    fc2k_init(&k); cstride = (uint64_t)S->ctl.clean_stride;            /* R0582 (CC-6.1, CC-7.1): the mark 0 = head = tail; the clean's line, read once */
    margin = (uint64_t)S->ctl.hold_margin_us * mf; h_guard = (uint64_t)S->ctl.h_guard_us * mf; l_late = (int64_t)S->ctl.l_late_us;
    phi = (int64_t)(int32_t)S->ctl.phase_us * (int64_t)mf;
    health_t = (uint64_t)S->ctl.health_ms * 1000u * mf; win_t = (uint64_t)S->ctl.win_ms * 1000u * mf; re0 = (uint64_t)S->ctl.reanchor0;
    gate_lo = (uint64_t)FW_GATE_LO_US * mf; gate_hi = (uint64_t)FW_GATE_HI_US * mf;
    temp = 0u; thr = 0u; tread = 0u;

    /* the anchor (D5.2): twelve blocking tag calls back to back; P0 = (r12 - r2) / 10; the gate; a refusal never stops the worker (D3.8) */
    refused = 0u;
    for (i = 1u; i <= 12u; i++) { if (!fw_tag_timed(&w, mf, &r[i])) refused = 1u; }
    period = (r[12] - r[2]) / 10u;
    if (refused || period < gate_lo || period > gate_hi) { state = FC_STATE_UNANCHORED; period = (uint64_t)FW_PERIOD_US * mf; }
    else state = FC_STATE_ANCHORED;
    r12 = r[12]; base = r12;
    now = fw_now();
    health_next = now + health_t; win_end = now + win_t;
    fw_publish(&S->stat, &w, &s2, &k, state, 0u, period / mf, r12, mode == FC_MODE_CAL);

    if (mode == FC_MODE_CAL) {
        /* ---- THE CALIBRATION PROGRAM (SPEC 9.2) ---- */
        uint32_t round, j, step;
        uint64_t ti, tr, step_end;
        next = fw_first_after(base, period, 0, fw_now());
        for (round = 1u; round <= 2u; round++) {                         /* step 0, the grant test: the six offsets, 2 s each, twice */
            for (j = 0u; j < 6u; j++) {
                uint32_t y = j * S->ctl.height, echoed;
                while ((int64_t)(fw_now() - next) < 0) { }
                echoed = fw_set_offset(y);
                if (echoed == y) w.fl++; else w.fmis++;
                {   uint64_t s = fw_seq_open(&S->stat);
                    S->stat.v[FS_ECHO0 + j] = echoed; S->stat.v[FS_S0_ROUND] = round;
                    fw_seq_close(&S->stat, s); }
                next += ((uint64_t)FW_STEP0_US * mf / period) * period;  /* a whole number of periods, about 2 s */
            }
            w.win_no++;
            fw_publish(&S->stat, &w, &s2, &k, state, 0u, period / mf, r12, 1);
        }
        step = 0u;
        for (;;) {                                                       /* Phase A: steps 1-20, looping until power-off */
            uint64_t rr; int64_t phi1;
            step = (step >= 20u) ? 1u : step + 1u;
            phi1 = (-10000 + 1000 * (int64_t)(step - 1u)) * (int64_t)mf;
            if (fw_tag_timed(&w, mf, &rr)) {                             /* each step begins with a re-anchor */
                uint64_t nper = (rr - r12 + period / 2u) / period, pred, np;
                if (nper) {
                    np = (rr - r12) / nper;
                    if (np >= gate_lo && np <= gate_hi) {
                        uint64_t k = (rr - base + period / 2u) / period;
                        int64_t fa;
                        pred = base + k * period;
                        fa = ((int64_t)(pred - rr)) / (int64_t)mf; if (fa < 0) fa = -fa;
                        if ((uint64_t)fa > w.fanc_max) w.fanc_max = (uint64_t)fa;
                        period = np; base = rr; w.fsync++;
                    } else w.fancbad++;
                } else w.fancbad++;
            } else w.fancbad++;
            now = fw_now();
            next = fw_first_after(base, period, phi1, now);
            step_end = now + (uint64_t)FW_STEP_US * mf;
            while ((int64_t)(fw_now() - step_end) < 0) {
                uint64_t i1, i2;
                for (;;) {                                               /* the spin to the A target: the health query may run here, never between the posts */
                    t = fw_now();
                    if ((int64_t)(t - next) >= 0) break;
                    if ((int64_t)(t - health_next) >= 0 && (int64_t)(next - t) > (int64_t)h_guard) {
                        uint32_t tp, th; uint64_t h0 = fw_now(), h1, hr;
                        int ok = fw_health(&tp, &th);
                        h1 = fw_now(); hr = (h1 - h0) / mf;
                        if (hr < w.hrt_min) w.hrt_min = hr;
                        if (hr > w.hrt_max) w.hrt_max = hr;
                        if (ok) { temp = tp; thr = th; tread = h1; } else w.hfail++;
                        fw_publish_health(&S->stat, temp, thr, tread, w.hfail);
                        health_next = h1 + health_t;
                    }
                }
                (void)fw_post(&w, 0u, next, mf, l_late, 1, &ti, &tr);   /* buffer 0 ("A") at the target */
                i1 = ti;
                while ((int64_t)(fw_now() - (i1 + (uint64_t)FW_B_SPACING_US * mf)) < 0) { }
                (void)fw_post(&w, S->ctl.height, 0u, mf, l_late, 0, &i2, &tr);   /* buffer 1 ("B"), 2,000 us after A's issue */
                {   uint64_t sp = (i2 - i1) / mf;
                    if (sp > w.sp_max) w.sp_max = sp;
                    w.n_sp++; fw_add_hist(fw_hist.ph, PH_BINS, ((int64_t)sp - (int64_t)FW_B_SPACING_US) / 4); }
                next += period;
                while ((int64_t)(next - fw_now()) <= 0) next += period;
            }
            w.win_no++;
            fw_publish(&S->stat, &w, &s2, &k, state, step, period / mf, r12, 1);
            fw_win_reset(&w);
        }
    }

    /* ---- THE PRODUCT LOOP (SPEC 4.2) ---- */
    next = fw_first_after(base, period, phi, fw_now());
    nfields = 0u; next_re = re0;
    while (atomic_load_explicit(&S->ctl.stop, memory_order_acquire) == 0u) {
        uint32_t idx; uint64_t h;
        for (;;) {                                                       /* spin to the target; holds due on the way; health; the window */
            t = fw_now();
            if ((int64_t)(t - next) >= 0) break;
            if (fc2_next_due(&s2) <= t) (void)fc2_release_due(&s2, &S->back, t);
            if ((int64_t)(t - health_next) >= 0 && (int64_t)(next - t) > (int64_t)h_guard) {
                uint32_t tp, th; uint64_t h0 = fw_now(), h1, hr;
                int ok = fw_health(&tp, &th);
                h1 = fw_now(); hr = (h1 - h0) / mf;
                if (hr < w.hrt_min) w.hrt_min = hr;
                if (hr > w.hrt_max) w.hrt_max = hr;
                if (ok) { temp = tp; thr = th; tread = h1; } else w.hfail++;
                fw_publish_health(&S->stat, temp, thr, tread, w.hfail);
                health_next = h1 + health_t;
            }
            if ((int64_t)(t - win_end) >= 0) {
                w.win_no++;
                fw_publish(&S->stat, &w, &s2, &k, state, 0u, period / mf, r12, 0);
                fw_win_reset(&w); fc2_clean_win_reset(&k); win_end += win_t;
            }
            {   /* R0582 (A-4, CC-4.1): the head check, LAST in the pass; a new head's newest publication cleaned at once (atomic), then marked */
                uint64_t ch, ca, cl, c0, c1;
                if (fc2_clean_next(&k, &S->pub, &S->ctl, &ch, &ca, &cl)) {
                    c0 = fw_now();
                    fw_clean(ca, cl, cstride);
                    c1 = fw_now();
                    fc2_clean_mark(&k, ch);
                    fc2_clean_time(&k, (c1 - c0) / mf);
                    fc2_clean_after(&k, c1, next);                       /* a target inside the clean: served at its end, the take counts late */
                }
            }
        }
        (void)fc2_release_due(&s2, &S->back, t);
        idx = fc2_take_read_l1(&s2, &k, &S->pub, &S->ctl, &h);           /* R0582 (L1, CC-4.5): the newest publication at the take instant */
        if (idx == FC_REFUSED) {
            fc2_commit(&s2, &S->back);                                   /* R0582 (CC-7.3): a refused span: the reservation released, nothing posted */
        } else if (idx != FC_NONE) {
            uint64_t slot_t = S->pub.slot_t[(s2.tail - 1u) % FC_Q], ti, tr, ca, cl, c0, c1;
            if (fc2_needs_clean(&k, h) && fc2_clean_span(&S->ctl, idx, &ca, &cl)) {   /* R0582 (L1, CC-8.2): not clean yet: its clean NOW, then back, then the post */
                c0 = fw_now();
                fw_clean(ca, cl, cstride);
                fc2_clean_mark(&k, h);
                c1 = fw_now();
                fc2_clean_time(&k, (c1 - c0) / mf);
            }
            fc2_commit(&s2, &S->back);                                   /* the reservation BEFORE the request is posted (D4.4, D4.8) */
            if (fw_post(&w, idx * S->ctl.height, next, mf, l_late, 1, &ti, &tr)) {
                if (cur != idx) fc2_hold(&s2, cur, tr + 2u * period + margin);   /* THE HOLD: reply + 2P + m (D4.5) */
                cur = idx;
            } else {
                fc2_release(&s2, &S->back, idx);                         /* D3.4: the offset was not taken; S stays; the buffer goes back at once */
            }
            {   uint64_t age = (ti - slot_t) / mf; int64_t d = (int64_t)(slot_t - next), ph;
                w.fage_sum += age; w.fage_n++; if (age > w.fage_max) w.fage_max = age;
                ph = d % (int64_t)period; if (ph < 0) ph += (int64_t)period;   /* fph: the publication's phase against the target, mod P */
                w.n_ph++; fw_add_hist(fw_hist.ph, PH_BINS, (ph / (int64_t)mf) / 100); }
        }
        nfields++;
        next += period;
        if (next_re && nfields >= next_re) {                              /* the re-anchor (D5.3), right after this period's flip reply */
            uint64_t rr, old_next = next;
            if (fw_tag_timed(&w, mf, &rr)) {
                uint64_t nper = (rr - r12 + period / 2u) / period, np;
                if (nper && (np = (rr - r12) / nper) >= gate_lo && np <= gate_hi) {
                    uint64_t k = (rr - base + period / 2u) / period, pred = base + k * period;
                    int64_t fa = ((int64_t)(pred - rr)) / (int64_t)mf; if (fa < 0) fa = -fa;
                    if ((uint64_t)fa > w.fanc_max) w.fanc_max = (uint64_t)fa;
                    period = np; base = rr; w.fsync++;
                } else w.fancbad++;                                       /* not used: the last good period and anchor stay */
            } else w.fancbad++;
            now = fw_now();
            while ((int64_t)(now - old_next) >= 0) { old_next += period; w.fskip++; }   /* the flip of a target the call outlasted is skipped */
            next = fw_first_after(base, period, phi, now);
            next_re = (next_re < re0 * 4u) ? re0 * 4u : (next_re < re0 * 12u ? re0 * 12u : next_re + re0 * 12u);
        }
    }
    atomic_store_explicit(&S->stat.ack, 1u, memory_order_release);      /* (6) stop: acknowledged; the assembly then yields for ever */
}
