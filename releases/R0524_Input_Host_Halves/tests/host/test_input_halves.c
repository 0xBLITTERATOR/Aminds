/*
 * test_input_halves.c - R0524's suite for the input port's two halves
 * (ADR-0068 Amendment A1, specs/input_halves.md Sec 7).
 *
 * THE PORT UNDER TEST is src/hal/am_input_port.c, #included below so that
 * port_take and its cursor (static, the host half's one hand-off) are visible
 * to T3. THE REFERENCE is a verbatim copy of the port as it stood at R0522's
 * freeze (tests/host/ref/am_input_port_head.c, sha256 c58adf93...), compiled
 * by CMake with its public symbols renamed head_* (the recipe of the Gate 0
 * experiment, docs/gate0_scratch/diff_port.c); a copy whose sha256 differs
 * from the one pinned here fails the start-up.
 *
 *   T1  the differential: seeds 1..400 x 4,000 operations, the two ports and
 *       the two model pairs set up identically; pushes (including bursts of
 *       4,090..4,160 so that the REAL capacity is reached and refusals,
 *       recoveries and refused RESET/DEV_STATUS occur), boundaries, and
 *       pushes re-entering from the observer and the record sink in 0, 25,
 *       50 and 75 % of their calls (seed % 4); on_machine_reset never pushes.
 *       After EVERY operation the queue's live window (field-wise), the five
 *       counters, every bookkeeping word, both models, the folded stream of
 *       record-sink / observer / /KBRST calls, the call counts, the machine's
 *       clock and the returned status are compared. A pass needs zero
 *       divergences AND every coverage counter nonzero.
 *   T2  the recovery, absolute and relative: one constructed case, asserted
 *       equal on both ports and against the expected sequence of D4.
 *   T3  port_take directly (white box).
 *
 * T4 (the differential's sensitivity) is mutate_input_halves.sh: this file is
 * built against three scratch variants of the new port, and must diverge on
 * each.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hal/am_input_port.c"
#include "aminds/am_machine.h"

#define R0524_PINNED_SHA256 "c58adf93e8ea142cbd039d5c7d93b076ccaa21a9c820e8223e17b112f3d31552"

void        head_init(am_input_port_t *, am_kbd_model_t *, am_pointing_model_t *);
bool        head_push_key(am_input_port_t *, am_kbd_event_t);
bool        head_push_reset(am_input_port_t *);
bool        head_push_pointing(am_input_port_t *, am_pointing_event_t);
am_status_t head_boundary(am_input_port_t *, am_machine_t *, int, uint32_t);

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

#define FIELD_US 19967u

/* ------------------------------------------------------------------ one port instance */
#define REC_MAX 8192u
typedef struct {
    int which;                       /* 0 the reference (head_*), 1 the new port */
    am_input_port_t port;
    am_kbd_model_t kbd; am_pointing_model_t ptr;
    am_machine_t *m;
    uint64_t rng; unsigned reentrant_pct;
    uint64_t log_h; unsigned n_rec, n_obs, n_rst;
    unsigned in_cb;
    /* per boundary, for the coverage counters and T2's stream */
    unsigned bidx, q0;               /* model calls so far this boundary; the queue's events at its start */
    int record_stream;               /* T2: keep the records */
    am_input_record_t stream[REC_MAX]; unsigned n_stream;
    am_kbd_event_t obs[64]; unsigned n_obs_kept;
    /* coverage (read from the reference instance) */
    unsigned long c_breaks, c_dev, c_reset, c_obs_push_in_rec, c_kbrst;
} inst_t;

static uint64_t nxt(uint64_t *s) { *s = *s * 6364136223846793005ULL + 1442695040888963407ULL; return *s >> 33; }
static void fold(inst_t *x, uint64_t v) { x->log_h = (x->log_h ^ v) * 1099511628211ULL; }

static bool P_key(inst_t *x, am_kbd_event_t e) { return x->which ? am_input_port_push_key(&x->port, e) : head_push_key(&x->port, e); }
static bool P_rst(inst_t *x) { return x->which ? am_input_port_push_reset(&x->port) : head_push_reset(&x->port); }
static bool P_ptr(inst_t *x, am_pointing_event_t e) { return x->which ? am_input_port_push_pointing(&x->port, e) : head_push_pointing(&x->port, e); }
static am_status_t P_bnd(inst_t *x, int fc) { return x->which ? am_input_port_boundary(&x->port, x->m, fc, FIELD_US) : head_boundary(&x->port, x->m, fc, FIELD_US); }

/* codes that give the ascending BREAK scan both extremes */
static const uint8_t k_codes[6] = { 0x00u, 0x01u, 0x02u, 0x40u, 0x7Eu, 0x7Fu };

static void random_push(inst_t *x, uint64_t *r)
{
    unsigned k = (unsigned)(nxt(r) % 10u);
    uint8_t code = k_codes[nxt(r) % 6u];
    if (k < 3) { am_kbd_event_t e; e.kind = AM_KBD_EV_MAKE; e.code = code; fold(x, P_key(x, e)); }
    else if (k < 5) { am_kbd_event_t e; e.kind = AM_KBD_EV_BREAK; e.code = code; fold(x, P_key(x, e)); }
    else if (k < 6) { am_kbd_event_t e; e.kind = AM_KBD_EV_STATUS; e.code = (uint8_t)(nxt(r) & 1u); fold(x, P_key(x, e)); }
    else if (k < 7) { fold(x, P_rst(x)); }
    else {
        am_pointing_event_t e;
        e.kind = (am_pointing_ev_kind_t)(nxt(r) % 5u);
        e.arg = (uint8_t)(nxt(r) & 7u);   /* DEV_STATUS arguments 0..7: both devices (bit 1) */
        fold(x, P_ptr(x, e));
    }
}
static void cb_reenter(inst_t *x, int in_rec)
{
    if (x->in_cb) return;
    if ((nxt(&x->rng) % 100u) < x->reentrant_pct) {
        unsigned n = 1u + (unsigned)(nxt(&x->rng) % 6u), i;
        uint64_t r2 = x->rng ^ 0x9e3779b97f4a7c15ULL;
        x->in_cb = 1;
        for (i = 0; i < n; i++) random_push(x, &r2);
        x->in_cb = 0;
        if (in_rec) x->c_obs_push_in_rec++;
    }
}
static void observe(void *ctx, am_kbd_event_t ev)
{
    inst_t *x = ctx;
    x->n_obs++;
    fold(x, 1000u + ev.kind * 256u + ev.code);
    if (x->record_stream && x->n_obs_kept < 64u) x->obs[x->n_obs_kept++] = ev;
    /* the event being observed is model call number bidx (1-based): the recovery's if past the queue's */
    cb_reenter(x, x->bidx > x->q0);
}
static void on_rec(void *ctx, const am_input_record_t *r)
{
    inst_t *x = ctx;
    int in_rec;
    x->n_rec++;
    x->bidx++;
    in_rec = x->bidx > x->q0;
    if (in_rec) {
        if (r->kind == AM_INREC_KEY_BREAK) x->c_breaks++;
        else if (r->kind == AM_INREC_PAD_STATUS) x->c_dev++;
        else if (r->kind == AM_INREC_KEY_RESET) x->c_reset++;
    }
    if (x->record_stream && x->n_stream < REC_MAX) x->stream[x->n_stream++] = *r;
    fold(x, ((uint64_t)r->kind << 40) ^ ((uint64_t)r->a << 20) ^ ((uint64_t)r->b << 8) ^ r->result);
    cb_reenter(x, in_rec);
}
static void on_rst(void *ctx) { inst_t *x = ctx; x->n_rst++; x->c_kbrst++; fold(x, 77u); /* a model-call context: no pushes here */ }

static void setup(inst_t *x, int which, am_machine_t *m, uint64_t seed, unsigned pct)
{
    memset(x, 0, sizeof *x); x->which = which; x->m = m; x->rng = seed; x->reentrant_pct = pct; x->log_h = 14695981039346656037ULL;
    am_kbd_model_init(&x->kbd); am_pointing_model_init(&x->ptr);
    if (which) am_input_port_init(&x->port, &x->kbd, &x->ptr); else head_init(&x->port, &x->kbd, &x->ptr);
    x->port.observer = observe; x->port.observer_ctx = x;
    x->port.on_machine_reset = on_rst; x->port.reset_ctx = x;
    x->port.record = on_rec; x->port.record_ctx = x;
}

static int evq_eq(const am_input_ev_t *a, const am_input_ev_t *b)
{
    if (a->kind != b->kind) return 0;
    if (a->kind == AM_INPUT_EV_KEY && (a->u.key.kind != b->u.key.kind || a->u.key.code != b->u.key.code)) return 0;
    if (a->kind == AM_INPUT_EV_POINTING && (a->u.ptr.kind != b->u.ptr.kind || a->u.ptr.arg != b->u.ptr.arg)) return 0;
    return 1;
}
static int window_eq(const am_input_port_t *p, const am_input_port_t *q)
{
    uint32_t i, h = p->head;
    for (i = 0; i < p->count; i++) {
        uint32_t s = (h + i) % AM_INPUT_PORT_CAP;
        if (!evq_eq(&p->q[s], &q->q[s])) return 0;
    }
    return 1;
}
static int whole_queue_eq(const am_input_port_t *p, const am_input_port_t *q)
{
    uint32_t i;
    for (i = 0; i < AM_INPUT_PORT_CAP; i++) if (!evq_eq(&p->q[i], &q->q[i])) return 0;
    return 1;
}
static int same(const inst_t *a, const inst_t *b, const char *what, unsigned long step, unsigned long seed)
{
    const am_input_port_t *p = &a->port, *q = &b->port;
    int ok = p->head == q->head && p->tail == q->tail && p->count == q->count && p->refused == q->refused && p->recovering == q->recovering
        && !memcmp(p->down, q->down, 16) && !memcmp(p->refused_make, q->refused_make, 16) && p->reset_pending == q->reset_pending
        && !memcmp(p->dev_pending, q->dev_pending, 2) && window_eq(p, q)
        && !memcmp(&a->kbd, &b->kbd, sizeof a->kbd) && !memcmp(&a->ptr, &b->ptr, sizeof a->ptr)
        && a->log_h == b->log_h && a->n_rec == b->n_rec && a->n_obs == b->n_obs && a->n_rst == b->n_rst && a->m->timing.cck == b->m->timing.cck;
    if (!ok) {
        printf("  DIVERGED (seed %lu, operation %lu, after %s): head %u/%u tail %u/%u count %u/%u refused %u/%u recovering %d/%d "
               "down %s refused_make %s reset_pending %d/%d dev_pending %s window %s kbd %s ptr %s calls-stream %s records %u/%u observer %u/%u /KBRST %u/%u clock %s\n",
               seed, step, what, p->head, q->head, p->tail, q->tail, p->count, q->count, p->refused, q->refused, p->recovering, q->recovering,
               memcmp(p->down, q->down, 16) ? "differs" : "same", memcmp(p->refused_make, q->refused_make, 16) ? "differs" : "same",
               p->reset_pending, q->reset_pending, memcmp(p->dev_pending, q->dev_pending, 2) ? "differs" : "same", window_eq(p, q) ? "same" : "differs",
               memcmp(&a->kbd, &b->kbd, sizeof a->kbd) ? "differs" : "same", memcmp(&a->ptr, &b->ptr, sizeof a->ptr) ? "differs" : "same",
               a->log_h != b->log_h ? "differs" : "same", a->n_rec, b->n_rec, a->n_obs, b->n_obs, a->n_rst, b->n_rst,
               a->m->timing.cck != b->m->timing.cck ? "differs" : "same");
    }
    return ok;
}

static am_machine_t MA, MB;
/* one machine per port, for the /KBRST step: zeroed, initialised, reset (as test_input_port's setup does) */
static int machines_ready(void)
{
    memset(&MA, 0, sizeof MA); memset(&MB, 0, sizeof MB);
    return am_machine_init(&MA) == AM_OK && am_machine_reset(&MA) == AM_OK && am_machine_init(&MB) == AM_OK && am_machine_reset(&MB) == AM_OK;
}

static void t1(void)
{
    unsigned long seeds = 400, ops = 4000, s, i, bad = 0, nb = 0, nburst = 0;
    unsigned long refused = 0, recoveries = 0, breaks = 0, dev = 0, rst = 0, obs_rec = 0, kbrst = 0, recs = 0;
    static inst_t A, B;

    printf("T1 the differential against the port as frozen at R0522 (%lu seeds x %lu operations)\n", seeds, ops);
    if (!machines_ready()) {
        CHECK(0, "the two machines initialise");
        return;
    }
    for (s = 1; s <= seeds; s++) {
        unsigned pct = (unsigned)((s % 4u) * 25u);                 /* 0, 25, 50, 75 % of callbacks push */
        uint64_t ra = s * 7919u, rb = s * 7919u;
        int diverged = 0;
        setup(&A, 0, &MA, s, pct); setup(&B, 1, &MB, s, pct);
        for (i = 0; i < ops && !diverged; i++) {
            uint64_t d = nxt(&ra); (void)nxt(&rb);
            if (((d >> 16) % 64u) == 0u) {                          /* a burst: the real capacity is reached */
                unsigned n = 4090u + (unsigned)((d >> 24) % 71u), k;
                for (k = 0; k < n; k++) { random_push(&A, &ra); random_push(&B, &rb); }
                nburst++;
                if (!same(&A, &B, "a burst", i, s)) diverged = 1;
            } else if (d % 8u < 6u) {
                random_push(&A, &ra); random_push(&B, &rb);
                if (!same(&A, &B, "a push", i, s)) diverged = 1;
            } else {
                int fc = (int)((d >> 8) & 1u);
                am_status_t sa, sb;
                if (A.port.recovering) recoveries++;
                A.bidx = 0; A.q0 = A.port.count; B.bidx = 0; B.q0 = B.port.count;
                sa = P_bnd(&A, fc); sb = P_bnd(&B, fc);
                nb++;
                if (sa != sb) { printf("  DIVERGED (seed %lu, operation %lu): the returned status differs\n", s, i); diverged = 1; }
                else if (!same(&A, &B, "a boundary", i, s)) diverged = 1;
            }
        }
        if (!diverged && !whole_queue_eq(&A.port, &B.port)) { printf("  DIVERGED (seed %lu): the whole queue array differs at the end\n", s); diverged = 1; }
        if (diverged) bad++;
        refused += A.port.refused; recs += A.n_rec; rst += A.c_reset; breaks += A.c_breaks; dev += A.c_dev; obs_rec += A.c_obs_push_in_rec; kbrst += A.c_kbrst;
    }
    printf("  %lu boundaries, %lu bursts, %lu records; coverage: refused %lu, recoveries %lu, BREAKs applied by a recovery %lu, DEV_STATUS %lu, RESET %lu, "
           "observer/sink pushes made during a recovery %lu, /KBRST resets %lu; divergent seeds %lu\n",
           nb, nburst, recs, refused, recoveries, breaks, dev, rst, obs_rec, kbrst, bad);
    CHECK(bad == 0, "*** zero divergences on 400 seeds: the same events reach the same models in the same order, with the same bookkeeping, queue and results");
    CHECK(refused > 0 && recoveries > 0 && breaks > 0 && dev > 0 && rst > 0 && obs_rec > 0 && kbrst > 0,
          "*** every coverage counter is nonzero: the differential reached refusals, recoveries (BREAKs, DEV_STATUS, RESET), pushes during a recovery and /KBRST");
}

/* ------------------------------------------------------------------ T2 */
static am_kbd_event_t KEV(am_kbd_ev_kind_t k, uint8_t c) { am_kbd_event_t e; e.kind = k; e.code = c; return e; }
static am_pointing_event_t PEV(am_pointing_ev_kind_t k, uint8_t a) { am_pointing_event_t e; e.kind = k; e.arg = a; return e; }

static void t2_build(inst_t *x, int which, am_machine_t *m)
{
    am_pointing_event_t dx = PEV(AM_PTR_EV_DX, 0u);
    setup(x, which, m, 1u, 0u);
    x->record_stream = 1;
    (void)P_key(x, KEV(AM_KBD_EV_MAKE, 0x00u));
    (void)P_key(x, KEV(AM_KBD_EV_MAKE, 0x40u));
    (void)P_key(x, KEV(AM_KBD_EV_MAKE, 0x7Fu));
    while (x->port.count < AM_INPUT_PORT_CAP) (void)P_ptr(x, dx);
    (void)P_ptr(x, PEV(AM_PTR_EV_DEV_STATUS, 1u));      /* refused: device 0, remembered */
    (void)P_ptr(x, PEV(AM_PTR_EV_DEV_STATUS, 3u));      /* refused: device 1, remembered */
    (void)P_rst(x);                                     /* refused: remembered */
}

static void t2(void)
{
    static inst_t A, B;
    unsigned i, ok_seq = 1, ok_eq = 1;
    const unsigned nq = AM_INPUT_PORT_CAP;
    printf("T2 the recovery: absolute (D4's order) and relative (to the reference)\n");
    if (!machines_ready()) { CHECK(0, "the two machines initialise"); return; }
    t2_build(&A, 0, &MA); t2_build(&B, 1, &MB);
    CHECK(A.port.recovering && A.port.reset_pending && A.port.dev_pending[0] == 2u && A.port.dev_pending[1] == 4u && A.port.refused == 3u
          && B.port.recovering && B.port.reset_pending && B.port.dev_pending[0] == 2u && B.port.dev_pending[1] == 4u && B.port.refused == 3u,
          "the full queue refused a DEV_STATUS of each device and a RESET: remembered, the recovery pending");
    A.bidx = 0; A.q0 = A.port.count; B.bidx = 0; B.q0 = B.port.count;
    (void)P_bnd(&A, 0); (void)P_bnd(&B, 0);
    CHECK(A.n_stream == nq + 8u && B.n_stream == nq + 8u, "the sink saw the queue's 4,096 events and the recovery's 8");
    for (i = 0; i < A.n_stream && i < B.n_stream; i++)
        if (A.stream[i].kind != B.stream[i].kind || A.stream[i].a != B.stream[i].a || A.stream[i].b != B.stream[i].b || A.stream[i].result != B.stream[i].result) ok_eq = 0;
    CHECK(ok_eq, "the two ports' record streams are equal, event for event, results included");
    if (B.n_stream == nq + 8u) {
        const am_input_record_t *s = B.stream;
        for (i = 0; i < 3u; i++) if (s[i].kind != AM_INREC_KEY_MAKE) ok_seq = 0;
        if (s[0].a != 0x00u || s[1].a != 0x40u || s[2].a != 0x7Fu) ok_seq = 0;
        for (i = 3u; i < nq; i++) if (s[i].kind != AM_INREC_MOUSE_DX) ok_seq = 0;
        s += nq;
        if (!(s[0].kind == AM_INREC_KEY_BREAK && s[0].a == 0x00u)) ok_seq = 0;
        if (!(s[1].kind == AM_INREC_KEY_BREAK && s[1].a == 0x40u)) ok_seq = 0;
        if (!(s[2].kind == AM_INREC_KEY_BREAK && s[2].a == 0x7Fu)) ok_seq = 0;
        if (!(s[3].kind == AM_INREC_MOUSE_BTN && s[3].a == (uint32_t)AM_PTR_EV_BTN && s[3].b == 0u)) ok_seq = 0;
        if (!(s[4].kind == AM_INREC_JOY && s[4].a == (uint32_t)AM_PTR_EV_SW && s[4].b == 0u)) ok_seq = 0;
        if (!(s[5].kind == AM_INREC_PAD_STATUS && s[5].b == 1u)) ok_seq = 0;
        if (!(s[6].kind == AM_INREC_PAD_STATUS && s[6].b == 3u)) ok_seq = 0;
        if (!(s[7].kind == AM_INREC_KEY_RESET)) ok_seq = 0;
    } else ok_seq = 0;
    CHECK(ok_seq, "*** the stream is exactly: the queue's events, then BREAK 00, BREAK 40, BREAK 7F, BTN 0, SW 0, DEV_STATUS 1, DEV_STATUS 3, RESET (D4's order, pinned independently of the reference)");
    CHECK(B.n_obs_kept == 6u && B.obs[3].kind == AM_KBD_EV_BREAK && B.obs[3].code == 0x00u && B.obs[4].kind == AM_KBD_EV_BREAK && B.obs[4].code == 0x40u
          && B.obs[5].kind == AM_KBD_EV_BREAK && B.obs[5].code == 0x7Fu, "the observer saw the three BREAKs, in order, after the three MAKEs");
    CHECK(!B.port.recovering && B.port.reset_pending == 0u && B.port.dev_pending[0] == 0u && B.port.dev_pending[1] == 0u
          && !memcmp(B.port.down, (uint8_t[16]){0}, 16) && B.port.count == 0u, "afterwards recovering, down, dev_pending and reset_pending are 0 and the queue is empty");
}

/* ------------------------------------------------------------------ T3 */
static int ev_is_key(const am_input_ev_t *e, am_kbd_ev_kind_t k, uint8_t c) { return e->kind == AM_INPUT_EV_KEY && e->u.key.kind == k && e->u.key.code == c; }
static int ev_is_ptr(const am_input_ev_t *e, am_pointing_ev_kind_t k, uint8_t a) { return e->kind == AM_INPUT_EV_POINTING && e->u.ptr.kind == k && e->u.ptr.arg == a; }

static void t3(void)
{
    static am_input_port_t p, snap;
    port_cursor_t cur, csnap;
    am_input_ev_t e;
    uint8_t zero16[16];
    int ok;
    uint32_t i;

    printf("T3 port_take directly (white box)\n");
    memset(zero16, 0, sizeof zero16);

    /* (a) three queued events and every recovery stage populated (the recovery's words set directly: T2 builds them by refusals) */
    am_input_port_init(&p, NULL, NULL);
    (void)am_input_port_push_key(&p, KEV(AM_KBD_EV_MAKE, 0x10u));
    (void)am_input_port_push_key(&p, KEV(AM_KBD_EV_MAKE, 0x20u));
    (void)am_input_port_push_pointing(&p, PEV(AM_PTR_EV_DX, 5u));
    p.recovering = 1u; bit_set(p.down, 0x7Fu);
    p.dev_pending[0] = 2u; p.dev_pending[1] = 4u; p.reset_pending = 1u;
    memset(&cur, 0, sizeof cur);

    ok = port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_MAKE, 0x10u) && p.count == 2u && p.head == 1u;
    CHECK(ok, "(a) the first call returns the first queued event; the head is advanced and count dropped before it returns");
    ok = port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_MAKE, 0x20u) && p.count == 1u && p.head == 2u;
    CHECK(ok, "(a) the second call returns the second queued event");
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DX, 5u) && p.count == 0u && p.head == 3u && p.recovering == 1u;
    CHECK(ok, "(a) the third returns the third; `recovering` is still 1 after the last queue event");
    ok = port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_BREAK, 0x10u) && p.recovering == 0u && !bit_get(p.down, 0x10u) && bit_get(p.down, 0x20u);
    CHECK(ok, "(a) *** the call that returns the first BREAK has cleared `recovering` first, and that key's `down` bit, only");
    ok = port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_BREAK, 0x20u) && !bit_get(p.down, 0x20u) && bit_get(p.down, 0x7Fu);
    CHECK(ok, "(a) BREAK 20 follows (ascending), its bit cleared before it is returned");
    ok = port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_BREAK, 0x7Fu) && !memcmp(p.down, zero16, 16);
    CHECK(ok, "(a) BREAK 7F follows; `down` is now empty");
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_BTN, 0u);
    CHECK(ok, "(a) then pointing BTN 0");
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_SW, 0u);
    CHECK(ok, "(a) then pointing SW 0");
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DEV_STATUS, 1u) && p.dev_pending[0] == 0u && p.dev_pending[1] == 4u;
    CHECK(ok, "(a) then DEV_STATUS of device 0 (argument 1), its word cleared before it is returned");
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DEV_STATUS, 3u) && p.dev_pending[1] == 0u;
    CHECK(ok, "(a) then DEV_STATUS of device 1 (argument 3)");
    ok = port_take(&p, &cur, &e) && e.kind == AM_INPUT_EV_RESET && p.reset_pending == 0u;
    CHECK(ok, "(a) then the RESET, `reset_pending` cleared before it is returned");

    /* (b) exhausted: false, *out zeroed, and every later call changes nothing */
    memset(&e, 0xA5, sizeof e);
    ok = !port_take(&p, &cur, &e);
    { am_input_ev_t z; memset(&z, 0, sizeof z); ok = ok && !memcmp(&e, &z, sizeof e); }
    CHECK(ok, "(b) after the last event the next call returns false with *out zeroed");
    memcpy(&snap, &p, sizeof p); csnap = cur;
    ok = 1;
    for (i = 0; i < 3u; i++) ok = ok && !port_take(&p, &cur, &e);
    ok = ok && !memcmp(&snap, &p, sizeof p) && !memcmp(&csnap, &cur, sizeof cur);
    CHECK(ok, "(b) every later call returns false and changes no member of the port, no word of the cursor and nothing in the queue");

    /* (c) an empty queue with no recovery pending */
    am_input_port_init(&p, NULL, NULL);
    memset(&cur, 0, sizeof cur);
    CHECK(!port_take(&p, &cur, &e) && cur.stage == TAKE_DONE, "(c) an empty queue and no recovery: the first call returns false");

    /* (d) the queue's length is fixed at the first call */
    am_input_port_init(&p, NULL, NULL);
    (void)am_input_port_push_pointing(&p, PEV(AM_PTR_EV_DX, 1u));
    (void)am_input_port_push_pointing(&p, PEV(AM_PTR_EV_DX, 2u));
    memset(&cur, 0, sizeof cur);
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DX, 1u);
    (void)am_input_port_push_pointing(&p, PEV(AM_PTR_EV_DX, 3u));
    (void)am_input_port_push_pointing(&p, PEV(AM_PTR_EV_DX, 4u));
    ok = ok && port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DX, 2u) && !port_take(&p, &cur, &e) && p.count == 2u;
    CHECK(ok, "(d) events pushed between calls are not returned by that cursor: they wait (count 2)");
    memset(&cur, 0, sizeof cur);
    ok = port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DX, 3u) && port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_DX, 4u) && !port_take(&p, &cur, &e);
    CHECK(ok, "(d) a fresh cursor returns them");

    /* (e) a BREAK code set in `down` while the scan is between two codes: returned if ahead of the cursor, not if behind */
    am_input_port_init(&p, NULL, NULL);
    p.recovering = 1u; bit_set(p.down, 0x10u); bit_set(p.down, 0x30u);
    memset(&cur, 0, sizeof cur);
    ok = port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_BREAK, 0x10u);
    bit_set(p.down, 0x40u);                                    /* ahead of the scan */
    bit_set(p.down, 0x05u);                                    /* behind it */
    ok = ok && port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_BREAK, 0x30u);
    ok = ok && port_take(&p, &cur, &e) && ev_is_key(&e, AM_KBD_EV_BREAK, 0x40u);
    ok = ok && port_take(&p, &cur, &e) && ev_is_ptr(&e, AM_PTR_EV_BTN, 0u);
    ok = ok && bit_get(p.down, 0x05u);
    CHECK(ok, "(e) a BREAK code set during the scan is returned in the same recovery if ahead of the cursor (40), not if behind (05, which stays in `down` for the next one)");
}

int main(void)
{
    printf("=== R0524 the input port's two halves (ADR-0068 Amendment A1) ===\n");
    printf("Start-up: the reference copy's sha256 is the pinned one\n");
    CHECK(strcmp(R0524_HEAD_PORT_SHA256, R0524_PINNED_SHA256) == 0, "the reference port (tests/host/ref/am_input_port_head.c) is the verbatim copy of R0522's am_input_port.c (sha256 pinned)");
    if (g_fail) { printf("%d of %d checks FAILED\n", g_fail, g_n); return 1; }
    t1();
    t2();
    t3();
    printf("%d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
