/*
 * clean_explore.c - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule
 * "L1: parte appena pulito (Recommended)"; specs/clean_core2.md revision 3, CC-15.4, CC-4.1, CC-4.5, CC-6, CC-7.3, CC-16). Model in force: Opus 5.5.
 * THE STATEFUL INTERLEAVING EXPLORER OF THE CLEAN ON CORE 2, on the REAL header src/hal/rpi4/smp_flip_cells.h (FC_YIELD the switch to the scheduler).
 *
 * WHAT IT IS (CC-15.4 [r2, N-5]): R0546's explorer (releases/R0546_Flip_Core/tests/host/flip_cells_explore.c) cannot take a clean step from outside -
 * its fibers are static functions of one translation unit - so this file is a NEW explorer whose scheduler glue, timer, firmware, monitor, state hash,
 * visited set and search are a COPY OF R0546's STRUCTURE (said so; the same ctxsw.h, included from R0546's tests/host), with these changes only:
 *   core 0   unchanged in its protocol (draw twice, cut, publish); each draw step makes the drawn buffer's line DIRTY (dirty[b][line]); with -DPHANTOM=n
 *            it also publishes, after field n's publication, ONE corrupted slot holding the index NBUF (outside the grant: CC-7.3's run-time refusal,
 *            which core 0's fc0_publish never writes; the "buffer" NBUF is permanently dirty, so a post of it is an M6 violation).
 *   core 2   the product loop of smp_flip_worker_main.c as amended by A-4 (CC-4.1, CC-4.3, CC-4.5): per target, a spin whose pass is
 *            TARGET CHECK FIRST (now >= target: leave), hold release, then the HEAD CHECK (fc2_clean_next: an acquire load of head; a new head's
 *            newest slot's span from ctl) and, if there is a span, THE CLEAN as separate steps - barrier (1), one step per line (the line's dirty bit
 *            cleared), barrier (3) - then the mark (fc2_clean_mark: the publication's sequence) and fc2_clean_after (the target fell inside the clean);
 *            at the target fc2_take_read_l1 (the take instant: T, or the end of the clean in progress, CC-4.5), and when the taken publication still
 *            needs its clean (fc2_needs_clean) the same clean now (L1), then fc2_commit (back), then the post (W.req_*). FC_REFUSED: commit, no post.
 *            The spin blocks until the target, the earliest hold expiry OR A HEAD DIFFERENT FROM THE ONE ITS LAST HEAD CHECK SAW (the real spin
 *            polls head on every pass; the explorer wakes it on a change, which is every observable difference).
 *   M6 (new) the displayed, pending and staged buffer, and the buffer core 2 posts at the instant of the post, hold no dirty line: it was cleaned
 *            after its last publication (CC-15.4). The dirty bit IS the explorer's "cleaned after its last publication": a draw sets it, a clean step
 *            clears it, and core 0 never draws a published or busy buffer (M2, M3), so a buffer is clean at its post iff a clean ran over it after its
 *            last draw. The barriers are yields with no effect: the explorer models the clean's ORDERING ONLY AS PROGRAM ORDER (CC-15.4; the cache
 *            ordering itself is carried by F11 and the sitting).
 *   M1-M5 and L unchanged (R0546's text).
 * The take/mark logic is the HEADER's (CC-6.4, [N4]); the glue only sequences it as the worker does. Counts printed: states (exhaustive, stateful),
 * reuse_states, cdrop_states (R0546's two), late_states (a state in which a take found its publication needing its clean, or a target fell inside a
 * clean), refused_states (a refused span seen), inclean_states (core 2 inside a clean while the target has passed).
 *
 * MUTANTS (CC-16; the header's own MUT_* macros, never defined in a board build, and two of the glue's): MUT_CLN_TAKE (M-TAKE: a taken publication
 * never needs its clean), MUT_MARK_BY_INDEX (M-IDX: the mark keyed by the buffer index - a set of
 * "clean" indexes that a re-publication does not invalidate), MUT_CLN_OLDEST (M-OLD: the oldest unconsumed slot cleaned,
 * the newest marked), MUT_REFUSED_POST (M-REFUSED: the take of a refused span takes it and posts it), MUT_REFUSED_MARK (M-REFUSED's other half: a
 * refused span marks; a DECLARED NON-KILL, see run_clean_explore.sh), MUT_POST_BEFORE_CLEAN (M-POST, glue: the post before the take-time clean),
 * MUT_COMMIT_BEFORE_CLEAN (glue: back stored before the take-time clean; a DECLARED NON-KILL, CC-18 N4: the reservation precedes the clean either way).
 * Compile-time as R0546's: NBUF, HOLDP, LATCHED, STAGES, Q, LAM, FIELDS, TARGETS, VBITS; and LINES (lines per buffer, default 2), PHANTOM.
 * Run: ./x (exhaustive) or ./x runs seed (random). Built and run by run_clean_explore.sh; aarch64 host only (ctxsw.h).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ctxsw.h"
void fc_yield_hook(void);
#define FC_YIELD() fc_yield_hook()
#include "smp_flip_cells.h"

#ifndef NBUF
#define NBUF 4
#endif
#ifndef HOLDP
#define HOLDP 2
#endif
#ifndef STAGES
#define STAGES 1
#endif
#ifndef LATCHED
#define LATCHED 1
#endif
#ifndef Q
#define Q 2
#endif
#ifndef LAM
#define LAM 1
#endif
#ifndef FIELDS
#define FIELDS 4
#endif
#ifndef TARGETS
#define TARGETS 3
#endif
#ifndef LINES
#define LINES 2
#endif
#ifndef PHANTOM
#define PHANTOM 0
#endif
#define TEND (TARGETS * Q + Q)
#define STACK 4096
#define NB (FC_MAXBUF + 1)        /* the grant's buffers and the phantom index NBUF (<= FC_MAXBUF) */
#define PITCH 64u                 /* one "line" of the model is one stride */

enum { IDLE = 0, POSTED = 1, PROCESSED = 2 };
typedef struct { co_t ctx; char stack[STACK] __attribute__((aligned(16))); int done; } fiber_t;
static fiber_t fib[4];
static co_t sched;
static int cur;

static struct {
    fc_pub_t P; fc_back_t B; fc0_t c0; fc2_t s2; fc2k_t K; fc_ctl_t C;
    int tok[NB], pubtok[NB], ever[NB];
    unsigned char dirty[NB][LINES];
    int now, disp, pend, stg;
    int req_state, req_idx, S2, ti;
    int wait2, seen, wait_reply, incl, tgt;
    int reuse, cdrop_seen, core2_done;
} W;
static long violations; static const char *vmsg;
static void fail(const char *m) { if (!violations) vmsg = m; violations++; }

void fc_yield_hook(void) { co_switch(&fib[cur].ctx, &sched); }

static int is_dirty(int b) { int l; if (b < 0) return 0; for (l = 0; l < LINES; l++) if (W.dirty[b][l]) return 1; return 0; }

static void core0(void)
{
    int n;
    for (n = 1; n <= FIELDS; n++) {
        FC_YIELD(); W.tok[W.c0.d] = n; W.dirty[W.c0.d][0] = 1;                  /* the first rows of the field: dirty in core 0's cache */
        FC_YIELD(); W.tok[W.c0.d] = n; W.dirty[W.c0.d][LINES - 1] = 1;          /* ... the draw goes on until the next cut */
        FC_YIELD();
        {
            uint32_t old = W.c0.d;
            if (fc0_cut(&W.c0, &W.P, &W.B)) {
                W.pubtok[old] = W.tok[old];
                if (W.ever[W.c0.d]) { if (W.reuse < 2) W.reuse++; }
                W.ever[old] = 1;
            } else { if (W.cdrop_seen < 2) W.cdrop_seen++; }
        }
        fc0_publish(&W.c0, &W.P, 0);                                           /* A-4.D1: no clean here; the store-release of head */
#if PHANTOM
        if (n == PHANTOM) {                                                     /* CC-7.3: a corrupted slot, an index outside the grant */
            W.P.slot_idx[W.c0.head % FC_Q] = NBUF; W.c0.head++;
            FC_YIELD();
            atomic_store_explicit(&W.P.head, W.c0.head, memory_order_release);
        }
#endif
    }
    fib[0].done = 1;
}

/* THE CLEAN (fw_clean's shape, CC-4.2): barrier (1), one dc cvac a line, barrier (3) - each a step; the model's clean of line l of buffer b clears
 * dirty[b][l]. The address is ctl's: b = addr / (LINES x PITCH). */
static void do_clean(uint64_t addr, uint64_t len)
{
    uint64_t p;
    W.incl = 1;
    FC_YIELD();                                                                /* (1) dsb sy */
    for (p = addr; p < addr + len; p += W.C.clean_stride) {
        uint64_t b = p / ((uint64_t)LINES * PITCH), l = (p / PITCH) % LINES;
        W.dirty[b][l] = 0;
        FC_YIELD();                                                            /* the next line */
    }
    FC_YIELD();                                                                /* (3) dsb sy */
    W.incl = 0;
}

static void post(uint32_t idx)
{
    if (is_dirty((int)idx)) fail("M6: core 2 posts a buffer that holds a line not cleaned since its last publication");
    W.ti = W.now; W.req_idx = (int)idx; W.req_state = POSTED;
}

static void core2(void)
{
    int k;
    for (k = 1; k <= TARGETS; k++) {
        W.tgt = k * Q;
        for (;;) {                                                             /* the spin (CC-4.1): target check FIRST, holds, then the head */
            uint64_t thr = (uint64_t)k * Q, e = fc2_next_due(&W.s2), h, a, l;
            if (e < thr) thr = e;
            W.wait2 = (int)thr;
            FC_YIELD();
            W.wait2 = 0;
            if (W.now >= k * Q) break;
            fc2_release_due(&W.s2, &W.B, (uint64_t)W.now);
            if (fc2_clean_next(&W.K, &W.P, &W.C, &h, &a, &l)) {
                W.seen = (int)h;
                do_clean(a, l);
                fc2_clean_mark(&W.K, h);
                fc2_clean_after(&W.K, (uint64_t)W.now, (uint64_t)k * Q);
            } else W.seen = (int)h;
        }
        fc2_release_due(&W.s2, &W.B, (uint64_t)W.now);
        {
            uint64_t h, a, l;
            uint32_t idx = fc2_take_read_l1(&W.s2, &W.K, &W.P, &W.C, &h);
            W.seen = (int)h;
            if (idx == FC_REFUSED) {
                fc2_commit(&W.s2, &W.B);                                       /* CC-7.3: the reservation released, nothing posted */
            } else if (idx != FC_NONE) {
                int tr, old;
#if defined(MUT_POST_BEFORE_CLEAN)
                fc2_commit(&W.s2, &W.B);
                FC_YIELD(); post(idx);                                         /* MUTANT M-POST: the post before the take-time clean */
                if (fc2_needs_clean(&W.K, h) && fc2_clean_span(&W.C, idx, &a, &l)) { do_clean(a, l); fc2_clean_mark(&W.K, h); }
#elif defined(MUT_COMMIT_BEFORE_CLEAN)
                fc2_commit(&W.s2, &W.B);                                       /* MUTANT (declared non-kill, N4): back before the clean */
                if (fc2_needs_clean(&W.K, h) && fc2_clean_span(&W.C, idx, &a, &l)) { do_clean(a, l); fc2_clean_mark(&W.K, h); }
                FC_YIELD(); post(idx);
#else
                if (fc2_needs_clean(&W.K, h) && fc2_clean_span(&W.C, idx, &a, &l)) { do_clean(a, l); fc2_clean_mark(&W.K, h); }   /* L1 */
                fc2_commit(&W.s2, &W.B);                                       /* the reservation BEFORE the request (D4.4) */
                FC_YIELD(); post(idx);
#endif
                W.wait_reply = 1; FC_YIELD(); W.wait_reply = 0;
                tr = W.now; W.req_state = IDLE;
                old = W.S2; W.S2 = (int)idx;
#if HOLDP == 0
                fc2_release(&W.s2, &W.B, (uint32_t)old);
#else
                fc2_hold(&W.s2, (uint32_t)old, (uint64_t)(tr + HOLDP * Q));
#endif
            }
        }
    }
    W.core2_done = 1; fib[2].done = 1;
}

static void timer(void)
{
    int t;
    for (t = 1; t <= TEND; t++) {
        FC_YIELD();
        W.now++;
#if LATCHED
        if (W.now % Q == LAM) {
#if STAGES == 2
            if (W.stg >= 0) { W.disp = W.stg; W.stg = -1; }
            if (W.pend >= 0) { W.stg = W.pend; W.pend = -1; }
#else
            if (W.pend >= 0) { W.disp = W.pend; W.pend = -1; }
#endif
        }
#endif
    }
    fib[1].done = 1;
}

static void firmware(void)
{
    for (;;) {
        FC_YIELD();
        if (W.req_state != POSTED) break;
#if LATCHED
        W.pend = W.req_idx;
#else
        W.disp = W.req_idx;
#endif
        W.req_state = PROCESSED;
    }
    fib[3].done = 1;
}

static void trampoline(void) { int i = cur; if (i == 0) core0(); else if (i == 1) timer(); else if (i == 2) core2(); else firmware(); co_switch(&fib[i].ctx, &sched); }

static int in_busy(int b) { return b >= 0 && b < 32 && ((W.s2.busy >> b) & 1); }
static void monitor(void)
{
    uint32_t i; uint64_t h; int d = (int)W.c0.d;
    if (violations) return;
    if (d == W.disp || (W.pend >= 0 && d == W.pend) || (W.stg >= 0 && d == W.stg)) fail("M1: core 0 draws into the buffer being scanned out (or about to be)");
    else if (in_busy(d)) fail("M2: core 0 draws into a buffer core 2 holds");
    else {
        for (i = 0; i < W.c0.nclosing; i++) if ((int)W.c0.closing[i] == d) fail("M3: core 0 draws into a closing buffer");
        for (h = W.s2.tail; h < W.c0.head; h++) if ((int)W.P.slot_idx[h % FC_Q] == d) fail("M3: core 0 draws into a published, unconsumed buffer");
    }
    if (!in_busy(W.disp)) fail("M4: the displayed buffer is not in core 2's busy set (released while shown)");
    else if (W.pend >= 0 && !in_busy(W.pend)) fail("M4: the pending buffer is not in core 2's busy set");
    else if (W.stg >= 0 && !in_busy(W.stg)) fail("M4: the staged buffer is not in core 2's busy set");
    if (W.tok[W.disp] != W.pubtok[W.disp]) fail("M5: the displayed buffer was overwritten after publication");
    else if (W.pend >= 0 && W.tok[W.pend] != W.pubtok[W.pend]) fail("M5: the pending buffer was overwritten after publication");
    else if (W.stg >= 0 && W.tok[W.stg] != W.pubtok[W.stg]) fail("M5: the staged buffer was overwritten after publication");
    if (is_dirty(W.disp)) fail("M6: the displayed buffer holds a line not cleaned since its last publication");
    else if (is_dirty(W.pend)) fail("M6: the pending buffer holds a line not cleaned since its last publication");
    else if (is_dirty(W.stg)) fail("M6: the staged buffer holds a line not cleaned since its last publication");
    else if (W.req_state == POSTED && is_dirty(W.req_idx)) fail("M6: the posted request's buffer holds a line not cleaned since its last publication");
}

static void reset(void)
{
    int i, l;
    memset(&W, 0, sizeof W);
    W.c0.nbuf = NBUF; W.s2.nbuf = NBUF; W.c0.d = 1; W.s2.busy = 1u;
    W.disp = 0; W.pend = -1; W.stg = -1; W.S2 = 0; W.ever[0] = 1;
    atomic_store(&W.B.back, fc_pack(0, 1u));
    fc2k_init(&W.K);
    W.C.nbuf = NBUF; W.C.height = LINES; W.C.pitch_bytes = PITCH;
    if (!fc_ctl_fill_clean(&W.C, 0u, (uint64_t)LINES * PITCH, PITCH, LINES, PITCH, NBUF)) { fprintf(stderr, "fc_ctl_fill_clean refused the model's ctl\n"); exit(4); }
    for (l = 0; l < LINES; l++) W.dirty[NBUF][l] = 1;                          /* the phantom "buffer" is never clean */
    for (i = 0; i < 4; i++) {
        memset(&fib[i], 0, sizeof fib[i]);
        fib[i].ctx.sp = (uint64_t)(fib[i].stack + STACK - 64);
        fib[i].ctx.r[11] = (uint64_t)trampoline;
    }
}

static int runnable(int i)
{
    if (fib[i].done) return 0;
    if (i == 2) {
        if (W.wait_reply && W.req_state != PROCESSED) return 0;
        if (W.wait2 && W.now < W.wait2 && (int)atomic_load(&W.P.head) == W.seen) return 0;   /* the spin: target, hold expiry, or a new head */
        return 1;
    }
    if (i == 3) return W.req_state == POSTED || W.core2_done;
    return 1;
}

static inline uint64_t mix(uint64_t h, uint64_t v) { h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2); h *= 0xFF51AFD7ED558CCDull; h ^= h >> 32; return h; }
static uint64_t state_hash(void)
{
    uint64_t h = 0x1234567ull; uint32_t i; int j, l;
    h = mix(h, atomic_load(&W.P.head)); h = mix(h, W.c0.head); h = mix(h, W.c0.d); h = mix(h, W.c0.nclosing);
    for (i = 0; i < W.c0.nclosing; i++) h = mix(h, W.c0.closing[i]);
    for (i = 0; i < FC_Q; i++) h = mix(h, W.P.slot_idx[i]);
    h = mix(h, atomic_load(&W.B.back));
    h = mix(h, W.s2.tail); h = mix(h, W.s2.busy); h = mix(h, W.s2.nheld); h = mix(h, W.s2.fdrop); h = mix(h, W.s2.frep);
    for (i = 0; i < W.s2.nheld; i++) { h = mix(h, W.s2.held_idx[i]); h = mix(h, W.s2.held_until[i]); }
    h = mix(h, W.K.clean_seq); h = mix(h, W.K.late); h = mix(h, W.K.span_fault); h = mix(h, W.K.tgt_in_clean);
#ifdef MUT_MARK_BY_INDEX
    h = mix(h, W.K.mmask); h = mix(h, W.K.nidx);
#endif
    for (j = 0; j < NB; j++) { h = mix(h, (uint64_t)W.tok[j]); h = mix(h, (uint64_t)W.pubtok[j]); h = mix(h, (uint64_t)W.ever[j]); for (l = 0; l < LINES; l++) h = mix(h, W.dirty[j][l]); }
    h = mix(h, (uint64_t)W.now); h = mix(h, (uint64_t)W.disp); h = mix(h, (uint64_t)(W.pend + 1)); h = mix(h, (uint64_t)(W.stg + 1)); h = mix(h, (uint64_t)W.req_state);
    h = mix(h, (uint64_t)W.req_idx); h = mix(h, (uint64_t)W.S2); h = mix(h, (uint64_t)W.ti); h = mix(h, (uint64_t)W.wait2); h = mix(h, (uint64_t)W.wait_reply);
    h = mix(h, (uint64_t)W.seen); h = mix(h, (uint64_t)W.incl); h = mix(h, (uint64_t)W.tgt);
    h = mix(h, (uint64_t)W.reuse); h = mix(h, (uint64_t)W.cdrop_seen);
    for (j = 0; j < 4; j++) {
        h = mix(h, (uint64_t)fib[j].done);
        if (!fib[j].done) {
            const uint64_t *p = (const uint64_t *)&fib[j].ctx; int w;
            for (w = 0; w < 15; w++) h = mix(h, p[w]);
            {
                uintptr_t lo = (uintptr_t)fib[j].ctx.sp, hi = (uintptr_t)(fib[j].stack + STACK - 64);
                for (; lo < hi; lo += 8) h = mix(h, *(const uint64_t *)lo);
            }
        }
    }
    return h ? h : 1;
}

static uint64_t *vis; static uint64_t vmask, vcount;
static int visit_new(uint64_t h)
{
    uint64_t i = h & vmask;
    while (vis[i]) { if (vis[i] == h) return 0; i = (i + 1) & vmask; }
    vis[i] = h; vcount++;
    if (vcount * 10 > (vmask + 1) * 7) { fprintf(stderr, "visited set over 70%% full: raise VBITS\n"); exit(3); }
    return 1;
}

#define MAXDEPTH 6000
static int choice[MAXDEPTH], nopt[MAXDEPTH]; static int depth;
static unsigned long long runs, states, st_reuse, st_cdrop, st_late, st_ref, st_incl, maxd; static long vruns;
static const char *firstmsg;

static int run_once(int randomize, unsigned *seed, int stateful)
{
    int d = 0, i;
    reset(); violations = 0; vmsg = NULL;
    for (;;) {
        int opts[4], n = 0;
        monitor();
        if (violations) break;
        if (fib[2].done && !fib[3].done && W.req_state != POSTED) fib[3].done = 1;
        for (i = 0; i < 4; i++) if (runnable(i)) opts[n++] = i;
        if (n == 0) break;
        {
            int pick;
            if (randomize) pick = rand_r(seed) % n;
            else if (d < depth) pick = choice[d] < n ? choice[d] : 0;
            else {
                pick = 0;
                if (stateful && n >= 2) {
                    uint64_t h = state_hash();
                    if (!visit_new(h)) { nopt[d] = 0; choice[d] = 0; d++; return -d; }
                    states++; if (W.reuse) st_reuse++; if (W.cdrop_seen) st_cdrop++;
                    if (W.K.late) st_late++;
                    if (W.K.span_fault) st_ref++;
                    if (W.incl && W.now >= W.tgt) st_incl++;
                }
            }
            if (!randomize && d >= depth) { choice[d] = pick; nopt[d] = n; }
            cur = opts[pick];
        }
        co_switch(&sched, &fib[cur].ctx);
        d++;
        if (d >= MAXDEPTH) { fprintf(stderr, "depth exceeded\n"); exit(2); }
    }
    if (!violations && !W.core2_done) fail("L: the run ended with core 2 not done (liveness)");
    return d;
}

int main(int argc, char **argv)
{
    unsigned long long maxruns = argc > 1 ? strtoull(argv[1], 0, 10) : 0; unsigned seed = argc > 2 ? (unsigned)atoi(argv[2]) : 1;
    int vbits = 26;
#ifdef VBITS
    vbits = VBITS;
#endif
    printf("# NBUF=%d HOLDP=%d LATCHED=%d STAGES=%d Q=%d LAM=%d FIELDS=%d TARGETS=%d TEND=%d LINES=%d PHANTOM=%d %s\n", NBUF, HOLDP, LATCHED, STAGES, Q, LAM, FIELDS, TARGETS, TEND,
           LINES, PHANTOM, maxruns ? "random" : "exhaustive (stateful)");
    if (maxruns) {
        unsigned long long r; long viol = 0, late = 0, ref = 0;
        for (r = 0; r < maxruns; r++) { run_once(1, &seed, 0); runs++; if (violations) { viol++; if (!firstmsg) firstmsg = vmsg; } if (W.K.late) late++; if (W.K.span_fault) ref++; }
        printf("runs=%llu violating=%ld late_runs=%ld refused_runs=%ld first=\"%s\"\n", runs, viol, late, ref, firstmsg ? firstmsg : "-");
        return viol ? 1 : 0;
    } else {
        int d;
        vmask = (1ull << vbits) - 1; vis = calloc(vmask + 1, sizeof *vis);
        if (!vis) { fprintf(stderr, "visited set: no memory\n"); return 3; }
        depth = 0;
        for (;;) {
            d = run_once(0, NULL, 1); runs++;
            if (violations) { vruns++; if (!firstmsg) firstmsg = vmsg; }
            if (d < 0) d = -d;
            if ((unsigned long long)d > maxd) maxd = (unsigned long long)d;
            for (d = d - 1; d >= 0; d--) { if (choice[d] + 1 < nopt[d]) { choice[d]++; depth = d + 1; break; } }
            if (d < 0) break;
        }
        printf("states=%llu runs=%llu violating_runs=%ld first=\"%s\" reuse_states=%llu cdrop_states=%llu late_states=%llu refused_states=%llu inclean_states=%llu max_depth=%llu\n",
               states, runs, vruns, firstmsg ? firstmsg : "-", st_reuse, st_cdrop, st_late, st_ref, st_incl, maxd);
        return vruns ? 1 : 0;
    }
}
